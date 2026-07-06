#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <vector>
#include <ctime>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const int ANCHO = 1280;
const int ALTO  = 720;

struct Camara {
    float x = 0.0f, y = 1.0f, z = 5.0f;
    float yaw   = -90.0f;
    float pitch =   0.0f;
    float frenteX = 0.0f, frenteY = 0.0f, frenteZ = -1.0f;
    float upX     = 0.0f, upY     =  1.0f, upZ     =  0.0f;
    float velocidad    = 5.0f;
    float sensibilidad = 0.1f;
} camara;

float deltaTiempo = 0.0f;
float ultimoFrame = 0.0f;

double ultimoMouseX = ANCHO / 2.0;
double ultimoMouseY = ALTO  / 2.0;
bool   primerMouse = true;

struct GotaLluvia {
    float x, y, z;
    float velocidad;
    float tiempoSplash;  // > 0 mientras la salpicadura esté activa en el suelo
};
const int CANT_GOTAS = 1200;
std::vector<GotaLluvia> gotasLluvia;

GLuint texturaPasto;
GLuint texturaLadrillo;
GLuint texturaArbol1;
GLuint texturaArbol2;

struct Arbol {
    float x, y, z;
    float ancho, alto;
    int tipo;
};
const int CANT_ARBOLES = 80;
std::vector<Arbol> bosque;

void actualizarVectoresCamara() {
    float yawRad   = camara.yaw   * (float)M_PI / 180.0f;
    float pitchRad = camara.pitch * (float)M_PI / 180.0f;

    camara.frenteX = cosf(pitchRad) * cosf(yawRad);
    camara.frenteY = sinf(pitchRad);
    camara.frenteZ = cosf(pitchRad) * sinf(yawRad);

    float longitud = sqrtf(camara.frenteX*camara.frenteX +
                           camara.frenteY*camara.frenteY +
                           camara.frenteZ*camara.frenteZ);
    camara.frenteX /= longitud;
    camara.frenteY /= longitud;
    camara.frenteZ /= longitud;
}

void controladorMouse(GLFWwindow* /*window*/, double xpos, double ypos) {
    if (primerMouse) {
        ultimoMouseX = xpos;
        ultimoMouseY = ypos;
        primerMouse = false;
    }

    double dx = xpos - ultimoMouseX;
    double dy = ultimoMouseY - ypos;
    ultimoMouseX = xpos;
    ultimoMouseY = ypos;

    camara.yaw   += (float)dx * camara.sensibilidad;
    camara.pitch += (float)dy * camara.sensibilidad;

    if (camara.pitch >  89.0f) camara.pitch =  89.0f;
    if (camara.pitch < -89.0f) camara.pitch = -89.0f;

    actualizarVectoresCamara();
}

void procesarEntrada(GLFWwindow* window) {
    float vel = camara.velocidad * deltaTiempo;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        camara.x += camara.frenteX * vel;
        camara.y += camara.frenteY * vel;
        camara.z += camara.frenteZ * vel;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        camara.x -= camara.frenteX * vel;
        camara.y -= camara.frenteY * vel;
        camara.z -= camara.frenteZ * vel;
    }

    // Movimiento lateral (frente x up)
    float derX = camara.frenteY * camara.upZ - camara.frenteZ * camara.upY;
    float derY = camara.frenteZ * camara.upX - camara.frenteX * camara.upZ;
    float derZ = camara.frenteX * camara.upY - camara.frenteY * camara.upX;
    float longitudDer = sqrtf(derX*derX + derY*derY + derZ*derZ);
    derX /= longitudDer; derY /= longitudDer; derZ /= longitudDer;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        camara.x -= derX * vel;
        camara.y -= derY * vel;
        camara.z -= derZ * vel;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        camara.x += derX * vel;
        camara.y += derY * vel;
        camara.z += derZ * vel;
    }

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

void aplicarCamara() {
    gluLookAt(
        camara.x, camara.y, camara.z,
        camara.x + camara.frenteX, camara.y + camara.frenteY, camara.z + camara.frenteZ,
        camara.upX, camara.upY, camara.upZ
    );
}

void cargarTextura(const char* nombreArchivo, GLuint* texturaId) {
    int ancho, alto, canales;
    stbi_set_flip_vertically_on_load(true);

    unsigned char *datos = stbi_load(nombreArchivo, &ancho, &alto, &canales, 0);
    if (datos) {
        glGenTextures(1, texturaId);
        glBindTexture(GL_TEXTURE_2D, *texturaId);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        GLenum formato = (canales == 4) ? GL_RGBA : GL_RGB;
        gluBuild2DMipmaps(GL_TEXTURE_2D, formato, ancho, alto, formato, GL_UNSIGNED_BYTE, datos);

        stbi_image_free(datos);
        printf("Textura '%s' cargada correctamente (%dx%d).\n", nombreArchivo, ancho, alto);
    } else {
        printf("Error al cargar la textura '%s'\n", nombreArchivo);
    }
}

