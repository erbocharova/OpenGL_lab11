#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <iostream>
#include <vector>
#include <cstddef>

// Идентификаторы
GLuint ProgramConst, ProgramFlat, ProgramGrad;
GLint  Attrib_coord, Attrib_vcolor, UniColor;

GLuint VBO_quad, VBO_fan, VBO_pent;

enum Mode { MODE_CONST = 0, MODE_FLAT = 1, MODE_GRAD = 2 };
Mode g_mode = MODE_CONST;

// Вершина: позиция + цвет
struct Vertex {
    GLfloat x, y;
    GLfloat r, g, b;
};

// Шейдеры
const char* VS_NoColor = R"(
#version 330
in vec2 coord;
void main() { 
    gl_Position = vec4(coord, 0.0, 1.0); 
}
)";

const char* VS_Color = R"(
#version 330
in vec2 coord;
in vec3 vcolor;
out vec3 fragColor;
void main() {
    fragColor = vcolor;
    gl_Position = vec4(coord, 0.0, 1.0);
}
)";

const char* FS_Const = R"(
#version 330
out vec4 color;
void main() { 
    color = vec4(0.0, 1.0, 0.0, 1.0); 
}
)";

const char* FS_Uniform = R"(
#version 330
uniform vec4 uColor;
out vec4 color;
void main() { 
    color = uColor; 
}
)";

const char* FS_Grad = R"(
#version 330
in vec3 fragColor;
out vec4 color;
void main() { 
    color = vec4(fragColor, 1.0); 
}
)";

void checkOpenGLerror() {
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR)
        std::cout << "OpenGL error: 0x" << std::hex << err << std::endl;
}

void ShaderLog(GLuint s) {
    GLint len = 0;
    glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> log(len);
        glGetShaderInfoLog(s, len, nullptr, log.data());
        std::cout << "InfoLog: " << log.data() << std::endl;
    }
}

GLuint MakeProgram(const char* vsSrc, const char* fsSrc) {
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vsSrc, nullptr);
    glCompileShader(vs);
    ShaderLog(vs);

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fsSrc, nullptr);
    glCompileShader(fs);
    ShaderLog(fs);

    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);

    int link_ok;
    glGetProgramiv(p, GL_LINK_STATUS, &link_ok);
    if (!link_ok) std::cout << "link error\n";

    glDeleteShader(vs);
    glDeleteShader(fs);
    return p;
}

void InitShaders() {
    ProgramConst = MakeProgram(VS_NoColor, FS_Const);
    ProgramFlat = MakeProgram(VS_NoColor, FS_Uniform);
    ProgramGrad = MakeProgram(VS_Color, FS_Grad);

    Attrib_coord = glGetAttribLocation(ProgramFlat, "coord");
    Attrib_vcolor = glGetAttribLocation(ProgramGrad, "vcolor");
    UniColor = glGetUniformLocation(ProgramFlat, "uColor");

    checkOpenGLerror();
}

void InitVBO() {
    // Четырехугольник
    glGenBuffers(1, &VBO_quad);
    Vertex quad[4] = {
        { -0.9f, -0.4f, 1,0,0 },
        { -0.4f, -0.4f, 0,1,0 },
        { -0.4f,  0.4f, 0,0,1 },
        { -0.9f,  0.4f, 1,1,0 }
    };
    glBindBuffer(GL_ARRAY_BUFFER, VBO_quad);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

    // Веер
    glGenBuffers(1, &VBO_fan);
    Vertex fan[8] = {
        { 0.0f,  0.0f, 1,1,1 },
        { 0.15f, -0.26f, 1,0,0 },
        { 0.30f,  0.0f,  0,1,0 },
        { 0.15f,  0.26f, 0,0,1 },
        { -0.15f, 0.26f, 1,1,0 },
        { -0.30f, 0.0f,  1,0,1 },
        { -0.15f, -0.26f, 0,1,1 },
        { 0.15f, -0.26f, 1,0,0 }
    };
    glBindBuffer(GL_ARRAY_BUFFER, VBO_fan);
    glBufferData(GL_ARRAY_BUFFER, sizeof(fan), fan, GL_STATIC_DRAW);

    // Пятиугольник
    glGenBuffers(1, &VBO_pent);
    Vertex pent[6] = {
        { 0.600f,  0.350f, 1,0,0 },
        { 0.269f,  0.108f, 0,1,0 },
        { 0.377f, -0.283f, 0,0,1 },
        { 0.823f, -0.283f, 1,1,0 },
        { 0.931f,  0.108f, 0,1,1 },
        { 0.600f,  0.350f, 1,0,0 }
    };
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pent);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pent), pent, GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror();
}

