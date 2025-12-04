#ifndef CLI_MAC_REQ_HEADERS
#define CLI_MAC_REQ_HEADERS
#define GL_SILENCE_DEPRECATION
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <fcntl.h>
#include <arpa/inet.h>
#include <math.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>

#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>

#include "MazeGame.h"
#include "MazeTypes.h"
#endif

// ===== 전역 상태 =====
int g_sock = -1;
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
bool  g_visionActive = false;
float g_visionEndTime = 0.0f;
float g_cameraBonusHeight = 0.0f;
std::vector<int> g_prevActiveIds;

// 아이템 타이머 (HUD 표시용)
float g_speedTimer = 0.0f;
float g_visionTimer = 0.0f;

// 이전 프레임 시간 (deltaTime 계산용)
double g_lastFrameTime = 0.0;

// ===== Vision 함수들 =====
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
    g_visionTimer = VISION_DURATION;  // HUD 타이머도 설정

    std::cout << "[Vision] ACTIVATED! bonus=" << g_cameraBonusHeight
              << " duration=" << VISION_DURATION << "s\n";
}

void onSpeedItemPicked() {
    const float SPEED_DURATION = 5.0f;
    g_speedTimer = SPEED_DURATION;
    std::cout << "[Speed] ACTIVATED! duration=" << SPEED_DURATION << "s\n";
}

// ====== 서버 메시지 파싱 ======
void parseSnapshot(const char* buf) {
  std::string msg(buf);

  std::cout << "[Client] Received: " << msg.substr(0, 50) << "...\n";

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

  if (msg.rfind("ITEMS", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    int count;
    ss >> header >> count;

    std::cout << "[Client] ===== ITEMS packet: count=" << count << " =====\n";
    for (int i = 0; i < count; ++i) {
      int id, row, col, type;
      if (ss >> id >> row >> col >> type) {
        g_items[id] = {id, row, col, type, true};
        g_game.addItem(id, row, col, type);
        std::cout << "[Client] Item " << id << ": row=" << row << " col=" << col
                  << " type=" << type << "\n";
      }
    }
    std::cout << "[Client] Loaded " << count << " items\n";
    return;
  }

  if (msg.rfind("MAZE", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    ss >> header;

    int rows, cols;
    if (!(ss >> rows >> cols)) {
      std::cout << "[Client] MAZE header parse failed\n";
      return;
    }

    if (rows <= 0 || cols <= 0) {
      std::cout << "[Client] MAZE invalid size: " << rows << "x" << cols << "\n";
      return;
    }

    std::vector<std::vector<MazeCell>> cells(rows, std::vector<MazeCell>(cols));

    for (int r = 0; r < rows; ++r) {
      for (int c = 0; c < cols; ++c) {
        int type, wu, wd, wl, wr;
        if (!(ss >> type >> wu >> wd >> wl >> wr)) {
          type = 0;
          wu = wd = wl = wr = 1;
        }
        MazeCell cell;
        cell.type      = type;
        cell.wallUp    = (wu != 0);
        cell.wallDown  = (wd != 0);
        cell.wallLeft  = (wl != 0);
        cell.wallRight = (wr != 0);
        cells[r][c] = cell;
      }
    }

    g_game.setMaze(cells, 5.0f);
    std::cout << "[Client] Maze parsed & applied (" << rows << "x" << cols << ")\n";
    return;
  }

  if (msg.rfind("SNAP", 0) == 0) {
    std::stringstream ss(msg);
    std::string header;
    float myX, myY, myZ, otX, otY, otZ, myVis;
    int activeCount;

    ss >> header >> myX >> myY >> myZ >> otX >> otY >> otZ >> myVis >> activeCount;

    g_game.setMyPosition(myX, myY, myZ);
    g_game.setOtherPosition(otX, otY, otZ);
    g_myVisibility = myVis;

    std::vector<int> activeIds;
    for (int i = 0; i < activeCount; ++i) {
      int id;
      if (ss >> id) {
        activeIds.push_back(id);
      }
    }
	const float CELL_SIZE = 5.0f;
    // ===== 아이템 픽업 감지 =====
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
                float itemWorldX = (item.col + 0.5f) * CELL_SIZE;
                float itemWorldZ = (item.row + 0.5f) * CELL_SIZE;

				float distMe = std::sqrt((myX - itemWorldX) * (myX - itemWorldX) +
                                         (myZ - itemWorldZ) * (myZ - itemWorldZ));
                float distOther = std::sqrt((otX - itemWorldX) * (otX - itemWorldX) +
                                            (otZ - itemWorldZ) * (otZ - itemWorldZ));
                 if (distMe < distOther) {
                    if (item.type == 4) {  // Vision
                        std::cout << "[Client] Vision item " << prevId << " picked by ME\n";
                        onVisionItemPicked();
                    } else if (item.type == 2) {  // Speed
                        std::cout << "[Client] Speed item " << prevId << " picked by ME\n";
                        onSpeedItemPicked();
                    }
                } else {
                    std::cout << "[Client] Item " << prevId << " picked by OTHER (dist: me="
                              << distMe << " other=" << distOther << ")\n";
                }
            }
        }
    }
    g_prevActiveIds = activeIds;

    static int snapCount = 0;
    if (snapCount % 60 == 0) {
      std::cout << "[Client] SNAP: activeCount=" << activeCount
                << " activeIds=[";
      for (int id : activeIds) std::cout << id << " ";
      std::cout << "]\n";
    }
    snapCount++;

    g_game.updateItemStates(activeIds);

    for (auto& kv : g_items) {
      kv.second.active = false;
    }
    for (int id : activeIds) {
      auto it = g_items.find(id);
      if (it != g_items.end()) {
        it->second.active = true;
      }
    }
    return;
  }

  std::cout << "[Client] Unknown packet: " << msg.substr(0, 20) << "\n";
}

