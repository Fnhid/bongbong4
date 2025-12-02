#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <string>

#include "Server.h"

static const int PORT = 12345;

int Server::runServer() {
  // 미로 생성 & 플레이어 초기화

  std::cout << "[Server] Listening on port " << PORT << std::endl;

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) return -1;

  int opt = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  struct sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(PORT);

  if(bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0){
	std::cout << "[Server] bind fail\n";
close(server_fd);
return -1;
	}
  listen(server_fd, 2);

  struct pollfd fds[3];  // 0=server, 1,2=clients
  fds[0].fd = server_fd;
  fds[0].events = POLLIN;

  int client_fds[2] = {-1, -1};
  int num_clients = 0;
bool game_started = false;
  float last_update = 0.0f;
  float delta_time = 0.016f;
 std::cout << "[Server] Waiting for 2 clients to connect...\n";

  while (true) {  // ✅ 무한 루프로 변경
    int ret = poll(fds, num_clients + 1, 100);
    if (ret < 0) break;

    // 새 클라이언트 연결
    if (fds[0].revents & POLLIN) {
      int client_fd = accept(server_fd, nullptr, nullptr);
      if (client_fd >= 0 && num_clients < 2) {
        client_fds[num_clients] = client_fd;
        fds[num_clients + 1].fd = client_fd;
        fds[num_clients + 1].events = POLLIN;

        // ✅ 플레이어 추가
        addPlayer("Client" + std::to_string(num_clients + 1));
        num_clients++;

        std::cout << "[Server] Client " << num_clients << " connected\n";

        // ✅ 2명 모두 접속 시 게임 시작
        if (num_clients == 2 && !game_started) {
          generateMaze(100, 100);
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
            close(client_fds[i]);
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

            std::string maze_str = "MAZE";
            for (const auto& row : snap.cells) {
              for (const auto& cell : row) {
                maze_str += " " + std::to_string(cell.type);
              }
            }
            send(client_fds[i], maze_str.c_str(), maze_str.size(), 0);
            std::cout << "[Server] Sent maze to P" << i << "\n";
          }

          // 위치 스냅샷 전송
          ServerSnapshot snap = getSnapshotFor(i);
          std::string snap_str = "SNAP " + std::to_string(snap.myRow) + " " +
                                 std::to_string(snap.myCol) + " " +
                                 std::to_string(snap.otherRow) + " " +
                                 std::to_string(snap.otherCol);
          send(client_fds[i], snap_str.c_str(), snap_str.size(), 0);
          std::cout << "[Server] Sent to P" << i << ": " << snap_str << "\n";
        }
      }

      // 타이머 업데이트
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
    if (client_fds[i] >= 0) close(client_fds[i]);
  }
  close(server_fd);

  return 0;
}

int main() {
  Server s;
  return s.runServer();
}