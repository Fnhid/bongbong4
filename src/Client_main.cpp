#ifndef CLI_WIN_REQ_HEADERS
#define CLI_WIN_REQ_HEADERS

// Windows 소켓
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

// OpenGL + GLFW
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "MazeGame.h"
#include "MazeTypes.h"

#endif

// ===== 전역 상태 =====
SOCKET g_sock = INVALID_SOCKET;
int g_myId = 0;
int g_width = 800;
int g_height = 600;
std::map<int, Item> g_items;
MazeGame g_game;
bool g_gameOver = false;

bool g_keyStates[4] = {false, false, false, false};
enum KeyIndex { KEY_W = 0, KEY_A = 1, KEY_S = 2, KEY_D = 3 };

// 카메라 설정
float g_myVisibility = 15.0f;
float g_gameStartTime = 0.0f;
const float CAMERA_INITIAL_HEIGHT = 10.0f;
const float CAMERA_ZOOM_OUT_RATE = 0.1f;
const float CAMERA_MAX_HEIGHT = 40.0f;

// Vision 카메라 보너스
bool g_visionActive = false;
float g_visionEndTime = 0.0f;
float g_cameraBonusHeight = 0.0f;
std::vector<int> g_prevActiveIds;

// 아이템 타이머 (HUD)
float g_speedTimer = 0.0f;
float g_visionTimer = 0.0f;

// deltaTime 계산용
double g_lastFrameTime = 0.0;

// ------------------------------
// Vision 보너스 랜덤
// ------------------------------
float randomInRange(float minV, float maxV) {
  float r = static_cast<float>(rand()) / RAND_MAX;
  return minV + r * (maxV - minV);
}

void onVisionItemPicked() {
  double now = glfwGetTime();
  const float MIN_BONUS = -3.0f;
  const float MAX_BONUS = 10.0f;
  const float VISION_DURATION = 5.0f;

  g_cameraBonusHeight = randomInRange(MIN_BONUS, MAX_BONUS);
  g_visionActive = true;
  g_visionEndTime = (float)now + VISION_DURATION;
  g_visionTimer = VISION_DURATION;

  std::cout << "[Vision] ACTIVATED! bonus=" << g_cameraBonusHeight << "\n";
}

void onSpeedItemPicked() {
  const float SPEED_DURATION = 5.0f;
  g_speedTimer = SPEED_DURATION;
  std::cout << "[Speed] ACTIVATED!\n";
}

