#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#define GL_SILENCE_DEPRECATION
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <math.h>

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "MazeGame.h"
#include "MazeTypes.h"

// ===== 전역 상태 =====
SOCKET g_sock = INVALID_SOCKET;
int g_myId = 0;
int g_width = 800;
int g_height = 600;
MazeGame g_game;
bool g_gameOver = false;

bool g_keyStates[4] = {false, false, false, false};
enum KeyIndex { KEY_W = 0, KEY_A = 1, KEY_S = 2, KEY_D = 3 };
float g_myVisibility = 15.0f;
float g_speedTimer   = 0.0f;
float g_visionTimer  = 0.0f;

void parseSnapshot(const char* buf) {
    std::string msg(buf);

    // =====================
    // MAZE 처리
    // =====================
    if (msg.rfind("MAZE", 0) == 0) {
        std::stringstream ss(msg);

        std::string header;
        ss >> header;

        int rows, cols;
        ss >> rows >> cols;

        std::vector<std::vector<MazeCell>> cells(
            rows, std::vector<MazeCell>(cols));

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                int type, wu, wd, wl, wr;
                ss >> type >> wu >> wd >> wl >> wr;

                MazeCell cell;
                cell.type      = type;
                cell.wallUp    = (wu != 0);
                cell.wallDown  = (wd != 0);
                cell.wallLeft  = (wl != 0);
                cell.wallRight = (wr != 0);

                cells[r][c] = cell;
            }
        }

        g_game.setMaze(cells, 1.0f);
        return;  // MAZE면 여기서 끝
    }

    // =====================
    // SNAP 처리 (9개 float)
    // =====================
    float myX, myY, myZ, otX, otY, otZ, myVis, speedT, visT;

    int n = sscanf(buf, "SNAP %f %f %f %f %f %f %f %f %f",
                   &myX, &myY, &myZ,
                   &otX, &otY, &otZ,
                   &myVis, &speedT, &visT);

    if (n == 9) {
        g_game.setMyPosition(myX, myY, myZ);
        g_game.setOtherPosition(otX, otY, otZ);
        g_myVisibility = myVis;
        g_speedTimer   = speedT;
        g_visionTimer  = visT;

        // 아이템 지우기 (있다면 유지)
        g_game.clearItemAtWorldPos(myX, myZ);
        g_game.clearItemAtWorldPos(otX, otZ);
    } else {
        // 디버그용으로 잠깐 켜두면 좋음
        // std::cout << "[WARN] SNAP parse failed: '" << buf << "' (n=" << n << ")\n";
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
  g_width = width;
  g_height = (height == 0 ? 1 : height);
  glViewport(0, 0, g_width, g_height);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  float aspect = (float)g_width / (float)g_height;
  float fovy = 60.0f, zNear = 0.1f, zFar = 500.0f;
  float top = zNear * tanf(fovy * 3.1415926535f / 360.0f);
  float bottom = -top;
  float right = top * aspect;
  float left = -right;

  glFrustum(left, right, bottom, top, zNear, zFar);
  glMatrixMode(GL_MODELVIEW);
}

