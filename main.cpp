#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>

// --- Shader 类 ---
class Shader {
public:
    unsigned int ID;
    Shader(const char* vertexPath, const char* fragmentPath) {
        std::string vsrc = readFile(vertexPath);
        std::string fsrc = readFile(fragmentPath);
        const char* v = vsrc.c_str();
        const char* f = fsrc.c_str();
        unsigned int vs = compile(GL_VERTEX_SHADER, v);
        unsigned int fs = compile(GL_FRAGMENT_SHADER, f);
        ID = glCreateProgram();
        glAttachShader(ID, vs); glAttachShader(ID, fs); glLinkProgram(ID);
        glDeleteShader(vs); glDeleteShader(fs);
    }
    void use() const { glUseProgram(ID); }
private:
    static std::string readFile(const char* path) {
        std::ifstream f(path);
        std::stringstream ss; ss << f.rdbuf(); return ss.str();
    }
    static unsigned int compile(GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
        return s;
    }
};

// --- 相机控制 ---
glm::vec3 cameraPos = glm::vec3(1.5f, 1.7f, 1.5f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float yaw = -90.0f, pitch = 0.0f;
float lastX = 640, lastY = 360;
bool firstMouse = true;

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos; lastY = ypos;
    float sensitivity = 0.1f;
    xoffset *= sensitivity; yoffset *= sensitivity;
    yaw += xoffset; pitch += yoffset;
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

// --- 几何体生成 ---
struct Mesh { unsigned int VAO, VBO, EBO; int indexCount; };
Mesh makeBox(float sx, float sy, float sz) {
    float hx = sx / 2, hy = sy / 2, hz = sz / 2;
    float v[] = {
        -hx,-hy,-hz, 0,0,-1, 0,0,  hx,-hy,-hz, 0,0,-1, 1,0,  hx,hy,-hz, 0,0,-1, 1,1,  -hx,hy,-hz, 0,0,-1, 0,1,
        -hx,-hy, hz, 0,0, 1, 0,0,  hx,-hy, hz, 0,0, 1, 1,0,  hx,hy, hz, 0,0, 1, 1,1,  -hx,hy, hz, 0,0, 1, 0,1,
        -hx,-hy,-hz,-1,0,0, 0,0,  -hx,-hy, hz,-1,0,0, 1,0,  -hx,hy, hz,-1,0,0, 1,1,  -hx,hy,-hz,-1,0,0, 0,1,
         hx,-hy,-hz, 1,0,0, 0,0,  hx,-hy, hz, 1,0,0, 1,0,  hx,hy, hz, 1,0,0, 1,1,  hx,hy,-hz, 1,0,0, 0,1,
        -hx,-hy,-hz, 0,-1,0, 0,0,  hx,-hy,-hz, 0,-1,0, 1,0,  hx,-hy, hz, 0,-1,0, 1,1,  -hx,-hy, hz, 0,-1,0, 0,1,
        -hx, hy,-hz, 0, 1,0, 0,0,  hx, hy,-hz, 0, 1,0, 1,0,  hx, hy, hz, 0, 1,0, 1,1,  -hx, hy, hz, 0, 1,0, 0,1,
    };
    unsigned int idx[] = { 0,1,2, 0,2,3, 4,5,6, 4,6,7, 8,9,10, 8,10,11, 12,13,14, 12,14,15, 16,17,18, 16,18,19, 20,21,22, 20,22,23 };
    Mesh m; m.indexCount = 36;
    glGenVertexArrays(1, &m.VAO); glGenBuffers(1, &m.VBO); glGenBuffers(1, &m.EBO);
    glBindVertexArray(m.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m.VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.EBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    return m;
}

// --- 地图和光源 ---
const int MAP_SIZE = 15;
int map[MAP_SIZE][MAP_SIZE];
glm::vec3 lightPos0, lightPos1;

void carveMaze(int x, int y) {
    int dirs[4][2] = { { 0,2 },{ 0,-2 },{ 2,0 },{ -2,0 } };
    for (int i = 0; i < 4; i++) {
        int r = rand() % 4;
        int tempX = dirs[i][0], tempY = dirs[i][1];
        dirs[i][0] = dirs[r][0]; dirs[i][1] = dirs[r][1];
        dirs[r][0] = tempX; dirs[r][1] = tempY;
    }
    for (int i = 0; i < 4; i++) {
        int nx = x + dirs[i][0];
        int ny = y + dirs[i][1];
        if (nx > 0 && nx < MAP_SIZE - 1 && ny > 0 && ny < MAP_SIZE - 1 && map[nx][ny] == 1) {
            map[x + dirs[i][0] / 2][y + dirs[i][1] / 2] = 0;
            map[nx][ny] = 0;
            carveMaze(nx, ny);
        }
    }
}

void generateMap() {
    for (int i = 0; i < MAP_SIZE; i++)
        for (int j = 0; j < MAP_SIZE; j++)
            map[i][j] = 1;
    map[1][1] = 0;
    carveMaze(1, 1);
    for (int i = 0; i < 25; i++) {
        int rx = rand() % (MAP_SIZE - 2) + 1;
        int ry = rand() % (MAP_SIZE - 2) + 1;
        map[rx][ry] = 0;
    }
    lightPos0 = glm::vec3(3.0f, 2.9f, 3.0f);
    lightPos1 = glm::vec3(10.0f, 2.9f, 10.0f);
}

// --- 终极碰撞检测 ---
bool collides(float x, float z, float radius = 0.3f) {
    int minX = (int)floor(x - radius);
    int maxX = (int)floor(x + radius);
    int minZ = (int)floor(z - radius);
    int maxZ = (int)floor(z + radius);

    for (int gx = minX; gx <= maxX; gx++) {
        for (int gz = minZ; gz <= maxZ; gz++) {
            if (gx < 0 || gx >= MAP_SIZE || gz < 0 || gz >= MAP_SIZE) return true;
            if (map[gx][gz] == 1) return true;
        }
    }
    return false;
}

int main() {
    srand(time(0));
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 初始标题就有提示
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Backrooms | FPS: -- | Pos: (0, 0, 0)", nullptr, nullptr);

    glfwMakeContextCurrent(window);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    glEnable(GL_DEPTH_TEST);

    Shader shader("shaders/scene.vert", "shaders/scene.frag");

    Mesh floor = makeBox(1.0f, 0.2f, 1.0f);
    Mesh ceiling = makeBox(1.0f, 0.2f, 1.0f);
    Mesh wall = makeBox(1.0f, 3.0f, 1.0f);

    glm::mat4 proj = glm::perspective(glm::radians(60.0f), 1280.0f / 720.0f, 0.1f, 100.0f);

    generateMap();

    double lastTime = glfwGetTime();
    float flickerTimer = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = float(now - lastTime); lastTime = now;

        // 实时刷新窗口标题栏：FPS 和 相机坐标
        std::ostringstream title;
        title << "Backrooms | FPS: " << (int)(1.0f / dt) << " | Pos: ("
            << std::fixed << std::setprecision(1)
            << cameraPos.x << ", " << cameraPos.y << ", " << cameraPos.z << ")";
        glfwSetWindowTitle(window, title.str().c_str());

        // 动态移动与丝滑过弯
        float speed = 3.5f * dt;
        glm::vec3 right = glm::normalize(glm::cross(cameraFront, cameraUp));
        glm::vec3 moveDir(0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveDir += cameraFront;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveDir -= cameraFront;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveDir -= right;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveDir += right;

        if (glm::length(moveDir) > 0.0f) {
            moveDir = glm::normalize(moveDir);
            int steps = 10;
            float stepX = (moveDir.x * speed) / steps;
            float stepZ = (moveDir.z * speed) / steps;

            for (int i = 0; i < steps; i++) {
                bool hitX = collides(cameraPos.x + stepX, cameraPos.z);
                bool hitZ = collides(cameraPos.x, cameraPos.z + stepZ);

                if (!hitX) cameraPos.x += stepX;
                if (!hitZ) cameraPos.z += stepZ;

                if (hitX && hitZ) {
                    if (!collides(cameraPos.x + stepX * 0.5f, cameraPos.z + stepZ * 0.5f)) {
                        cameraPos.x += stepX * 0.5f;
                        cameraPos.z += stepZ * 0.5f;
                    }
                }
            }
        }

        // 低恐氛围：随时间随机的闪烁
        flickerTimer += dt;
        float flicker = 1.0f;
        if (flickerTimer > 0.1f) {
            if (rand() % 100 < 15) {
                flicker = 0.3f + (rand() % 70) / 100.0f;
            }
            else {
                flicker = 1.0f;
            }
            flickerTimer = 0.0f;
        }

        glClearColor(0.02f, 0.02f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glUniformMatrix4fv(glGetUniformLocation(shader.ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shader.ID, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(shader.ID, "cameraPos"), 1, glm::value_ptr(cameraPos));

        glUniform3fv(glGetUniformLocation(shader.ID, "lightPos0"), 1, glm::value_ptr(lightPos0));
        glUniform3fv(glGetUniformLocation(shader.ID, "lightPos1"), 1, glm::value_ptr(lightPos1));
        glUniform3f(glGetUniformLocation(shader.ID, "lightColor0"), 1.0f * flicker, 0.95f * flicker, 0.8f * flicker);
        glUniform3f(glGetUniformLocation(shader.ID, "lightColor1"), 0.9f * flicker, 0.95f * flicker, 1.0f * flicker);

        glUniform1f(glGetUniformLocation(shader.ID, "fogDensity"), 0.08f);
        glUniform3f(glGetUniformLocation(shader.ID, "fogColor"), 0.02f, 0.02f, 0.02f);
        glUniform1f(glGetUniformLocation(shader.ID, "time"), (float)now);

        auto draw = [&](Mesh& m, glm::mat4 model) {
            glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glBindVertexArray(m.VAO);
            glDrawElements(GL_TRIANGLES, m.indexCount, GL_UNSIGNED_INT, 0);
            };

        for (int x = 0; x < MAP_SIZE; x++) {
            for (int z = 0; z < MAP_SIZE; z++) {
                if (map[x][z] == 0) {
                    draw(floor, glm::translate(glm::mat4(1.0f), glm::vec3(x, -0.1f, z)));
                    draw(ceiling, glm::translate(glm::mat4(1.0f), glm::vec3(x, 3.1f, z)));
                }
                else {
                    draw(wall, glm::translate(glm::mat4(1.0f), glm::vec3(x, 1.5f, z)));
                }
            }
        }

        // 绘制小地图
        glDisable(GL_DEPTH_TEST);
        glViewport(1280 - 200, 720 - 200, 180, 180);
        glClear(GL_DEPTH_BUFFER_BIT);

        for (int x = 0; x < MAP_SIZE; x++) {
            for (int z = 0; z < MAP_SIZE; z++) {
                float mapSizeScale = 10.0f;
                float offsetX = -MAP_SIZE * mapSizeScale / 2.0f;
                float offsetZ = -MAP_SIZE * mapSizeScale / 2.0f;
                glm::vec3 pos(x * mapSizeScale + offsetX, -1.0f, z * mapSizeScale + offsetZ);
                glm::mat4 model = glm::translate(glm::mat4(1.0f), pos) * glm::scale(glm::mat4(1.0f), glm::vec3(mapSizeScale, 1.0f, mapSizeScale));

                glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
                if (map[x][z] == 0) {
                    glBindVertexArray(floor.VAO);
                    glDrawElements(GL_TRIANGLES, floor.indexCount, GL_UNSIGNED_INT, 0);
                }
                else {
                    glBindVertexArray(wall.VAO);
                    glDrawElements(GL_TRIANGLES, wall.indexCount, GL_UNSIGNED_INT, 0);
                }
            }
        }

        glViewport(0, 0, 1280, 720);
        glEnable(GL_DEPTH_TEST);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}