// Режимы отрисовки с использованием разных шейдерных программ
void DrawConst() {
    glUseProgram(ProgramConst);

    GLint c = glGetAttribLocation(ProgramConst, "coord");
    glEnableVertexAttribArray(c);

    // Четырёхугольник
    glBindBuffer(GL_ARRAY_BUFFER, VBO_quad);
    glVertexAttribPointer(c, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glDrawArrays(GL_QUADS, 0, 4);

    // Веер
    glBindBuffer(GL_ARRAY_BUFFER, VBO_fan);
    glVertexAttribPointer(c, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 7);

    // Пятиугольник
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pent);
    glVertexAttribPointer(c, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 6);

    glDisableVertexAttribArray(c);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUseProgram(0);
}

void DrawFlat() {
    glUseProgram(ProgramFlat);
    glEnableVertexAttribArray(Attrib_coord);

    // Четырехугольник — красный
    glBindBuffer(GL_ARRAY_BUFFER, VBO_quad);
    glVertexAttribPointer(Attrib_coord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glUniform4f(UniColor, 1.0f, 0.0f, 0.0f, 1.0f);
    glDrawArrays(GL_QUADS, 0, 4);

    // Веер — синий
    glBindBuffer(GL_ARRAY_BUFFER, VBO_fan);
    glVertexAttribPointer(Attrib_coord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glUniform4f(UniColor, 0.0f, 0.0f, 1.0f, 1.0f);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 7);

    // Пятиугольник — фиолетовый
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pent);
    glVertexAttribPointer(Attrib_coord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glUniform4f(UniColor, 1.0f, 0.0f, 1.0f, 1.0f);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 6);

    glDisableVertexAttribArray(Attrib_coord);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUseProgram(0);
}

void DrawGrad() {
    glUseProgram(ProgramGrad);

    GLint c = glGetAttribLocation(ProgramGrad, "coord");
    glEnableVertexAttribArray(c);
    glEnableVertexAttribArray(Attrib_vcolor);

    // Четырёхугольник
    glBindBuffer(GL_ARRAY_BUFFER, VBO_quad);
    glVertexAttribPointer(c, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glVertexAttribPointer(Attrib_vcolor, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));
    glDrawArrays(GL_QUADS, 0, 4);

    // Веер
    glBindBuffer(GL_ARRAY_BUFFER, VBO_fan);
    glVertexAttribPointer(c, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glVertexAttribPointer(Attrib_vcolor, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));
    glDrawArrays(GL_TRIANGLE_FAN, 0, 7);

    // Пятиугольник
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pent);
    glVertexAttribPointer(c, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    glVertexAttribPointer(Attrib_vcolor, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));
    glDrawArrays(GL_TRIANGLE_FAN, 0, 6);

    glDisableVertexAttribArray(Attrib_vcolor);
    glDisableVertexAttribArray(c);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUseProgram(0);
}

void Draw() {
    switch (g_mode) {
    case MODE_CONST: DrawConst(); break;
    case MODE_FLAT:  DrawFlat();  break;
    case MODE_GRAD:  DrawGrad();  break;
    }
    checkOpenGLerror();
}

void Release() {
    glUseProgram(0);
    glDeleteProgram(ProgramConst);
    glDeleteProgram(ProgramFlat);
    glDeleteProgram(ProgramGrad);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteBuffers(1, &VBO_quad);
    glDeleteBuffers(1, &VBO_fan);
    glDeleteBuffers(1, &VBO_pent);
}

int main() {
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({ 800, 600 }),
        "OpenGL: 11 лаб.р.",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );
    window.setVerticalSyncEnabled(true);
    window.setActive(true);

    glewInit();
    InitShaders();
    InitVBO();

    std::cout << "1 = const, 2 = uniform, 3 = gradient, Esc = exit\n";

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (const auto* r = event->getIf<sf::Event::Resized>())
                glViewport(0, 0, r->size.x, r->size.y);
            else if (event->is<sf::Event::Closed>())
                window.close();
            else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                switch (k->code) {
                case sf::Keyboard::Key::Num1: g_mode = MODE_CONST; break;
                case sf::Keyboard::Key::Num2: g_mode = MODE_FLAT;  break;
                case sf::Keyboard::Key::Num3: g_mode = MODE_GRAD;  break;
                case sf::Keyboard::Key::Escape: window.close();    break;
                default: break;
                }
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Draw();
        window.display();
    }

    Release();
    return 0;
}