void myLookAt(float eyeX, float eyeY, float eyeZ, float centerX, float centerY,
              float centerZ, float upX, float upY, float upZ) {
  float fx = centerX - eyeX;
  float fy = centerY - eyeY;
  float fz = centerZ - eyeZ;
  float flen = sqrtf(fx * fx + fy * fy + fz * fz);
  fx /= flen;
  fy /= flen;
  fz /= flen;

  float ulen = sqrtf(upX * upX + upY * upY + upZ * upZ);
  upX /= ulen;
  upY /= ulen;
  upZ /= ulen;

  float sx = fy * upZ - fz * upY;
  float sy = fz * upX - fx * upZ;
  float sz = fx * upY - fy * upX;

  float slen = sqrtf(sx * sx + sy * sy + sz * sz);
  sx /= slen;
  sy /= slen;
  sz /= slen;

  float ux = sy * fz - sz * fy;
  float uy = sz * fx - sx * fz;
  float uz = sx * fy - sy * fx;

  float m[16] = {
    sx, ux, -fx, 0,
    sy, uy, -fy, 0,
    sz, uz, -fz, 0,
    0, 0, 0, 1
  };

  glMultMatrixf(m);
  glTranslatef(-eyeX, -eyeY, -eyeZ);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action,
                  int mods) {
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, GLFW_TRUE);
    return;
  }

  if (g_gameOver) return;

  bool pressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
  bool released = (action == GLFW_RELEASE);

  if (key == GLFW_KEY_W) {
    if (pressed) g_keyStates[KEY_W] = true;
    if (released) g_keyStates[KEY_W] = false;
  } else if (key == GLFW_KEY_A) {
    if (pressed) g_keyStates[KEY_A] = true;
    if (released) g_keyStates[KEY_A] = false;
  } else if (key == GLFW_KEY_S) {
    if (pressed) g_keyStates[KEY_S] = true;
    if (released) g_keyStates[KEY_S] = false;
  } else if (key == GLFW_KEY_D) {
    if (pressed) g_keyStates[KEY_D] = true;
    if (released) g_keyStates[KEY_D] = false;
  }
}

void sendInputToServer() {
  std::string cmd;

  if (g_keyStates[KEY_W]) {
    cmd = "MOVE UP";
  } else if (g_keyStates[KEY_S]) {
    cmd = "MOVE DOWN";
  } else if (g_keyStates[KEY_A]) {
    cmd = "MOVE LEFT";
  } else if (g_keyStates[KEY_D]) {
    cmd = "MOVE RIGHT";
  } else {
    cmd = "STOP";
  }

  send(g_sock, cmd.c_str(), (int)cmd.size(), 0);
}

void receiveFromServer() {
  char buf[2048];
  int len = recv(g_sock, buf, sizeof(buf) - 1, 0);

  if (len > 0) {
    buf[len] = 0;
  // ✅ GAMEOVER 처리
    if (strncmp(buf, "GAMEOVER", 8) == 0) {
      int winner;
      if (sscanf(buf, "GAMEOVER %d", &winner) == 1) {
        std::cout << "[Client] Game over! Winner: Player " << winner << "\n";
      } else {
        std::cout << "[Client] Game over!\n";
      }
      g_gameOver = true;           // 메인 루프 탈출 트리거
      return;
    }


    parseSnapshot(buf);
  } else if (len == SOCKET_ERROR) {
    int err = WSAGetLastError();
    if (err != WSAEWOULDBLOCK) {
      std::cout << "[Client] recv error: " << err << "\n";
    }
  }
}

