#ifndef CLI_MAC_REQ_HEADERS
#define CLI_MAC_REQ_HEADERS
#define GL_SILENCE_DEPRECATION
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <arpa/inet.h>
#include <math.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <sstream>

#include "MazeGame.h"
#include "MazeTypes.h"
#endif

// init setting
int g_sock = -1;
int g_myId = 0;
int g_width = 800;
int g_height = 600;
float g_cameraHeight = 12.0f;
MazeGame g_game;
bool g_gameOver = false;

void parseSnapshot(const char* buf) {
  std::string msg(buf);

  if (msg.find("MAZE") == 0) {
    std::stringstream ss(msg);

    std::string header;
    ss >> header;

    const int ROW = 100;
    const int COL = 100;

    std::vector<std::vector<MazeCell>> cells(ROW, std::vector<MazeCell>(COL));

    int type;
    for (int r = 0; r < ROW; r++) {
      for (int c = 0; c < COL; c++) {
        ss >> type;
        MazeCell cell;
        cell.type = type;
        cells[r][c] = cell;
      }
    }

    g_game.setMaze(cells, 1.0f);
    std::cout << "[Client] Maze parsed & applied\n";
    return;
  }

  int myR, myC, otR, otC;
  if (sscanf(buf, "SNAP %d %d %d %d", &myR, &myC, &otR, &otC) == 4) {
    ServerSnapshot snap;
    snap.myRow = myR;
    snap.myCol = myC;
    snap.otherRow = otR;
    snap.otherCol = otC;
    g_game.applySnapshot(snap, g_myId);
  }
}

void parseMaze(const char* buf) {
  std::string msg(buf);
  std::stringstream ss(msg);

  std::string header;
  ss >> header;  // "MAZE"

  const int ROW = 20;
  const int COL = 20;

  std::vector<std::vector<MazeCell>> cells(ROW, std::vector<MazeCell>(COL));

  int type;
  for (int r = 0; r < ROW; r++) {
    for (int c = 0; c < COL; c++) {
      ss >> type;
      MazeCell cell;
      cell.type = type;

      // 🔥 벽 정보 추출 불가 → 서버는 단순 type만 보냄
      // 벽 데이터는 MazeCell.wallUp 등 DFS 생성 시 이미 들어감
      // 현재 구조는 "type만" 보내므로 벽 정보는 기본값 0

      cells[r][c] = cell;
    }
  }

  // MazeGame에 적용
  g_game.setMaze(cells, 1.0f);

  std::cout << "[Client] Maze parsed & applied\n";
}

// ===== OpenGL 콜백 (동일) =====
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
  g_width = width;
  g_height = (height == 0 ? 1 : height);
  glViewport(0, 0, g_width, g_height);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  float aspect = static_cast<float>(g_width) / static_cast<float>(g_height);
  float fovy = 60.0f, zNear = 0.1f, zFar = 100.0f;
  float top = zNear * std::tanf(fovy * 3.1415926535f / 360.0f);
  float bottom = -top, right = top * aspect, left = -right;

  glFrustum(left, right, bottom, top, zNear, zFar);
  glMatrixMode(GL_MODELVIEW);
}

void myLookAt(float eyeX, float eyeY, float eyeZ, float centerX, float centerY,
              float centerZ, float upX, float upY, float upZ) {
  // 기존 코드 동일
  float fx = centerX - eyeX, fy = centerY - eyeY, fz = centerZ - eyeZ;
  float flen = std::sqrt(fx * fx + fy * fy + fz * fz);
  fx /= flen;
  fy /= flen;
  fz /= flen;

  float ulen = std::sqrt(upX * upX + upY * upY + upZ * upZ);
  upX /= ulen;
  upY /= ulen;
  upZ /= ulen;

  float sx = fy * upZ - fz * upY, sy = fz * upX - fx * upZ,
        sz = fx * upY - fy * upX;
  float slen = std::sqrt(sx * sx + sy * sy + sz * sz);
  sx /= slen;
  sy /= slen;
  sz /= slen;

  float ux = sy * fz - sz * fy, uy = sz * fx - sx * fz, uz = sx * fy - sy * fx;

  float m[16] = {sx, ux, -fx, 0.0f, sy,  uy,  -fy, 0.0f,
                 sz, uz, -fz, 0.0f, 0.f, 0.f, 0.f, 1.0f};
  glMultMatrixf(m);
  glTranslatef(-eyeX, -eyeY, -eyeZ);
}

