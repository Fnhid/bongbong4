#include "Server.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include <iostream>
#include <string>

#define poll WSAPoll
#define pollfd WSAPOLLFD

static const int PORT = 12345;

void broadcastGameState(Server& server, SOCKET* client_fds, int num_clients) {
  for (int i = 0; i < num_clients; ++i) {
    if (client_fds[i] == INVALID_SOCKET) continue;

    ServerSnapshot snap = server.getSnapshotFor(i);

    std::string snap_str = "SNAP " +
                           std::to_string(snap.myX) + " " +
                           std::to_string(snap.myY) + " " +
                           std::to_string(snap.myZ) + " " +
                           std::to_string(snap.otherX) + " " +
                           std::to_string(snap.otherY) + " " +
                           std::to_string(snap.otherZ) + " " +
                           std::to_string(snap.myVisibility) + " " +
                           std::to_string(snap.activeItemIds.size());

    for (int id : snap.activeItemIds) {
      snap_str += " " + std::to_string(id);
    }

    int sent = send(client_fds[i], snap_str.c_str(), (int)snap_str.size(), 0);
    if (sent <= 0) {
      std::cout << "[Server] Failed to send to P" << i << "\n";
    }
  }
}

int main() {
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    std::cout << "[Server] WSAStartup failed\n";
    return -1;
  }

  Server server;

  std::cout << "[Server] Starting on port " << PORT << std::endl;

  SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd == INVALID_SOCKET) {
    std::cout << "[Server] socket() failed\n";
    WSACleanup();
    return -1;
  }

  int opt = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

  sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(PORT);

  if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
    std::cout << "[Server] bind failed\n";
    closesocket(server_fd);
    WSACleanup();
    return -1;
  }

  listen(server_fd, 2);

  pollfd fds[3];
  fds[0].fd = server_fd;
  fds[0].events = POLLIN;

  SOCKET client_fds[2] = {INVALID_SOCKET, INVALID_SOCKET};
  int num_clients = 0;
  bool game_started = false;

  float last_update = 0.0f;
  float last_broadcast = 0.0f;
  const float UPDATE_INTERVAL = 0.016f;
  const float BROADCAST_INTERVAL = 0.033f;

  std::cout << "[Server] Waiting for 2 clients to connect...\n";

  while (true) {
    int ret = poll(fds, num_clients + 1, 10);
    if (ret < 0) break;

    if (fds[0].revents & POLLIN) {
      SOCKET client_fd = accept(server_fd, nullptr, nullptr);
      if (client_fd != INVALID_SOCKET && num_clients < 2) {
        client_fds[num_clients] = client_fd;
        fds[num_clients + 1].fd = client_fd;
        fds[num_clients + 1].events = POLLIN;

        server.addPlayer("Client" + std::to_string(num_clients + 1));
        num_clients++;

        std::cout << "[Server] Client " << num_clients << " connected\n";

        if (num_clients == 2 && !game_started) {
          server.generateMaze(20, 20);
          server.startGame();
          game_started = true;
          std::cout << "[Server] Both players connected. Game started!\n";
        }
      }
    }

    if (game_started) {
      for (int i = 0; i < num_clients; ++i) {
        if (fds[i + 1].revents & POLLIN) {
          char buf[256];
          int len = recv(client_fds[i], buf, sizeof(buf), 0);

          if (len <= 0) {
            std::cout << "[Server] Client " << i << " disconnected\n";
            closesocket(client_fds[i]);
            client_fds[i] = INVALID_SOCKET;
            continue;
          }

          buf[len] = 0;
          std::string msg(buf);

          if (msg.find("INIT") == 0) {
            ServerSnapshot snap = server.getSnapshotFor(i);

            int rows = static_cast<int>(snap.cells.size());
            int cols = rows > 0 ? static_cast<int>(snap.cells[0].size()) : 0;

            std::string maze_str = "MAZE " + std::to_string(rows) + " " + std::to_string(cols);

            for (int r = 0; r < rows; ++r) {
              for (int c = 0; c < cols; ++c) {
                const MazeCell& cell = snap.cells[r][c];

                maze_str += " " + std::to_string(cell.type);
                maze_str += " " + std::to_string(cell.wallUp    ? 1 : 0);
                maze_str += " " + std::to_string(cell.wallDown  ? 1 : 0);
                maze_str += " " + std::to_string(cell.wallLeft  ? 1 : 0);
                maze_str += " " + std::to_string(cell.wallRight ? 1 : 0);
              }
            }

            send(client_fds[i], maze_str.c_str(), (int)maze_str.size(), 0);
            std::cout << "[Server] Sent maze to P" << i << "\n";

            // ITEMS 패킷 전송
            const auto& items = server.getItems();
            std::string item_str = "ITEMS " + std::to_string(items.size());
            for (const auto& item : items) {
              if (item.active) {
                item_str += " " + std::to_string(item.id) + " " +
                            std::to_string(item.row) + " " +
                            std::to_string(item.col) + " " +
                            std::to_string(item.type);
              }
            }
            send(client_fds[i], item_str.c_str(), (int)item_str.size(), 0);
            std::cout << "[Server] Sent maze + items to P" << i << "\n";
            continue;
          }

          if (msg.find("MOVE UP") == 0) {
            server.handleMoveRequest(i, Direction::Up);
          } else if (msg.find("MOVE DOWN") == 0) {
            server.handleMoveRequest(i, Direction::Down);
          } else if (msg.find("MOVE LEFT") == 0) {
            server.handleMoveRequest(i, Direction::Left);
          } else if (msg.find("MOVE RIGHT") == 0) {
            server.handleMoveRequest(i, Direction::Right);
          }
        }
      }

      last_update += UPDATE_INTERVAL;
      if (last_update >= UPDATE_INTERVAL) {
        server.update(UPDATE_INTERVAL);
        last_update = 0.0f;
      }

      last_broadcast += UPDATE_INTERVAL;
      if (last_broadcast >= BROADCAST_INTERVAL) {
        broadcastGameState(server, client_fds, num_clients);
        last_broadcast = 0.0f;
      }

      if (server.isGameOver()) {
        std::cout << "[Server] Game over. Winner: Player " << server.winnerId() << "\n";

        // GAMEOVER 메시지 전송
        std::string gameOverMsg = "GAMEOVER " + std::to_string(server.winnerId());
        for (int i = 0; i < num_clients; ++i) {
          if (client_fds[i] != INVALID_SOCKET) {
            send(client_fds[i], gameOverMsg.c_str(), (int)gameOverMsg.size(), 0);
          }
        }

        // 클라이언트가 메시지를 받을 시간 주기
        Sleep(100); // 100ms 대기
        break;
      }
    }

    Sleep(1);
  }

  for (int i = 0; i < num_clients; ++i) {
    if (client_fds[i] != INVALID_SOCKET) closesocket(client_fds[i]);
  }

  closesocket(server_fd);
  WSACleanup();

  return 0;
}
