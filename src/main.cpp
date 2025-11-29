#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "MazeGame.h"
#include "Server.h"
#include "MazeTypes.h"

#include <iostream>
#include <cmath>

// -------------------- 전역 상태 --------------------
Server   g_server;
int      g_myId = 0;

int   g_width        = 800;
int   g_height       = 600;
float g_cameraHeight = 12.0f;

MazeGame g_game;

// -------------------- OpenGL 콜백 --------------------
void framebuffer_size_callback(GLFWwindow* /*window*/, int width, int height)
{
    g_width  = width;
    g_height = (height == 0 ? 1 : height);

    glViewport(0, 0, g_width, g_height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = static_cast<float>(g_width) / static_cast<float>(g_height);
    float fovy   = 60.0f;
    float zNear  = 0.1f;
    float zFar   = 100.0f;

    float top    = zNear * std::tanf(fovy * 3.1415926535f / 360.0f);
    float bottom = -top;
    float right  = top * aspect;
    float left   = -right;

    glFrustum(left, right, bottom, top, zNear, zFar);

    glMatrixMode(GL_MODELVIEW);
}

// 간단한 lookAt
void myLookAt(float eyeX, float eyeY, float eyeZ,
              float centerX, float centerY, float centerZ,
              float upX, float upY, float upZ)
{
    float fx = centerX - eyeX;
    float fy = centerY - eyeY;
    float fz = centerZ - eyeZ;
    float flen = std::sqrt(fx*fx + fy*fy + fz*fz);
    fx /= flen; fy /= flen; fz /= flen;

    float ulen = std::sqrt(upX*upX + upY*upY + upZ*upZ);
    upX /= ulen; upY /= ulen; upZ /= ulen;

    float sx = fy*upZ - fz*upY;
    float sy = fz*upX - fx*upZ;
    float sz = fx*upY - fy*upX;
    float slen = std::sqrt(sx*sx + sy*sy + sz*sz);
    sx /= slen; sy /= slen; sz /= slen;

    float ux = sy*fz - sz*fy;
    float uy = sz*fx - sx*fz;
    float uz = sx*fy - sy*fx;

    float m[16] = {
        sx,  ux,  -fx, 0.0f,
        sy,  uy,  -fy, 0.0f,
        sz,  uz,  -fz, 0.0f,
        0.f, 0.f,  0.f, 1.0f
    };

    glMultMatrixf(m);
    glTranslatef(-eyeX, -eyeY, -eyeZ);
}

// 키 입력 → 서버에 moveRequest
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS || action == GLFW_REPEAT)
    {
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            return;
        }

        if (g_server.isGameOver())
            return;

        Direction dir;
        bool hasDir = false;

        if (key == GLFW_KEY_W) { dir = Direction::Up;    hasDir = true; }
        else if (key == GLFW_KEY_S) { dir = Direction::Down;  hasDir = true; }
        else if (key == GLFW_KEY_A) { dir = Direction::Left;  hasDir = true; }
        else if (key == GLFW_KEY_D) { dir = Direction::Right; hasDir = true; }

        if (hasDir) {
            g_server.handleMoveRequest(g_myId, dir);

            ServerSnapshot snap = g_server.getSnapshotFor(g_myId);
            g_game.applySnapshot(snap, g_myId);
        }
    }
}

// GLFW + GLAD 초기화
bool initGLFW_GLAD(GLFWwindow*& window)
{
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    window = glfwCreateWindow(g_width, g_height, "Maze Game", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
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

// 렌더링
void render()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    Vec3 center = g_game.getMyWorldCenter();
    float eyeX = center.x;
    float eyeZ = center.z;
    float eyeY = g_cameraHeight;

    myLookAt(eyeX, eyeY, eyeZ,
             center.x, 0.0f, center.z,
             0.0f, 0.0f, -1.0f);

    g_game.draw();
}

// -------------------- main --------------------
int main()
{
    GLFWwindow* window = nullptr;
    if (!initGLFW_GLAD(window))
        return -1;

    // 1) DFS로 30x30 미로 생성
    g_server.generateMaze(30, 30);

    // 2) 플레이어 2명 추가
    g_myId = g_server.addPlayer("Me");
    int otherId = g_server.addPlayer("Other");

    if (g_server.isReady())
        g_server.startGame();

    // 3) 초기 스냅샷 받아서 클라이언트 동기화
    ServerSnapshot snap = g_server.getSnapshotFor(g_myId);
    g_game.applySnapshot(snap, g_myId);

    // 메인 루프
    while (!glfwWindowShouldClose(window) && !g_server.isGameOver())
    {
        render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    if (g_server.isGameOver()) {
        std::cout << "\n===== GAME OVER =====\n";
        std::cout << "Winner: Player " << g_server.winnerId() << "\n";
    }

    glfwTerminate();
    return 0;
}