// =========================================================
//            서버 메시지 파싱
// =========================================================
void parseSnapshot(const char* buf) {
  std::string msg(buf);

  std::cout << "[Client] Received: " << msg.substr(0, 50) << "...\n";

  // GAMEOVER
  if (msg.rfind("GAMEOVER", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    int winnerId;
    ss >> header >> winnerId;

    g_gameOver = true;
    std::cout << "\n========================================\n";
    std::cout << "         GAME OVER!\n";
    std::cout << "         Winner: Player " << winnerId << "\n";
    std::cout << "========================================\n";
    return;
  }

  // ITEMS
  if (msg.rfind("ITEMS", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    int count;
    ss >> header >> count;

    std::cout << "[Client] ===== ITEMS Packet: count=" << count << " =====\n";

    for (int i = 0; i < count; ++i) {
      int id, row, col, type;
      if (ss >> id >> row >> col >> type) {
        g_items[id] = {id, row, col, type, true};
        g_game.addItem(id, row, col, type);
        std::cout << "[Client] Item " << id << " loaded\n";
      }
    }
    return;
  }

  // MAZE
  if (msg.rfind("MAZE", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    ss >> header;

    int rows, cols;
    if (!(ss >> rows >> cols)) {
      std::cout << "[Client] MAZE parse failed\n";
      return;
    }

    std::vector<std::vector<MazeCell>> cells(rows, std::vector<MazeCell>(cols));

    for (int r = 0; r < rows; ++r) {
      for (int c = 0; c < cols; ++c) {
        int type, wu, wd, wl, wr;
        ss >> type >> wu >> wd >> wl >> wr;

        MazeCell cell;
        cell.type = type;
        cell.wallUp = (wu != 0);
        cell.wallDown = (wd != 0);
        cell.wallLeft = (wl != 0);
        cell.wallRight = (wr != 0);

        cells[r][c] = cell;
      }
    }

    g_game.setMaze(cells, 5.0f);
    return;
  }

  // SNAP
  // SNAP
  if (msg.rfind("SNAP", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    float myX, myY, myZ;
    float otX, otY, otZ;
    float myVis;
    int activeCount;

    ss >> header >> myX >> myY >> myZ >> otX >> otY >> otZ >> myVis >>
        activeCount;

    g_game.setMyPosition(myX, myY, myZ);
    g_game.setOtherPosition(otX, otY, otZ);
    g_myVisibility = myVis;

    std::vector<int> activeIds;
    for (int i = 0; i < activeCount; ++i) {
      int id;
      if (ss >> id) activeIds.push_back(id);
    }

    // ===== 아이템 픽업 감지 (내 주변에 있었던 아이템만) =====
    const float CELL_SIZE = 5.0f;
    const float PICKUP_RADIUS = 1.5f;  // 서버 handleItemIfAny와 동일
    const float EPS = 0.1f;            // 여유분

    for (int prevId : g_prevActiveIds) {
      bool stillActive = false;
      for (int curId : activeIds) {
        if (curId == prevId) {
          stillActive = true;
          break;
        }
      }

      if (!stillActive) {
        auto it = g_items.find(prevId);
        if (it != g_items.end()) {
          const Item& item = it->second;

          float itemX = (item.col + 0.5f) * CELL_SIZE;
          float itemZ = (item.row + 0.5f) * CELL_SIZE;

          float dx = myX - itemX;
          float dz = myZ - itemZ;
          float dist = std::sqrt(dx * dx + dz * dz);

          // 아이템이 내 캐릭터 근처였을 때만 "내가 먹은 것"으로 간주
          if (dist <= PICKUP_RADIUS + EPS) {
            if (item.type == 4)
              onVisionItemPicked();
            else if (item.type == 2)
              onSpeedItemPicked();
          }
        }
      }
    }

    g_prevActiveIds = activeIds;

    g_game.updateItemStates(activeIds);

    // 로컬 g_items active 플래그 갱신
    for (auto& kv : g_items) kv.second.active = false;
    for (int id : activeIds) {
      auto it = g_items.find(id);
      if (it != g_items.end()) it->second.active = true;
    }

    return;
  }

  std::cout << "[Client] Unknown packet\n";
}

// =========================================================
//                    OpenGL 콜백
// =========================================================
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
  g_width = width;
  g_height = (height == 0 ? 1 : height);

  glViewport(0, 0, g_width, g_height);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  float aspect = (float)g_width / (float)g_height;
  float fovy = 60.0f;
  float zNear = 0.1f, zFar = 500.0f;

  float top = zNear * tanf(fovy * 3.1415926535f / 360.0f);
  glFrustum(-top * aspect, top * aspect, -top, top, zNear, zFar);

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

  float m[16] = {sx, ux, -fx, 0, sy, uy, -fy, 0, sz, uz, -fz, 0, 0, 0, 0, 1};

  glMultMatrixf(m);
  glTranslatef(-eyeX, -eyeY, -eyeZ);
}

// =========================================================
//                   키 입력 처리
// =========================================================
void key_callback(GLFWwindow* window, int key, int scancode, int action,
                  int mods) {
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, true);
    return;
  }

  if (g_gameOver) return;

  bool pressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
  bool released = (action == GLFW_RELEASE);

  if (key == GLFW_KEY_W) g_keyStates[KEY_W] = pressed;
  if (key == GLFW_KEY_A) g_keyStates[KEY_A] = pressed;
  if (key == GLFW_KEY_S) g_keyStates[KEY_S] = pressed;
  if (key == GLFW_KEY_D) g_keyStates[KEY_D] = pressed;
}

// =========================================================
//         서버로 입력 전송
// =========================================================
void sendInputToServer() {
  std::string cmd;

  if (g_keyStates[KEY_W])
    cmd = "MOVE UP";
  else if (g_keyStates[KEY_S])
    cmd = "MOVE DOWN";
  else if (g_keyStates[KEY_A])
    cmd = "MOVE LEFT";
  else if (g_keyStates[KEY_D])
    cmd = "MOVE RIGHT";
  else
    cmd = "STOP";

  send(g_sock, cmd.c_str(), (int)cmd.size(), 0);
}

// =========================================================
//           서버에서 비동기 수신
// =========================================================
void receiveFromServer() {
  char buf[2048];
  int len = recv(g_sock, buf, sizeof(buf) - 1, 0);

  if (len > 0) {
    buf[len] = 0;
    parseSnapshot(buf);
  } else if (len < 0) {
    int err = WSAGetLastError();
    if (err != WSAEWOULDBLOCK)
      std::cout << "[Client] recv error: " << err << "\n";
  } else if (len == 0) {
    std::cout << "[Client] Server disconnected\n";
    g_gameOver = true;
  }
}

// =========================================================
//         GLFW + GLAD 초기화
// =========================================================
bool initGLFW_GLAD(GLFWwindow*& window) {
  if (!glfwInit()) return false;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

  window = glfwCreateWindow(g_width, g_height, "Maze Client (Windows)", nullptr,
                            nullptr);
  if (!window) {
    glfwTerminate();
    return false;
  }

  glfwMakeContextCurrent(window);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to load GLAD\n";
    return false;
  }

  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetKeyCallback(window, key_callback);

  glEnable(GL_DEPTH_TEST);
  glClearColor(0.1f, 0.1f, 0.1f, 1);

  framebuffer_size_callback(window, g_width, g_height);
  return true;
}