void inicializarTexturas() {
    cargarTextura("grass.jpg", &texturaPasto);
    cargarTextura("brick.jpg", &texturaLadrillo);
    cargarTextura("tree1.png", &texturaArbol1);
    cargarTextura("tree2.png", &texturaArbol2);
}

void dibujarSuelo() {
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    float tamano = 40.0f;
    float mitadAnchoCamino = 3.5f; // Ancho a cada lado del centro (camino mide 7m en total)
    
    float repetirX = 12.0f;
    float repetirZ_pasto = 4.0f;
    float repetirZ_camino  = 1.5f;

    // 1. Césped Izquierdo
    glBindTexture(GL_TEXTURE_2D, texturaPasto);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f,     0.0f);          glVertex3f(-tamano, 0.0f, -tamano);
        glTexCoord2f(repetirX, 0.0f);          glVertex3f( tamano, 0.0f, -tamano);
        glTexCoord2f(repetirX, repetirZ_pasto); glVertex3f( tamano, 0.0f, -mitadAnchoCamino);
        glTexCoord2f(0.0f,     repetirZ_pasto); glVertex3f(-tamano, 0.0f, -mitadAnchoCamino);
    glEnd();

    // 2. Camino de Ladrillos/Adoquines (Centro)
    glBindTexture(GL_TEXTURE_2D, texturaLadrillo);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f,     0.0f);            glVertex3f(-tamano, 0.0f, -mitadAnchoCamino);
        glTexCoord2f(repetirX, 0.0f);            glVertex3f( tamano, 0.0f, -mitadAnchoCamino);
        glTexCoord2f(repetirX, repetirZ_camino);  glVertex3f( tamano, 0.0f,  mitadAnchoCamino);
        glTexCoord2f(0.0f,     repetirZ_camino);  glVertex3f(-tamano, 0.0f,  mitadAnchoCamino);
    glEnd();

    // 3. Césped Derecho
    glBindTexture(GL_TEXTURE_2D, texturaPasto);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f,     0.0f);          glVertex3f(-tamano, 0.0f,  mitadAnchoCamino);
        glTexCoord2f(repetirX, 0.0f);          glVertex3f( tamano, 0.0f,  mitadAnchoCamino);
        glTexCoord2f(repetirX, repetirZ_pasto); glVertex3f( tamano, 0.0f,  tamano);
        glTexCoord2f(0.0f,     repetirZ_pasto); glVertex3f(-tamano, 0.0f,  tamano);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

void inicializarBosque() {
    bosque.resize(CANT_ARBOLES);
    for (auto& t : bosque) {
        bool ladoIzquierdo = (rand() % 2 == 0);
        if (ladoIzquierdo) {
            t.z = -12.0f - (rand() % 260) * 0.1f; // -12 a -38 metros
        } else {
            t.z = 12.0f + (rand() % 260) * 0.1f;  // 12 a 38 metros
        }

        t.x = (rand() % 800 - 400) * 0.1f;
        t.y = -0.1f;
        t.ancho = 4.0f + (rand() % 30) * 0.1f;
        t.alto = 7.0f + (rand() % 50) * 0.1f;
        t.tipo = rand() % 2;
    }
}

void dibujarBosque() {
    float m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    float derX = m[0], derY = m[4], derZ = m[8];
    float upX = 0.0f, upY = 1.0f, upZ = 0.0f; // Eje vertical fijo (Cilíndrico)

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.1f); // Descarta píxeles transparentes de los árboles

    glColor3f(0.85f, 0.85f, 0.85f); // Tono grisáceo simulando neblina/distancia

    for (const auto& t : bosque) {
        if (t.tipo == 0) {
            glBindTexture(GL_TEXTURE_2D, texturaArbol1);
        } else {
            glBindTexture(GL_TEXTURE_2D, texturaArbol2);
        }

        float hw = t.ancho * 0.5f;
        float hh = t.alto * 0.5f;
        float cy = t.y + hh; // Centro del quad a la mitad de su altura para que apoye en el suelo

        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(t.x - derX*hw - upX*hh, cy - derY*hw - upY*hh, t.z - derZ*hw - upZ*hh);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(t.x + derX*hw - upX*hh, cy + derY*hw - upY*hh, t.z + derZ*hw - upZ*hh);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(t.x + derX*hw + upX*hh, cy + derY*hw + upY*hh, t.z + derZ*hw + upZ*hh);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(t.x - derX*hw + upX*hh, cy - derY*hw + upY*hh, t.z - derZ*hw + upZ*hh);
        glEnd();
    }

    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
}

