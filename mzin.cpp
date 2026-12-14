#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <cmath>
#include <iostream>
#include <vector>

GLuint ProgramConst;
GLuint ProgramUniform;
GLuint ProgramGrad;

GLuint VBOQuad;
GLuint VBOFan;
GLuint VBOPentagon;

int mode = 1;

struct Vertex {
    GLfloat x, y;
    GLfloat r, g, b;
};

const char* VertexShaderPos = R"(
#version 330 core
in vec2 coord;
void main() {
    gl_Position = vec4(coord, 0.0, 1.0);
}
)";

const char* VertexShaderColor = R"(
#version 330 core
in vec2 coord;
in vec3 vColor;
out vec3 fragColor;
void main() {
    fragColor = vColor;
    gl_Position = vec4(coord, 0.0, 1.0);
}
)";

const char* FragShaderConst = R"(
#version 330 core
out vec4 color;
void main() {
    const vec4 c = vec4(0.0, 0.7, 0.3, 1.0);
    color = c;
}
)";

const char* FragShaderUniform = R"(
#version 330 core
uniform vec4 uColor;
out vec4 color;
void main() {
    color = uColor;
}
)";

const char* FragShaderGrad = R"(
#version 330 core
in vec3 fragColor;
out vec4 color;
void main() {
    color = vec4(fragColor, 1.0);
}
)";

void ShaderLog(GLuint shader) {
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, nullptr, infoLog.data());
        std::cout << infoLog.data() << std::endl;
    }
}

void ProgramLog(GLuint program) {
    int infologLen = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        glGetProgramInfoLog(program, infologLen, nullptr, infoLog.data());
        std::cout << infoLog.data() << std::endl;
    }
}

GLuint MakeProgram(const char* vsSrc, const char* fsSrc) {
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vsSrc, nullptr);
    glCompileShader(vShader);
    ShaderLog(vShader);

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fsSrc, nullptr);
    glCompileShader(fShader);
    ShaderLog(fShader);

    GLuint program = glCreateProgram();
    glAttachShader(program, vShader);
    glAttachShader(program, fShader);
    glLinkProgram(program);

    int link_ok;
    glGetProgramiv(program, GL_LINK_STATUS, &link_ok);
    if (!link_ok) {
        ProgramLog(program);
    }

    glDeleteShader(vShader);
    glDeleteShader(fShader);
    return program;
}

void InitShader() {
    ProgramConst = MakeProgram(VertexShaderPos, FragShaderConst);
    ProgramUniform = MakeProgram(VertexShaderPos, FragShaderUniform);
    ProgramGrad = MakeProgram(VertexShaderColor, FragShaderGrad);
}

void InitVBO() {
    const float pi = 3.14159265f;

    // 1. Четырёхугольник (2 треугольника = 6 вершин)
    Vertex bl = { -0.90f, -0.35f,  1.0f, 0.0f, 0.0f };
    Vertex br = { -0.45f, -0.35f,  0.0f, 1.0f, 0.0f };
    Vertex tr = { -0.45f,  0.35f,  0.0f, 0.0f, 1.0f };
    Vertex tl = { -0.90f,  0.35f,  1.0f, 1.0f, 0.0f };

    Vertex quad[6] = {
        bl, br, tr,
        bl, tr, tl
    };

    glGenBuffers(1, &VBOQuad);
    glBindBuffer(GL_ARRAY_BUFFER, VBOQuad);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

    // 2. Веер (6 треугольников от общей вершины = 18 вершин для GL_TRIANGLES)
    float fx = -0.22f, fy = -0.25f, fr = 0.52f;
    float aStart = 0.0f;
    float aEnd = pi / 2.0f;

    Vertex fanBase = { fx, fy, 1.0f, 1.0f, 0.0f };
    Vertex fanRay[7];
    GLfloat fanColors[7][3] = {
        { 1.0f, 0.0f, 0.0f },
        { 1.0f, 0.4f, 0.0f },
        { 0.8f, 0.8f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 1.0f, 1.0f },
        { 0.0f, 0.4f, 1.0f },
        { 0.6f, 0.0f, 1.0f }
    };

    for (int i = 0; i < 7; ++i) {
        float ang = aStart + (aEnd - aStart) * i / 6.0f;
        fanRay[i] = {
            fx + fr * std::cos(ang),
            fy + fr * std::sin(ang),
            fanColors[i][0], fanColors[i][1], fanColors[i][2]
        };
    }

    Vertex fan[18];
    for (int i = 0; i < 6; ++i) {
        fan[i * 3 + 0] = fanBase;
        fan[i * 3 + 1] = fanRay[i];
        fan[i * 3 + 2] = fanRay[i + 1];
    }

    glGenBuffers(1, &VBOFan);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFan);
    glBufferData(GL_ARRAY_BUFFER, sizeof(fan), fan, GL_STATIC_DRAW);

    // 3. Правильный пятиугольник (5 треугольников = 15 вершин для GL_TRIANGLES)
    float px = 0.65f, py = 0.0f, pr = 0.32f;
    Vertex pentCenter = { px, py, 1.0f, 1.0f, 1.0f };
    Vertex pentVerts[5];
    GLfloat pentColors[5][3] = {
        { 1.0f, 0.0f, 0.0f },
        { 1.0f, 1.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 1.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f }
    };

    for (int i = 0; i < 5; ++i) {
        float ang = pi / 2.0f + 2.0f * pi * i / 5.0f;
        pentVerts[i] = {
            px + pr * std::cos(ang),
            py + pr * std::sin(ang),
            pentColors[i][0], pentColors[i][1], pentColors[i][2]
        };
    }

    Vertex pent[15];
    for (int i = 0; i < 5; ++i) {
        int next = (i + 1) % 5;
        pent[i * 3 + 0] = pentCenter;
        pent[i * 3 + 1] = pentVerts[i];
        pent[i * 3 + 2] = pentVerts[next];
    }

    glGenBuffers(1, &VBOPentagon);
    glBindBuffer(GL_ARRAY_BUFFER, VBOPentagon);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pent), pent, GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Init() {
    InitShader();
    InitVBO();
}

