// ============================================================
// Sakura Tree (2D dL-System)
// Build (from lab5_plant folder):
//   g++ tree.cpp src/glad.c -Iinclude -Llib-mingw-w64 -lglfw3 -lopengl32 -lgdi32 -o tree.exe
//   .\tree.exe
// ============================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include <iostream>
#include <cstdlib>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ===================== CONFIG =====================
int          WIDTH        = 1920;    // will be set to monitor size
int          HEIGHT        = 1080;
const float  THRESHOLD    = 10.0f;
const float  DT           = 0.12f;
const int    MAX_BRANCHES = 300;
const float  BRANCH_ANGLE = 30.0f;
float        MAX_SEG_LEN  = 95.0f;   // will be scaled to monitor height

// ===================== DATA =====================
struct BranchNode {
    float x, y;
    float angle;
    char  symbol;
    float length;
    float age;
    int   depth;
    std::vector<BranchNode*> children;
};

int branchCount = 1;

// ===================== HELPERS =====================
float randf(float a, float b) {
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

float sigmoid_growth(float age) {
    return 3.0f / (1.0f + std::exp(-0.6f * (age - 10.0f)));
}

void applyRewriteRule(BranchNode* node) {
    node->symbol = 'F';

    // Parent is at (node->x, node->y); children spawn at TIP
    float ex = node->x + node->length * std::cos(node->angle);
    float ey = node->y + node->length * std::sin(node->angle);

    // Randomize angles slightly for natural look
    float rad1 = (BRANCH_ANGLE + randf(-6.f, 6.f)) * (float)M_PI / 180.0f;
    float rad2 = (BRANCH_ANGLE + randf(-6.f, 6.f)) * (float)M_PI / 180.0f;

    BranchNode* L = new BranchNode{ex, ey, node->angle + rad1, 'A', 0.f, 0.f, node->depth+1, {}};
    BranchNode* R = new BranchNode{ex, ey, node->angle - rad2, 'A', 0.f, 0.f, node->depth+1, {}};

    node->children.push_back(L);
    node->children.push_back(R);
}

void updateSimulation(BranchNode* node, float dt) {
    if (branchCount > MAX_BRANCHES) return;
    if (node->depth > 7) return;

    // F segments grow until they reach MAX_SEG_LEN, scaled down for deeper branches
    if (node->symbol == 'F') {
        float cap = MAX_SEG_LEN * std::pow(0.90f, (float)node->depth);  // slower taper
        if (node->length < cap) {
            node->length += sigmoid_growth(node->age) * dt;
            if (node->length > cap) node->length = cap;
        }
        node->age += dt;
    }

    // A buds wait; they only activate if their PARENT segment is long enough
    if (node->symbol == 'A') {
        node->age += dt;
        if (node->age > THRESHOLD) {
            // When bud branches, it becomes an F segment with initial length
            // then spawns two A children. But we need parent F to have grown first.
            // Trick: convert A to F with small starting length, let it grow via sigmoid,
            // children will only branch after their own age > THRESHOLD, by which time
            // this F has had time to grow.
            applyRewriteRule(node);
            branchCount += 2;
        }
    }

    // Update children positions to follow parent's current tip
    for (auto* c : node->children) {
        c->x = node->x + node->length * std::cos(node->angle);
        c->y = node->y + node->length * std::sin(node->angle);
        updateSimulation(c, dt);
    }
}

// ===================== DRAWING =====================
void toNDC(float px, float py, float& nx, float& ny) {
    nx = (px / WIDTH)  * 2.0f - 1.0f;
    ny = 1.0f - (py / HEIGHT) * 2.0f;
}

void addThickLine(std::vector<float>& v,
                  float x1, float y1, float x2, float y2,
                  float thick, float r, float g, float b) {
    float dx = x2 - x1, dy = y2 - y1;
    float len = std::sqrt(dx*dx + dy*dy);
    if (len < 0.001f) return;
    float nx = -dy / len * thick * 0.5f;
    float ny =  dx / len * thick * 0.5f;

    float ax, ay, bx, by, cx, cy, ddx, ddy;
    toNDC(x1 + nx, y1 + ny, ax, ay);
    toNDC(x1 - nx, y1 - ny, bx, by);
    toNDC(x2 + nx, y2 + ny, cx, cy);
    toNDC(x2 - nx, y2 - ny, ddx, ddy);

    float q[] = {
        ax, ay, r,g,b,   bx, by, r,g,b,   cx, cy, r,g,b,
        bx, by, r,g,b,   ddx, ddy, r,g,b, cx, cy, r,g,b
    };
    for (float f : q) v.push_back(f);
}

// Draw a filled circle (triangle fan as triangles)
void addCircle(std::vector<float>& v, float cx, float cy, float radius,
               float r, float g, float b) {
    const int SEG = 8;
    float ncx, ncy;
    toNDC(cx, cy, ncx, ncy);

    for (int i = 0; i < SEG; i++) {
        float a1 = (i     / (float)SEG) * 2.0f * (float)M_PI;
        float a2 = ((i+1) / (float)SEG) * 2.0f * (float)M_PI;
        float x1 = cx + radius * std::cos(a1);
        float y1 = cy + radius * std::sin(a1);
        float x2 = cx + radius * std::cos(a2);
        float y2 = cy + radius * std::sin(a2);

        float n1x, n1y, n2x, n2y;
        toNDC(x1, y1, n1x, n1y);
        toNDC(x2, y2, n2x, n2y);

        float q[] = {
            ncx, ncy, r,g,b,
            n1x, n1y, r,g,b,
            n2x, n2y, r,g,b
        };
        for (float f : q) v.push_back(f);
    }
}

// Draw sakura blossom: 5 pink petals around a center
void addBlossom(std::vector<float>& v, float cx, float cy, float size) {
    // Petals - light pink
    float petalR = 1.0f, petalG = 0.72f, petalB = 0.85f;
    for (int i = 0; i < 5; i++) {
        float ang = i * (2.0f * (float)M_PI / 5.0f);
        float px = cx + std::cos(ang) * size * 0.6f;
        float py = cy + std::sin(ang) * size * 0.6f;
        addCircle(v, px, py, size * 0.55f, petalR, petalG, petalB);
    }
    // Darker pink center
    addCircle(v, cx, cy, size * 0.35f, 1.0f, 0.5f, 0.65f);
}

void drawBranch(BranchNode* node, std::vector<float>& v) {
    // Scale factor so thickness/blossoms grow with resolution
    float scale = HEIGHT / 600.0f;

    if (node->symbol == 'F' || node->length > 0) {
        float ex = node->x + node->length * std::cos(node->angle);
        float ey = node->y + node->length * std::sin(node->angle);

        // Thickness scaled
        float thickness = std::max(2.0f, (12.0f - node->depth * 1.5f) * scale);

        // Color
        float r, g, b;
        if (node->depth <= 2) { r = 0.25f; g = 0.15f; b = 0.08f; }
        else                  { r = 0.42f; g = 0.27f; b = 0.18f; }

        addThickLine(v, node->x, node->y, ex, ey, thickness, r, g, b);

        // Blossoms along branch
        if (node->depth >= 4 && node->length > 5.0f * scale) {
            int numBlossoms = 1 + (node->depth - 3);
            for (int i = 0; i < numBlossoms; i++) {
                float t = (i + 1) / (float)(numBlossoms + 1);
                float bx = node->x + (ex - node->x) * t;
                float by = node->y + (ey - node->y) * t;
                float perpX = -std::sin(node->angle);
                float perpY =  std::cos(node->angle);
                float offset = (i % 2 == 0 ? 1.f : -1.f) * 4.0f * scale;
                bx += perpX * offset;
                by += perpY * offset;
                addBlossom(v, bx, by, 5.0f * scale);
            }
        }

        // Big cluster at tip
        if (node->children.empty() && node->age > 8.0f) {
            addBlossom(v, ex, ey, 7.0f * scale);
            addBlossom(v, ex + 4*scale, ey - 2*scale, 6.0f * scale);
            addBlossom(v, ex - 4*scale, ey - 2*scale, 6.0f * scale);
            addBlossom(v, ex, ey + 4*scale, 6.0f * scale);
        }
    }
    for (auto* c : node->children) drawBranch(c, v);
}

// ===================== SHADERS =====================
const char* VS = R"(
#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec3 aCol;
out vec3 vCol;
void main() { gl_Position = vec4(aPos, 0.0, 1.0); vCol = aCol; }
)";