// ===== OpenGL 콜백 =====
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
  g_width = width;
  g_height = (height == 0 ? 1 : height);
  glViewport(0, 0, g_width, g_height);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  float aspect = static_cast<float>(g_width) / static_cast<float>(g_height);
  float fovy = 60.0f, zNear = 0.1f, zFar = 500.0f;
  float top = zNear * std::tanf(fovy * 3.1415926535f / 360.0f);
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
  float flen = std::sqrt(fx * fx + fy * fy + fz * fz);
  fx /= flen;
  fy /= flen;
  fz /= flen;

  float ulen = std::sqrt(upX * upX + upY * upY + upZ * upZ);
  upX /= ulen;
  upY /= ulen;
  upZ /= ulen;

  float sx = fy * upZ - fz * upY;
  float sy = fz * upX - fx * upZ;
  float sz = fx * upY - fy * upX;

  float slen = std::sqrt(sx * sx + sy * sy + sz * sz);
  sx /= slen;
  sy /= slen;
  sz /= slen;

  float ux = sy * fz - sz * fy;
  float uy = sz * fx - sx * fz;
  float uz = sx * fy - sy * fx;

  float m[16] = {
    sx, ux, -fx, 0.0f,
    sy, uy, -fy, 0.0f,
    sz, uz, -fz, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
  };

  glMultMatrixf(m);
  glTranslatef(-eyeX, -eyeY, -eyeZ);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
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

  send(g_sock, cmd.c_str(), cmd.size(), 0);
}