void DrawOne(GLuint vbo, GLsizei count, GLint coordAttrib, GLint colorAttrib) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(coordAttrib);
    glVertexAttribPointer(coordAttrib, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    if (colorAttrib != -1) {
        glEnableVertexAttribArray(colorAttrib);
        glVertexAttribPointer(colorAttrib, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(GLfloat)));
    }

    glDrawArrays(GL_TRIANGLES, 0, count);

    if (colorAttrib != -1) {
        glDisableVertexAttribArray(colorAttrib);
    }
    glDisableVertexAttribArray(coordAttrib);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Draw() {
    if (mode == 1) {
        glUseProgram(ProgramConst);
        GLint coordAttrib = glGetAttribLocation(ProgramConst, "coord");
        DrawOne(VBOQuad, 6, coordAttrib, -1);
        DrawOne(VBOFan, 18, coordAttrib, -1);
        DrawOne(VBOPentagon, 15, coordAttrib, -1);
        glUseProgram(0);
    }
    else if (mode == 2) {
        glUseProgram(ProgramUniform);
        GLint coordAttrib = glGetAttribLocation(ProgramUniform, "coord");
        GLint uColor = glGetUniformLocation(ProgramUniform, "uColor");

        glUniform4f(uColor, 0.8f, 0.2f, 0.2f, 1.0f);
        DrawOne(VBOQuad, 6, coordAttrib, -1);

        glUniform4f(uColor, 0.2f, 0.5f, 0.9f, 1.0f);
        DrawOne(VBOFan, 18, coordAttrib, -1);

        glUniform4f(uColor, 0.7f, 0.3f, 0.8f, 1.0f);
        DrawOne(VBOPentagon, 15, coordAttrib, -1);
        glUseProgram(0);
    }
    else if (mode == 3) {
        glUseProgram(ProgramGrad);
        GLint coordAttrib = glGetAttribLocation(ProgramGrad, "coord");
        GLint colorAttrib = glGetAttribLocation(ProgramGrad, "vColor");

        DrawOne(VBOQuad, 6, coordAttrib, colorAttrib);
        DrawOne(VBOFan, 18, coordAttrib, colorAttrib);
        DrawOne(VBOPentagon, 15, coordAttrib, colorAttrib);
        glUseProgram(0);
    }
}

void Release() {
    glUseProgram(0);
    glDeleteProgram(ProgramConst);
    glDeleteProgram(ProgramUniform);
    glDeleteProgram(ProgramGrad);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteBuffers(1, &VBOQuad);
    glDeleteBuffers(1, &VBOFan);
    glDeleteBuffers(1, &VBOPentagon);
}

int main() {
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({ 800, 600 }),
        "My OpenGL window",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );
    window.setVerticalSyncEnabled(true);
    window.setActive(true);

    glewInit();
    Init();

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                glViewport(0, 0, resized->size.x, resized->size.y);
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Num1) mode = 1;
                if (key->code == sf::Keyboard::Key::Num2) mode = 2;
                if (key->code == sf::Keyboard::Key::Num3) mode = 3;
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        Draw();
        window.display();
    }

    Release();
    return 0;
}