// ===== 키 입력 (소켓 통신) =====
void key_callback(GLFWwindow* window, int key, int scancode, int action,
                  int mods) {
  if (action == GLFW_PRESS || action == GLFW_REPEAT) {
    if (key == GLFW_KEY_ESCAPE) {
      glfwSetWindowShouldClose(window, GLFW_TRUE);
      return;
    }
    if (g_gameOver) return;

    std::string cmd;
    bool hasDir = false;

    if (key == GLFW_KEY_W) {
      cmd = "MOVE UP";
      hasDir = true;
    } else if (key == GLFW_KEY_S) {
      cmd = "MOVE DOWN";
      hasDir = true;
    } else if (key == GLFW_KEY_A) {
      cmd = "MOVE LEFT";
      hasDir = true;
    } else if (key == GLFW_KEY_D) {
      cmd = "MOVE RIGHT";
      hasDir = true;
    }

    if (hasDir) {
      send(g_sock, cmd.c_str(), cmd.size(), 0);

      char buf[256];
      int len = recv(g_sock, buf, sizeof(buf), 0);
      if (len > 0) {
        buf[len] = 0;
        parseSnapshot(buf);
      }
    }
  }
}

bool initGLFW_GLAD(GLFWwindow*& window) {
  if (!glfwInit()) return false;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

  window = glfwCreateWindow(g_width, g_height, "Maze Client", nullptr, nullptr);
  if (!window) {
    glfwTerminate();
    return false;
  }

  glfwMakeContextCurrent(window);
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return false;

  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetKeyCallback(window, key_callback);

  glEnable(GL_DEPTH_TEST);
  glShadeModel(GL_SMOOTH);
  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

  framebuffer_size_callback(window, g_width, g_height);
  return true;
}

void render() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  Vec3 center = g_game.getMyWorldCenter();
  myLookAt(center.x, g_cameraHeight, center.z, center.x, 0.0f, center.z, 0.0f,
           0.0f, -1.0f);

  g_game.draw();
}

// ===== main (소켓 연결) =====
int main() {
  GLFWwindow* window = nullptr;
  if (!initGLFW_GLAD(window)) return -1;

  std::string serverIP;
  int serverPort;

  std::cout << "==========================================\n";
  std::cout << "    Maze Game Client\n";
  std::cout << "==========================================\n";
  std::cout << "Enter server IP (default: 127.0.0.1): ";
  std::getline(std::cin, serverIP);
  if (serverIP.empty()) {
    serverIP = "127.0.0.1";
  }

  std::cout << "Enter server port (default: 12345): ";
  std::string portStr;
  std::getline(std::cin, portStr);
  if (portStr.empty()) {
    serverPort = 12345;
  } else {
    serverPort = std::stoi(portStr);
  }

  std::cout << "Connecting to " << serverIP << ":" << serverPort << "...\n";

  // 소켓 연결
  g_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (g_sock < 0) {
    std::cerr << "[Client] Socket creation failed\n";
    return -1;
  }

  struct sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons(serverPort);
  inet_pton(AF_INET, serverIP.c_str(), &addr.sin_addr);

  if (connect(g_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
    std::cerr << "[Client] Connection failed!\n";
    std::cerr << "  - Check if server is running\n";
    std::cerr << "  - Check IP address: " << serverIP << "\n";
    std::cerr << "  - Check port: " << serverPort << "\n";
    close(g_sock);
    return -1;
  }

  std::cout << "[Client] Connected to server\n";

  // 초기 스냅샷 요청
  std::string initCmd = "INIT";
  send(g_sock, initCmd.c_str(), initCmd.size(), 0);

  char buf[256];
  int len = recv(g_sock, buf, sizeof(buf), 0);
  if (len > 0) {
    buf[len] = 0;
    parseSnapshot(buf);
  }

  // main loop
  while (!glfwWindowShouldClose(window) && !g_gameOver) {
    render();
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  close(g_sock);
  glfwTerminate();
  return 0;
}