bool initGLFW_GLAD(GLFWwindow*& window) {
  if (!glfwInit()) return false;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

  window = glfwCreateWindow(g_width, g_height, "Maze Client", NULL, NULL);
  if (!window) {
    glfwTerminate();
    return false;
  }

  glfwMakeContextCurrent(window);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cerr << "Failed to load GLAD\n";
    return false;
  }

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

  Vec3 c = g_game.getMyWorldCenter();

  float vis = g_myVisibility;
  // 안전 범위(원하면 숫자 조절 가능)
  if (vis < 5.0f)  vis = 5.0f;
  if (vis > 35.0f) vis = 35.0f;

  float cameraHeight = 10.0f + g_myVisibility * 0.5f;  // ← 4번에서 바꿀 값, 밑에서 다시 설명
  myLookAt(
    c.x,
    cameraHeight,
    c.z,
    c.x, 0.0f, c.z,
    0.0f, 0.0f, -1.0f
  );

  g_game.draw();

  // ===== 2D HUD 모드 전환 =====
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, g_width, 0, g_height, -1, 1);

  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  // 타이머를 0~1로 정규화 (서버에서 5초 사용중이면 5.0 기준)
  float speedRatio  = (g_speedTimer   > 5.0f) ? 1.0f : g_speedTimer   / 5.0f;
  float visionRatio = (g_visionTimer  > 5.0f) ? 1.0f : g_visionTimer  / 5.0f;
  if (speedRatio  < 0.0f) speedRatio  = 0.0f;
  if (visionRatio < 0.0f) visionRatio = 0.0f;

  // 속도 타이머 바 (왼쪽 아래)
  float barWidth  = 150.0f;
  float barHeight = 10.0f;
  float x0 = 20.0f;
  float y0 = 30.0f;

  glDisable(GL_DEPTH_TEST); // HUD는 깊이 무시

  // 회색 바테두리
  glColor3f(0.3f, 0.3f, 0.3f);
  glBegin(GL_QUADS);
    glVertex2f(x0,           y0);
    glVertex2f(x0+barWidth,  y0);
    glVertex2f(x0+barWidth,  y0+barHeight);
    glVertex2f(x0,           y0+barHeight);
  glEnd();

  // 속도 남은 시간 바 (예: 노란색 느낌)
  glColor3f(0.9f, 0.9f, 0.2f);
  glBegin(GL_QUADS);
    glVertex2f(x0,                  y0);
    glVertex2f(x0+barWidth*speedRatio, y0);
    glVertex2f(x0+barWidth*speedRatio, y0+barHeight);
    glVertex2f(x0,                  y0+barHeight);
  glEnd();

  // 시야 타이머 바 (그 위)
  y0 += 20.0f;
  glColor3f(0.3f, 0.3f, 0.3f);
  glBegin(GL_QUADS);
    glVertex2f(x0,           y0);
    glVertex2f(x0+barWidth,  y0);
    glVertex2f(x0+barWidth,  y0+barHeight);
    glVertex2f(x0,           y0+barHeight);
  glEnd();

  glColor3f(0.2f, 0.6f, 0.9f);
  glBegin(GL_QUADS);
    glVertex2f(x0,                     y0);
    glVertex2f(x0+barWidth*visionRatio, y0);
    glVertex2f(x0+barWidth*visionRatio, y0+barHeight);
    glVertex2f(x0,                     y0+barHeight);
  glEnd();

  glEnable(GL_DEPTH_TEST);

  // 원래 3D 설정 복구
  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
}


int main() {
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    std::cerr << "WSAStartup failed\n";
    return -1;
  }

  GLFWwindow* window = nullptr;
  if (!initGLFW_GLAD(window)) {
    WSACleanup();
    return -1;
  }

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

  g_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (g_sock == INVALID_SOCKET) {
    std::cerr << "[Client] socket() failed.\n";
    WSACleanup();
    return -1;
  }

  sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons(serverPort);
  inet_pton(AF_INET, serverIP.c_str(), &addr.sin_addr);

  if (connect(g_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
    std::cerr << "[Client] Connection failed\n";
    closesocket(g_sock);
    WSACleanup();
    return -1;
  }

  std::cout << "[Client] Connected to server\n";

  std::string initCmd = "INIT";
  send(g_sock, initCmd.c_str(), (int)initCmd.size(), 0);

  {
    char buf[65536];
    int len = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
      buf[len] = 0;
      parseSnapshot(buf);
    } else {
      std::cout << "[Client] INIT recv failed\n";
      closesocket(g_sock);
      WSACleanup();
      return -1;
    }
  }

  u_long mode = 1;
  ioctlsocket(g_sock, FIONBIO, &mode);

  double lastInputTime = glfwGetTime();
  double lastReceiveTime = glfwGetTime();
  const double INPUT_INTERVAL = 0.05;
  const double RECEIVE_INTERVAL = 0.016;

  while (!glfwWindowShouldClose(window) && !g_gameOver) {
    double currentTime = glfwGetTime();

    if (currentTime - lastInputTime >= INPUT_INTERVAL) {
      sendInputToServer();
      lastInputTime = currentTime;
    }

    if (currentTime - lastReceiveTime >= RECEIVE_INTERVAL) {
      receiveFromServer();
      lastReceiveTime = currentTime;
    }

    render();
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  g_gameOver = true;
  closesocket(g_sock);
  WSACleanup();
  glfwTerminate();

  return 0;
}