const char* FS = R"(
#version 330 core
in vec3 vCol;
out vec4 FragColor;
void main() { FragColor = vec4(vCol, 1.0); }
)";

unsigned int compile(unsigned int type, const char* src) {
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    int ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, NULL, log); std::cerr << log; }
    return s;
}

// ===================== MAIN =====================
int main() {
    srand(7);

    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Fullscreen on primary monitor
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    WIDTH = mode->width;
    HEIGHT = mode->height;

    // Scale segment length so total tree height is ~80% of window height.
    // Geometric sum with ratio 0.9 over 8 levels ≈ 5.69 × base.
    // So base = (0.8 * HEIGHT) / 5.69
    MAX_SEG_LEN = (0.80f * HEIGHT) / 5.7f;

    GLFWwindow* win = glfwCreateWindow(WIDTH, HEIGHT, "Sakura Tree", monitor, NULL);
    if (!win) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(win);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glViewport(0, 0, WIDTH, HEIGHT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Root at bottom-center. Initial trunk = 30% of max segment length.
    float rootX = WIDTH / 2.0f;
    float rootY = HEIGHT - 40.0f;  // slight margin from bottom
    BranchNode* root = new BranchNode{
        rootX, rootY, -(float)M_PI/2.f, 'F',
        MAX_SEG_LEN * 1.3f, 8.f, 0, {}
    };
    BranchNode* bud = new BranchNode{
        root->x + root->length * std::cos(root->angle),
        root->y + root->length * std::sin(root->angle),
        -(float)M_PI/2.f, 'A', 0.f, 0.f, 1, {}
    };
    root->children.push_back(bud);

    unsigned int vs = compile(GL_VERTEX_SHADER, VS);
    unsigned int fs = compile(GL_FRAGMENT_SHADER, FS);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glLinkProgram(prog);

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);

    while (!glfwWindowShouldClose(win)) {
        if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(win, true);

        updateSimulation(root, DT);

        std::vector<float> v;
        drawBranch(root, v);

        // Soft cream/pink background
        glClearColor(255.f/255.f, 248.f/255.f, 240.f/255.f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(prog);
        if (!v.empty()) {
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, v.size()*sizeof(float), v.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_TRIANGLES, 0, v.size() / 5);
        }

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}