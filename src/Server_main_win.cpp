#include "Server.h"

#include <mswsock.h>
#include <winsock2.h>
#include <ws2ipdef.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include <iostream>
#include <string>

#define poll WSAPoll
#define pollfd WSAPOLLFD

static const int PORT = 12345;

int Server::runServer() {
  // Winsock 초기화
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    std::cout << "[Server] WSAStartup failed\n";
    return -1;
  }

  std::cout << "[Server] Listening on port " << PORT << std::endl;

  // 서버 소켓 생성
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

  pollfd fds[3];  // 0=server, 1,2=clients
  fds[0].fd = server_fd;
  fds[0].events = POLLIN;

  SOCKET client_fds[2] = {INVALID_SOCKET, INVALID_SOCKET};
  int num_clients = 0;
  bool game_started = false;  // ✅ 게임 시작 플래그

  float last_update = 0.0f;
  float delta_time = 0.016f;

  std::cout << "[Server] Waiting for 2 clients to connect...\n";

  while (true) {  // ✅ 무한 루프로 변경
    int ret = poll(fds, num_clients + 1, 100);
    if (ret < 0) break;

    // 새 클라이언트 접속
    if (fds[0].revents & POLLIN) {
      SOCKET client_fd = accept(server_fd, nullptr, nullptr);
      if (client_fd != INVALID_SOCKET && num_clients < 2) {
        client_fds[num_clients] = client_fd;
        fds[num_clients + 1].fd = client_fd;
        fds[num_clients + 1].events = POLLIN;

        // ✅ 플레이어 추가
        addPlayer("Client" + std::to_string(num_clients + 1));
        num_clients++;

        std::cout << "[Server] Client " << num_clients << " connected\n";

        // ✅ 2명 모두 접속 시 게임 시작
        if (num_clients == 2 && !game_started) {
          generateMaze(20, 20); // 100,100인데 테스트용으로 줄였음
          startGame();
          game_started = true;
          std::cout << "[Server] Both players connected. Game started!\n";
        }
      }
    }

    // ✅ 게임이 시작된 후에만 메시지 처리
    if (game_started) {
      // 클라이언트 메시지 처리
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
          std::cout << "[Server] Recv from P" << i << ": " << msg << std::endl;

          // 이동 명령 파싱
          if (msg.find("MOVE UP") == 0) {
            handleMoveRequest(i, Direction::Up);
          } else if (msg.find("MOVE DOWN") == 0) {
            handleMoveRequest(i, Direction::Down);
          } else if (msg.find("MOVE LEFT") == 0) {
            handleMoveRequest(i, Direction::Left);
          } else if (msg.find("MOVE RIGHT") == 0) {
            handleMoveRequest(i, Direction::Right);
          } else if (msg.find("INIT") == 0) {
            // INIT: 미로 데이터 전송
            ServerSnapshot snap = getSnapshotFor(i);
            
            int rows = static_cast<int>(snap.cells.size());
            int cols = rows > 0 ? static_cast<int>(snap.cells[0].size()) : 0;

            //패킷 포멧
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
    continue;
          }

          // 위치 스냅샷 전송
          ServerSnapshot snap = getSnapshotFor(i);
          std::string snap_str = "SNAP " + std::to_string(snap.myRow) + " " +
                                 std::to_string(snap.myCol) + " " +
                                 std::to_string(snap.otherRow) + " " +
                                 std::to_string(snap.otherCol);

          send(client_fds[i], snap_str.c_str(), (int)snap_str.size(), 0);
          std::cout << "[Server] Sent to P" << i << ": " << snap_str << "\n";
          continue;
        }
      }

      // 게임 내부 타이머 업데이트
      last_update += delta_time;
      if (last_update > 0.1f) {
        update(delta_time);
        last_update = 0.0f;
      }

      // ✅ 게임 종료 확인
      if (isGameOver()) {
        std::cout << "[Server] Game over. Winner: Player " << winnerId() << "\n";
        break;
      }
    }
  }

  // 소켓 정리
  for (int i = 0; i < num_clients; ++i) {
    if (client_fds[i] != INVALID_SOCKET) closesocket(client_fds[i]);
  }

  closesocket(server_fd);
  WSACleanup();

  return 0;
}

int main() {
  Server s;
  return s.runServer();
}