// =========================================================
//                    HUD 렌더링
// =========================================================
void renderHUD() {
  const float BAR_WIDTH = 200;
  const float BAR_HEIGHT = 20;
  const float PADDING = 10;
  const float ITEM_DURATION = 5;

  auto drawBar = [&](float x, float y, float ratio, float r, float g, float b) {
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + BAR_WIDTH, y);
    glVertex2f(x + BAR_WIDTH, y + BAR_HEIGHT);
    glVertex2f(x, y + BAR_HEIGHT);
    glEnd();

    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + BAR_WIDTH * ratio, y);
    glVertex2f(x + BAR_WIDTH * ratio, y + BAR_HEIGHT);
    glVertex2f(x, y + BAR_HEIGHT);
    glEnd();
  };

  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, g_width, g_height, 0, -1, 1);

  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  glDisable(GL_DEPTH_TEST);

  if (g_speedTimer > 0)
    drawBar(PADDING, PADDING, g_speedTimer / ITEM_DURATION, 0, 0.5f, 1);

  if (g_visionTimer > 0)
    drawBar(PADDING, PADDING + BAR_HEIGHT + PADDING,
            g_visionTimer / ITEM_DURATION, 1, 1, 0);

  glEnable(GL_DEPTH_TEST);

  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
}

// =========================================================
//                      렌더링
// =========================================================
void render() {
  double now = glfwGetTime();
  float delta = (float)(now - g_lastFrameTime);
  g_lastFrameTime = now;

  if (g_speedTimer > 0) {
    g_speedTimer -= delta;
    if (g_speedTimer < 0) g_speedTimer = 0;
  }
  if (g_visionTimer > 0) {
    g_visionTimer -= delta;
    if (g_visionTimer < 0) g_visionTimer = 0;
  }

  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glLoadIdentity();

  Vec3 c = g_game.getMyWorldCenter();
  float elapsed = (float)(now - g_gameStartTime);

  float baseH = CAMERA_INITIAL_HEIGHT + elapsed * CAMERA_ZOOM_OUT_RATE;

  if (g_visionActive && now >= g_visionEndTime) {
    g_visionActive = false;
    g_cameraBonusHeight = 0;
  }

  float camH = baseH + (g_visionActive ? g_cameraBonusHeight : 0);
  if (camH > CAMERA_MAX_HEIGHT) camH = CAMERA_MAX_HEIGHT;

  myLookAt(c.x, camH, c.z, c.x, 0, c.z, 0, 0, -1);

  g_game.draw();
  renderHUD();
}

// =========================================================
//                         MAIN
// =========================================================
int main() {
  // Winsock 초기화
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    std::cout << "[Client] WSAStartup failed\n";
    return -1;
  }

  GLFWwindow* window = nullptr;
  if (!initGLFW_GLAD(window)) return -1;

  std::string ip;
  std::cout << "Server IP (default 127.0.0.1): ";
  std::getline(std::cin, ip);
  if (ip.empty()) ip = "127.0.0.1";

  std::string portStr;
  int port = 12345;
  std::cout << "Port (default 12345): ";
  std::getline(std::cin, portStr);
  if (!portStr.empty()) port = std::stoi(portStr);

  g_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (g_sock == INVALID_SOCKET) {
    std::cout << "[Client] socket() failed\n";
    return -1;
  }

  sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

  if (connect(g_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
    std::cout << "[Client] connect failed\n";
    closesocket(g_sock);
    return -1;
  }

  std::cout << "[Client] Connected to server\n";

  // INIT
  send(g_sock, "INIT", 4, 0);

  {
    char buf[65536];
    int len = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
      buf[len] = 0;
      parseSnapshot(buf);
    }
  }
  {
    char buf[65536];
    int len = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
      buf[len] = 0;
      parseSnapshot(buf);
    }
  }

  // non-blocking 소켓 설정
  u_long mode = 1;
  ioctlsocket(g_sock, FIONBIO, &mode);

  g_gameStartTime = glfwGetTime();
  g_lastFrameTime = g_gameStartTime;

  double lastInput = glfwGetTime();
  double lastRecv = glfwGetTime();

  const double INPUT_INTERVAL = 0.05;
  const double RECV_INTERVAL = 0.016;

  while (!glfwWindowShouldClose(window) && !g_gameOver) {
    double now = glfwGetTime();

    if (now - lastInput >= INPUT_INTERVAL) {
      sendInputToServer();
      lastInput = now;
    }

    if (now - lastRecv >= RECV_INTERVAL) {
      receiveFromServer();
      lastRecv = now;
    }

    render();
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  closesocket(g_sock);
  WSACleanup();
  glfwTerminate();
  return 0;
}
