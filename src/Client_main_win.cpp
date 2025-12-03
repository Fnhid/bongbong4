// ========================
//   Windows 전용 소켓 헤더
// ========================
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

// ========================
//   OpenGL & Project Files
// ========================
#define GL_SILENCE_DEPRECATION
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <math.h>

#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "MazeGame.h"
#include "MazeTypes.h"

// ===== 전역 상태 =====
SOCKET g_sock = INVALID_SOCKET;
int g_myId = 0;
int g_width = 800;
int g_height = 600;
float g_cameraHeight = 12.0f;
MazeGame g_game;
bool g_gameOver = false;

// ====== 서버 스냅샷/MAZE 파싱 ======
void parseSnapshot(const char* buf) {
  std::string msg(buf);

  // --- MAZE 패킷 처리 ---
   if (msg.rfind("MAZE", 0) == 0) {   // rfind(...,0) == 0 → "MAZE"로 시작
        std::stringstream ss(msg);

        std::string header;
        ss >> header; // "MAZE"
        
        int rows, cols;
        if(!(ss >> rows >> cols)){
          std::cout << "[Client] MAZE header parse failed\n";
          return;
        }
  
        if (rows <= 0 || cols <= 0) {
          std::cout << "[Client] MAZE invalid size: "
                    << rows << "x" << cols << "\n";
          return;
        }
    
        std::vector<std::vector<MazeCell>> cells(
            rows, std::vector<MazeCell>(cols));

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                int wu, wd, wl, wr, type;
                if (!(ss >> type >> wu >> wd >> wl >> wr)) {
                    // 파싱 실패 시 기본값으로 채움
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

        g_game.setMaze(cells, 1.0f);
        std::cout << "[Client] Maze parsed & applied ("
                  << rows << "x" << cols << ")\n";
        return;
    }

  // --- SNAP 패킷 처리 ---
  int myR, myC, otR, otC;
  #ifdef _MSC_VER
    if (sscanf_s(buf, "SNAP %d %d %d %d", &myR, &myC, &otR, &otC) == 4)
#else
    if (sscanf(buf, "SNAP %d %d %d %d", &myR, &myC, &otR, &otC) == 4)
#endif
    {
        ServerSnapshot snap;
        snap.myRow    = myR;
        snap.myCol    = myC;
        snap.otherRow = otR;
        snap.otherCol = otC;

        g_game.applySnapshot(snap, g_myId);
    }
}
/*
// ===== 서버로부터 지속적으로 수신하는 네트워크 루프 =====
void networkLoop() {
  char buf[2048];

  while (!g_gameOver) {
    int n = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (n <= 0) {
      std::cout << "[Client] recv() returned " << n
                << ", exiting networkLoop\n";
      break;
    }

    buf[n] = 0;
    parseSnapshot(buf);
  }
}*/

// ===== OpenGL 콜백 =====
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
  g_width = width;
  g_height = (height == 0 ? 1 : height);
  glViewport(0, 0, g_width, g_height);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  float aspect = (float)g_width / (float)g_height;
  float fovy = 60.0f, zNear = 0.1f, zFar = 100.0f;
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

// ===== 키 입력 처리 (소켓 통신) =====
void key_callback(GLFWwindow* window, int key, int scancode, int action,
                  int mods) {
  if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

  if (key == GLFW_KEY_ESCAPE) {
    glfwSetWindowShouldClose(window, GLFW_TRUE);
    return;
  }
  if (g_gameOver) return;

  std::string cmd;

  if (key == GLFW_KEY_W) {
    cmd = "MOVE UP";
  } else if (key == GLFW_KEY_S) {
    cmd = "MOVE DOWN";
  } else if (key == GLFW_KEY_A) {
    cmd = "MOVE LEFT";
  } else if (key == GLFW_KEY_D) {
    cmd = "MOVE RIGHT";
  }

  //send(g_sock, cmd.c_str(), (int)cmd.size(), 0);
  if (cmd.empty()) {
    return; // WASD 아니면 아무것도 안 보냄
  }

  int sent = send(g_sock, cmd.c_str(), (int)cmd.size(), 0);
  if (sent <= 0) {
      std::cout << "[Client] send() error, sent=" << sent << "\n";
      glfwSetWindowShouldClose(window, GLFW_TRUE);
      return;
  }
  // 그에 대한 SNAP 응답 1개 받기
  char buf[2048];
  int len = recv(g_sock, buf, sizeof(buf) - 1, 0);
  if (len > 0) {
    buf[len] = 0;
    parseSnapshot(buf);
  } else {
    // 서버 끊김 등
    std::cout << "[Client] recv() error / disconnect, len=" << len << "\n";
    glfwSetWindowShouldClose(window, GLFW_TRUE);
  }
}

// ===== GLFW + GLAD 초기화 =====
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

void setupCameraTopDown(){
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  // 플레이어의 월드 중심좌표
    Vec3 c = g_game.getMyWorldCenter();

    float eyeX = c.x;
    float eyeZ = c.z;
    float eyeY = 15.0f;   // 카메라 높이 (미로 크기에 맞게 조절해봐)

    // 위에서 아래(y-) 방향으로 내려다봄
    // up 벡터는 z-축으로 잡음 → 화면 기준 회전 덜 꼬이게
    myLookAt(
        eyeX, eyeY, eyeZ,    // eye
        c.x,  0.0f,  c.z,    // center (바닥에 있는 지점)
        0.0f, 0.0f, -1.0f    // up
    );
}


// ===== 렌더링 =====
void render() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  Vec3 c = g_game.getMyWorldCenter();
  myLookAt(
    c.x,                //eyex
    g_cameraHeight,     //eyey
    c.z,                //eyez
    c.x, 0.0f, c.z,     //center : topdown
    0.0f, 0.0f, -1.0f   //up vector
  );

  g_game.draw();
}




// =========================
//         MAIN
// =========================
int main() {
  // ===== Winsock 초기화 =====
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

  // ===== 서버 IP/포트 입력 =====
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

  // ===== TCP 소켓 생성 =====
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
    std::cerr << "[Client] Connection failed. Run server first!\n";
    closesocket(g_sock);
    WSACleanup();
    return -1;
  }

  std::cout << "[Client] Connected to server\n";

  // ===== INIT 전송 =====
  std::string initCmd = "INIT";
  send(g_sock, initCmd.c_str(), (int)initCmd.size(), 0);

  // 초기 응답 한 번 받아서 바로 반영 (MAZE or SNAP)
  {
    char buf[2048];
    int len = recv(g_sock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
      buf[len] = 0;
      parseSnapshot(buf);
    }else{
      std::cout << "[Client] INIT recv failed, len=" << len << "\n";
      closesocket(g_sock);
      WSACleanup();
      return -1;
    }
  }

  // ===== 메인 루프 =====
  while (!glfwWindowShouldClose(window) && !g_gameOver) {
    render();
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // ===== 종료 =====
  g_gameOver = true;
  closesocket(g_sock);
  WSACleanup();
  glfwTerminate();

  return 0;
}