void inicializarLluvia() {
    gotasLluvia.resize(CANT_GOTAS);
    for (auto& d : gotasLluvia) {
        d.x            = (rand() % 800 - 400) * 0.1f;
        d.y            = (rand() % 150)        * 0.1f;
        d.z            = (rand() % 800 - 400) * 0.1f;
        d.velocidad    = 9.0f + (rand() % 40) * 0.1f;
        d.tiempoSplash = 0.0f;
    }
}

void actualizarLluvia() {
    for (auto& d : gotasLluvia) {
        if (d.tiempoSplash > 0.0f) {
            d.tiempoSplash -= deltaTiempo;
            if (d.tiempoSplash <= 0.0f) {
                // Termina animación: reubica la gota en el cielo
                d.x = camara.x + (rand() % 800 - 400) * 0.1f;
                d.y = 15.0f;
                d.z = camara.z + (rand() % 800 - 400) * 0.1f;
            }
        } else {
            d.y -= d.velocidad * deltaTiempo;
            if (d.y < 0.0f) {
                d.y = 0.0f;
                d.tiempoSplash = 0.45f; // Inicia animación de salpicadura en suelo
            }
        }
    }
}

void dibujarSalpicaduras() {
    const float MAX_VIDA = 0.45f;
    const float MAX_R    = 0.35f;
    const int   SEGS     = 16;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE); // Evita oclusión de salpicaduras transparentes entre sí

    for (const auto& d : gotasLluvia) {
        if (d.tiempoSplash <= 0.0f) continue;

        float t     = 1.0f - (d.tiempoSplash / MAX_VIDA); // Progreso 0->1
        float r     = MAX_R * t;
        float alpha = (d.tiempoSplash / MAX_VIDA) * 0.8f; // Desvanecimiento

        glColor4f(0.75f, 0.9f, 1.0f, alpha);
        glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < SEGS; i++) {
            float angulo = i * 2.0f * (float)M_PI / SEGS;
            // 0.01f en altura evita z-fighting (parpadeo) con el plano del suelo
            glVertex3f(d.x + cosf(angulo) * r, 0.01f, d.z + sinf(angulo) * r);
        }
        glEnd();
    }

    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void dibujarLluvia() {
    float m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    float derX = m[0], derY = m[4], derZ = m[8]; // Rotación en pantalla

    // Up fijo en Y (Cilíndrico): la gota cae recta sin acostarse cuando miramos arriba
    float upX    = 0.0f;
    float upY    = 1.0f;
    float upZ    = 0.0f;

    float hw = 0.015f;
    float hh = 0.20f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glColor4f(0.75f, 0.9f, 1.0f, 0.55f);

    glBegin(GL_QUADS);
    for (const auto& d : gotasLluvia) {
        if (d.tiempoSplash > 0.0f) continue;
        float cx = d.x, cy = d.y, cz = d.z;
        glVertex3f(cx - derX*hw - upX*hh, cy - derY*hw - upY*hh, cz - derZ*hw - upZ*hh);
        glVertex3f(cx + derX*hw - upX*hh, cy + derY*hw - upY*hh, cz + derZ*hw - upZ*hh);
        glVertex3f(cx + derX*hw + upX*hh, cy + derY*hw + upY*hh, cz + derZ*hw + upZ*hh);
        glVertex3f(cx - derX*hw + upX*hh, cy - derY*hw + upY*hh, cz - derZ*hw + upZ*hh);
    }
    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void inicializarGLUT() {
    int argc = 1;
    char *argv[1] = {(char*)"app"};
    glutInit(&argc, argv);
}

GLFWwindow* inicializarVentana(int ancho, int alto, const char* titulo) {
    if (!glfwInit()) {
        printf("Error al inicializar GLFW\n");
        return nullptr;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(ancho, alto, titulo, nullptr, nullptr);
    if (!window) {
        printf("Error al crear la ventana GLFW\n");
        glfwTerminate();
        return nullptr;
    }

    glfwMakeContextCurrent(window);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, controladorMouse);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        printf("Error al inicializar GLAD\n");
        glfwTerminate();
        return nullptr;
    }

    return window;
}

void inicializarOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    inicializarTexturas();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0f, (float)ANCHO / (float)ALTO, 0.1f, 500.0f);

    glMatrixMode(GL_MODELVIEW);

    actualizarVectoresCamara();
}

int main() {
    srand((unsigned int)time(nullptr));

    inicializarGLUT();

    GLFWwindow* window = inicializarVentana(ANCHO, ALTO, "lluvia - billboards");
    if (!window) return -1;

    inicializarOpenGL();
    inicializarLluvia();
    inicializarBosque();

    while (!glfwWindowShouldClose(window)) {
        float frameActual = (float)glfwGetTime();
        deltaTiempo = frameActual - ultimoFrame;
        ultimoFrame = frameActual;

        procesarEntrada(window);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        aplicarCamara();

        dibujarSuelo();
        dibujarBosque();

        actualizarLluvia();
        dibujarLluvia();
        dibujarSalpicaduras();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
