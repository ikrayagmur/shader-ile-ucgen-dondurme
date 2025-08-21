// ders5.c - ES 2.0: mat3 dönüşüm ile dönen üçgen
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <GLES2/gl2.h>
#include <GLFW/glfw3.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, 1);
    }
}

// Basit log yardımcıları
static void print_shader_log(GLuint obj, int isProgram) {
    GLint len = 0;
    if (isProgram) glGetProgramiv(obj, GL_INFO_LOG_LENGTH, &len);
    else glGetShaderiv(obj, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        char* log = (char*)malloc(len);
        if (isProgram) glGetProgramInfoLog(obj, len, NULL, log);
        else glGetShaderInfoLog(obj, len, NULL, log);
        fprintf(stderr, "%s\n", log);
        free(log);
    }
}
static GLuint compile_shader(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        fprintf(stderr, "Shader derleme hatasi\n");
        print_shader_log(sh, 0);
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}
static GLuint make_program(const char* vsrc, const char* fsrc) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vsrc);
    if (!vs) return 0;
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fsrc);
    if (!fs) { glDeleteShader(vs); return 0; }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        fprintf(stderr, "Program link hatasi\n");
        print_shader_log(prog, 1);
        glDeleteProgram(prog);
        prog = 0;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// ES 2.0 shaderları: uniform mat3 ile 2B dönüşüm
static const char* VSRC =
    "attribute vec2 aPos;\n"
    "uniform mat3 uM;\n"
    "void main(){\n"
    "  vec3 p = vec3(aPos, 1.0);\n"
    "  vec3 tp = uM * p;           // 2B dönüşüm\n"
    "  gl_Position = vec4(tp.xy, 0.0, 1.0);\n"
    "}\n";

static const char* FSRC =
    "precision mediump float;\n"
    "uniform vec4 uColor;\n"
    "void main(){\n"
    "  gl_FragColor = uColor;\n"
    "}\n";

// Sütun-major 3x3 rotasyon matrisi (2B): [cos -sin 0; sin cos 0; 0 0 1]
static void make_rotation_mat3(float radians, float outM[9]) {
    float c = cosf(radians);
    float s = sinf(radians);
    // OpenGL sütun-major beklentisiyle dolduruyoruz
    outM[0] =  c;  outM[3] = -s;  outM[6] = 0.0f;
    outM[1] =  s;  outM[4] =  c;  outM[7] = 0.0f;
    outM[2] = 0.0f; outM[5] = 0.0f; outM[8] = 1.0f;
}

// Opsiyonel: ölçek ve çeviri eklemek istersen (S*T*R)
static void mul_mat3(const float A[9], const float B[9], float R[9]) {
    for (int col = 0; col < 3; ++col) {
        for (int row = 0; row < 3; ++row) {
            R[col*3 + row] =
                A[0*3 + row]*B[col*3 + 0] +
                A[1*3 + row]*B[col*3 + 1] +
                A[2*3 + row]*B[col*3 + 2];
        }
    }
}
static void make_scale_mat3(float sx, float sy, float outM[9]) {
    outM[0]=sx; outM[3]=0;  outM[6]=0;
    outM[1]=0;  outM[4]=sy; outM[7]=0;
    outM[2]=0;  outM[5]=0;  outM[8]=1;
}
static void make_translate_mat3(float tx, float ty, float outM[9]) {
    outM[0]=1; outM[3]=0; outM[6]=tx;
    outM[1]=0; outM[4]=1; outM[7]=ty;
    outM[2]=0; outM[5]=0; outM[8]=1;
}

int main(void) {
    if (!glfwInit()) {
        fprintf(stderr, "GLFW init failed\n");
        return -1;
    }

    // ES 2.0 bağlamı
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* win = glfwCreateWindow(800, 600, "ders5 - ES2 Donusumler", NULL, NULL);
    if (!win) {
        fprintf(stderr, "Window create failed\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(win);
    glfwSetKeyCallback(win, key_callback);
    glfwSetFramebufferSizeCallback(win, framebuffer_size_callback);
    glfwSwapInterval(1);

    GLuint program = make_program(VSRC, FSRC);
    if (!program) {
        fprintf(stderr, "Shader program olusmadi\n");
        glfwDestroyWindow(win);
        glfwTerminate();
        return -1;
    }
    GLint aPos   = glGetAttribLocation(program, "aPos");
    GLint uColor = glGetUniformLocation(program, "uColor");
    GLint uM     = glGetUniformLocation(program, "uM");

    // Basit üçgen (NDC)
    GLfloat triVerts[] = {
        -0.4f, -0.4f,
         0.4f, -0.4f,
         0.0f,  0.5f
    };

    // VBO
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triVerts), triVerts, GL_STATIC_DRAW);

    // Arka plan
    glClearColor(0.08f, 0.10f, 0.14f, 1.0f);

    // Başlangıç viewport
    int w, h; glfwGetFramebufferSize(win, &w, &h); glViewport(0, 0, w, h);

    while (!glfwWindowShouldClose(win)) {
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(program);

        // Renk
        glUniform4f(uColor, 0.9f, 0.7f, 0.2f, 1.0f);

        // Zaman tabanlı dönme
        float t = (float)glfwGetTime();
        float angle = t; // saniyede ~1 rad
        float R[9]; make_rotation_mat3(angle, R);

        // İstersen ufak ölçek ve çeviri de uygula:
        // float S[9], T[9], RS[9], TRS[9];
        // make_scale_mat3(0.9f, 0.9f, S);
        // make_translate_mat3(0.0f, 0.0f, T);
        // mul_mat3(R, S, RS);     // RS = R*S
        // mul_mat3(T, RS, TRS);   // TRS = T*(R*S)
        // glUniformMatrix3fv(uM, 1, GL_FALSE, TRS);

        glUniformMatrix3fv(uM, 1, GL_FALSE, R);

        // Attribute
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray((GLuint)aPos);
        glVertexAttribPointer((GLuint)aPos, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

        // Çiz
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glDisableVertexAttribArray((GLuint)aPos);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