void receiveFromServer() {
  char buf[2048];
  ssize_t len = recv(g_sock, buf, sizeof(buf) - 1, 0);

  if (len > 0) {
    buf[len] = 0;
    parseSnapshot(buf);
  } else if (len < 0) {
    if (errno != EAGAIN && errno != EWOULDBLOCK) {
      std::cout << "[Client] recv error: " << errno << "\n";
    }
  } else if (len == 0) {
    std::cout << "[Client] Server closed connection\n";
    g_gameOver = true;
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

// ===== HUD 타이머 바 렌더링 =====
void renderHUD() {
    const float BAR_WIDTH = 200.0f;
    const float BAR_HEIGHT = 20.0f;
    const float PADDING = 10.0f;
    const float ITEM_DURATION = 5.0f;

    // 람다에 상수들을 명시적으로 캡처 (= 로 값 캡처)
    auto drawTimerBar = [=](float x, float y, float ratio, float r, float g, float b) {
        // 배경 (검정)
        glColor3f(0.0f, 0.0f, 0.0f);
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + BAR_WIDTH, y);
        glVertex2f(x + BAR_WIDTH, y + BAR_HEIGHT);
        glVertex2f(x, y + BAR_HEIGHT);
        glEnd();

        // 진행 바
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

    // Speed 타이머 (파란색)
    if (g_speedTimer > 0.0f) {
        float ratio = g_speedTimer / ITEM_DURATION;
        drawTimerBar(PADDING, PADDING, ratio, 0.0f, 0.5f, 1.0f);
    }

    // Vision 타이머 (노란색)
    if (g_visionTimer > 0.0f) {
        float ratio = g_visionTimer / ITEM_DURATION;
        drawTimerBar(PADDING, PADDING + BAR_HEIGHT + PADDING, ratio, 1.0f, 1.0f, 0.0f);
    }

    glEnable(GL_DEPTH_TEST);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
// ===== 렌더링 =====
void render() {
    double now = glfwGetTime();
    float deltaTime = (float)(now - g_lastFrameTime);
    g_lastFrameTime = now;

    // 타이머 감소
    if (g_speedTimer > 0.0f) {
        g_speedTimer -= deltaTime;
        if (g_speedTimer < 0.0f) g_speedTimer = 0.0f;
    }
    if (g_visionTimer > 0.0f) {
        g_visionTimer -= deltaTime;
        if (g_visionTimer < 0.0f) g_visionTimer = 0.0f;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    Vec3 c = g_game.getMyWorldCenter();
    float elapsedTime = (float)(now - g_gameStartTime);

    // 기본 카메라 높이
    float baseHeight = CAMERA_INITIAL_HEIGHT + elapsedTime * CAMERA_ZOOM_OUT_RATE;

    // Vision 효과 종료 체크
    if (g_visionActive && now >= g_visionEndTime) {
        g_visionActive = false;
        g_cameraBonusHeight = 0.0f;
        std::cout << "[Vision] Effect ended\n";
    }

    // 실제 카메라 높이
    float cameraHeight = baseHeight;
    if (g_visionActive) {
        cameraHeight += g_cameraBonusHeight;
    }

    if (cameraHeight > CAMERA_MAX_HEIGHT) {
        cameraHeight = CAMERA_MAX_HEIGHT;
    }

    myLookAt(c.x, cameraHeight, c.z, c.x, 0.0f, c.z, 0.0f, 0.0f, -1.0f);

    g_game.draw();

    // HUD 렌더링
    renderHUD();
}

// =========================
//         MAIN
// =========================
int main() {
  GLFWwindow* window = nullptr;
  if (!initGLFW_GLAD(window)) {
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
    close(g_sock);
    return -1;
  }

  std::cout << "[Client] Connected to server\n";

  std::string initCmd = "INIT";
  send(g_sock, initCmd.c_str(), initCmd.size(), 0);

  {
    char buf[65536];
    ssize_t len = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
      buf[len] = 0;
      parseSnapshot(buf);
    } else {
      std::cout << "[Client] MAZE recv failed\n";
      close(g_sock);
      return -1;
    }
  }

  {
    char buf[65536];
    ssize_t len = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
      buf[len] = 0;
      parseSnapshot(buf);
    } else {
      std::cout << "[Client] ITEMS recv failed\n";
      close(g_sock);
      return -1;
    }
  }

  int flags = fcntl(g_sock, F_GETFL, 0);
  fcntl(g_sock, F_SETFL, flags | O_NONBLOCK);

  g_gameStartTime = glfwGetTime();
  g_lastFrameTime = g_gameStartTime;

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

  close(g_sock);
  glfwTerminate();
  return 0;
}
