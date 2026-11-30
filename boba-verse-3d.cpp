#include <freeglut.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct ObjectState {
    float x, y, z;
    float rx, ry, rz;
    float scale;
    float initX, initY, initZ;
    float initRX, initRY, initRZ;
};

struct Color3 {
    float r, g, b;
};

struct Theme {
    const char* name;
    Color3 bgTop;
    Color3 bgBottom;
    Color3 floorColor;
    Color3 gridColor;
    Color3 bobaCup;
    Color3 bobaLid;
    Color3 bobaStraw;
    Color3 donutDough;
    Color3 donutGlaze;
    Color3 consoleBody;
    Color3 consoleAccent;
    Color3 indicatorColor;
};

ObjectState objects[3] = {
    //  {      x,     y,    z,     rx,     ry,   rz, scale,  initX, initY, initZ, initRX, initRY, initRZ}
        { -1.85f, 0.05f, 0.0f,  12.0f, -18.0f, 0.0f,  1.0f, -1.85f, 0.05f,  0.0f,  12.0f, -18.0f,   0.0f}, // Boba Cup
        {  0.00f, 0.05f, 0.0f,  25.0f,  10.0f, 0.0f,  1.0f,  0.00f, 0.05f,  0.0f,  25.0f,  10.0f,   0.0f}, // Donut
        {  1.85f, 0.05f, 0.0f,  10.0f, -25.0f, 0.0f,  1.0f,  1.85f, 0.05f,  0.0f,  10.0f, -25.0f,   0.0f}  // Retro Console
};
int activeObject = -1;

int currentTheme = 0;
const int THEME_COUNT = 3;

Theme themes[THEME_COUNT] = {
    {
        "Pastel Pink",
        {0.102f, 0.063f, 0.200f},
        {0.220f, 0.110f, 0.360f},
        {0.340f, 0.220f, 0.480f},
        {0.980f, 0.580f, 0.850f},
        {1.000f, 0.660f, 0.840f},
        {1.000f, 0.930f, 0.970f},
        {0.520f, 0.980f, 0.860f},
        {0.980f, 0.840f, 0.620f},
        {1.000f, 0.520f, 0.780f},
        {0.460f, 0.920f, 0.980f},
        {0.720f, 0.480f, 0.980f},
        {0.980f, 0.880f, 0.400f}
    },
    {
        "Neon Cyber",
        {0.050f, 0.035f, 0.150f},
        {0.140f, 0.045f, 0.300f},
        {0.140f, 0.120f, 0.320f},
        {0.000f, 0.950f, 1.000f},
        {1.000f, 0.180f, 0.720f},
        {0.620f, 0.250f, 1.000f},
        {0.000f, 1.000f, 0.920f},
        {0.660f, 0.460f, 0.950f},
        {0.050f, 0.920f, 1.000f},
        {0.560f, 0.180f, 0.980f},
        {0.000f, 0.960f, 1.000f},
        {0.350f, 1.000f, 0.550f}
    },
    {
        "Sunset",
        {0.140f, 0.055f, 0.190f},
        {0.320f, 0.110f, 0.240f},
        {0.360f, 0.190f, 0.320f},
        {1.000f, 0.650f, 0.420f},
        {1.000f, 0.680f, 0.520f},
        {1.000f, 0.900f, 0.600f},
        {1.000f, 0.380f, 0.620f},
        {0.980f, 0.780f, 0.420f},
        {1.000f, 0.440f, 0.480f},
        {1.000f, 0.780f, 0.360f},
        {0.840f, 0.340f, 0.740f},
        {0.550f, 0.950f, 1.000f}
    }
};

bool isWireframe = false;
bool isPaused = false;
float animTime = 0.0f;
int lastElapsedMs = 0;

int winWidth = 1080;
int winHeight = 680;

void resetObject(int i) {
    objects[i].x = objects[i].initX;
    objects[i].y = objects[i].initY;
    objects[i].z = objects[i].initZ;
    objects[i].rx = objects[i].initRX;
    objects[i].ry = objects[i].initRY;
    objects[i].rz = objects[i].initRZ;
    objects[i].scale = 1.0f;
}

void resetAllObjects() {
    for (int i = 0; i < 3; i++) {
        resetObject(i);
    }
}

void applyTranslation(float dx, float dy, float dz) {
    for (int i = 0; i < 3; i++) {
        if (activeObject == 0 || activeObject == i + 1) {
            objects[i].x += dx;
            objects[i].y += dy;
            objects[i].z += dz;
        }
    }
}

void applyRotation(float drx, float dry, float drz) {
    for (int i = 0; i < 3; i++) {
        if (activeObject == 0 || activeObject == i + 1) {
            objects[i].rx += drx;
            objects[i].ry += dry;
            objects[i].rz += drz;
        }
    }
}

void applyScale(float ds) {
    for (int i = 0; i < 3; i++) {
        if (activeObject == 0 || activeObject == i + 1) {
            objects[i].scale += ds;
            if (objects[i].scale <= 0.25f) objects[i].scale = 0.25f;
            if (objects[i].scale >= 2.0f) objects[i].scale = 2.0f;
        }
    }
}

void drawGradientBackground() {
    const Theme& t = themes[currentTheme];

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, winWidth, 0, winHeight, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glBegin(GL_QUADS);
    glColor3f(t.bgBottom.r, t.bgBottom.g, t.bgBottom.b);
    glVertex2f(0.0f, 0.0f);
    glVertex2f((float)winWidth, 0.0f);
    glColor3f(t.bgTop.r, t.bgTop.g, t.bgTop.b);
    glVertex2f((float)winWidth, (float)winHeight);
    glVertex2f(0.0f, (float)winHeight);
    glEnd();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawFloorPlatform() {
    const Theme& t = themes[currentTheme];

    glPushMatrix();
    glTranslatef(0.0f, -0.82f, 0.0f);

    glPushMatrix();
    glScalef(6.8f, 0.16f, 3.6f);
    glColor3f(t.floorColor.r, t.floorColor.g, t.floorColor.b);
    glutSolidCube(1.0);
    glPopMatrix();

    glDisable(GL_LIGHTING);
    glColor3f(t.gridColor.r, t.gridColor.g, t.gridColor.b);
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    for (float x = -3.4f; x <= 3.41f; x += 0.425f) {
        glVertex3f(x, 0.085f, -1.8f);
        glVertex3f(x, 0.085f, 1.8f);
    }
    for (float z = -1.8f; z <= 1.81f; z += 0.45f) {
        glVertex3f(-3.4f, 0.085f, z);
        glVertex3f(3.4f, 0.085f, z);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

void drawBobaCup() {
    const Theme& t = themes[currentTheme];

    glPushMatrix();
    glTranslatef(0.0f, -0.52f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glColor3f(t.bobaLid.r, t.bobaLid.g, t.bobaLid.b);
    glutSolidTorus(0.06, 0.23, 16, 28);
    glPopMatrix();

    const float pearlPos[9][3] = {
        { -0.11f, -0.26f,  0.08f },
        {  0.10f, -0.27f,  0.07f },
        {  0.00f, -0.28f, -0.10f },
        { -0.04f, -0.18f,  0.13f },
        {  0.13f, -0.16f, -0.05f },
        { -0.13f, -0.14f, -0.06f },
        {  0.02f, -0.10f,  0.03f },
        { -0.07f, -0.34f, -0.01f },
        {  0.07f, -0.34f,  0.02f }
    };
    glColor3f(0.08f, 0.05f, 0.09f);
    for (int i = 0; i < 9; i++) {
        glPushMatrix();
        glTranslatef(pearlPos[i][0], pearlPos[i][1], pearlPos[i][2]);
        glutSolidSphere(0.065, 14, 14);
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(0.0f, 0.42f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glColor3f(t.bobaLid.r, t.bobaLid.g, t.bobaLid.b);
    glutSolidTorus(0.045, 0.41, 16, 32);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.43f, 0.0f);
    glScalef(1.0f, 0.36f, 1.0f);
    glColor3f(t.bobaLid.r, t.bobaLid.g, t.bobaLid.b);
    glutSolidSphere(0.40, 24, 16);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.10f, 0.56f, 0.02f);
    glRotatef(-16.0f, 0.0f, 0.0f, 1.0f);
    glScalef(0.065f, 0.78f, 0.065f);
    glColor3f(t.bobaStraw.r, t.bobaStraw.g, t.bobaStraw.b);
    glutSolidCube(1.0);
    glPopMatrix();

    if (!isWireframe) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glColor4f(t.bobaCup.r, t.bobaCup.g, t.bobaCup.b, 0.62f);
    }
    else {
        glColor3f(t.bobaCup.r, t.bobaCup.g, t.bobaCup.b);
    }

    glPushMatrix();
    glTranslatef(0.0f, 0.42f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.41, 1.00, 28, 12);
    glPopMatrix();

    if (!isWireframe) {
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
}

void drawDonut() {
    const Theme& t = themes[currentTheme];

    glPushMatrix();
    glColor3f(t.donutDough.r, t.donutDough.g, t.donutDough.b);
    glutSolidTorus(0.17, 0.36, 22, 36);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.035f);
    glColor3f(t.donutGlaze.r, t.donutGlaze.g, t.donutGlaze.b);
    glutSolidTorus(0.155, 0.36, 20, 36);
    glPopMatrix();

    const float sprinkleAngles[10] = {
        0.0f, 36.0f, 72.0f, 108.0f, 144.0f,
        180.0f, 216.0f, 252.0f, 288.0f, 324.0f
    };
    const float sprinkleColors[5][3] = {
        {1.0f, 0.95f, 0.45f},
        {0.45f, 0.96f, 1.0f},
        {0.98f, 0.98f, 1.0f},
        {0.62f, 1.0f, 0.72f},
        {0.82f, 0.55f, 1.0f}
    };

    for (int i = 0; i < 10; i++) {
        float rad = sprinkleAngles[i] * 3.14159265f / 180.0f;
        float radiusRing = (i % 2 == 0) ? 0.38f : 0.33f;
        float sx = std::cos(rad) * radiusRing;
        float sy = std::sin(rad) * radiusRing;

        glPushMatrix();
        glTranslatef(sx, sy, 0.185f);
        glRotatef(sprinkleAngles[i] + 35.0f, 0.0f, 0.0f, 1.0f);
        glColor3f(sprinkleColors[i % 5][0], sprinkleColors[i % 5][1], sprinkleColors[i % 5][2]);
        if (i % 2 == 0) {
            glScalef(0.08f, 0.03f, 0.03f);
            glutSolidCube(1.0);
        }
        else {
            glutSolidSphere(0.028, 10, 10);
        }
        glPopMatrix();
    }
}

void drawRetroConsole() {
    const Theme& t = themes[currentTheme];

    glPushMatrix();
    glScalef(0.86f, 0.94f, 0.58f);
    glColor3f(t.consoleBody.r, t.consoleBody.g, t.consoleBody.b);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.16f, 0.295f);
    glScalef(0.66f, 0.42f, 0.04f);
    glColor3f(0.10f, 0.07f, 0.20f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.16f, 0.318f);
    glScalef(0.54f, 0.32f, 0.02f);
    glColor3f(0.45f, 1.00f, 0.88f);
    glutSolidCube(1.0);
    glPopMatrix();

    glColor3f(t.consoleAccent.r, t.consoleAccent.g, t.consoleAccent.b);
    glPushMatrix();
    glTranslatef(-0.20f, -0.22f, 0.305f);
    glScalef(0.18f, 0.06f, 0.05f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-0.20f, -0.22f, 0.305f);
    glScalef(0.06f, 0.18f, 0.05f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.14f, -0.25f, 0.305f);
    glScalef(0.08f, 0.08f, 0.05f);
    glColor3f(1.0f, 0.45f, 0.78f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.25f, -0.18f, 0.305f);
    glScalef(0.08f, 0.08f, 0.05f);
    glColor3f(1.0f, 0.90f, 0.42f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.28f, 0.56f, -0.05f);
    glScalef(0.05f, 0.24f, 0.05f);
    glColor3f(t.consoleAccent.r, t.consoleAccent.g, t.consoleAccent.b);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.28f, 0.70f, -0.05f);
    glColor3f(1.0f, 0.55f, 0.85f);
    glutSolidSphere(0.055, 12, 12);
    glPopMatrix();
}

void drawActiveMarker() {
    const Theme& t = themes[currentTheme];

    glDisable(GL_LIGHTING);
    glColor3f(t.indicatorColor.r, t.indicatorColor.g, t.indicatorColor.b);

    glPushMatrix();
    glScalef(1.18f, 1.18f, 1.18f);
    glutWireCube(1.05);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -0.60f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glutWireTorus(0.02, 0.58, 8, 24);
    glPopMatrix();

    glEnable(GL_LIGHTING);
}

void drawBitmapText(float x, float y, const char* text, void* font) {
    glRasterPos2f(x, y);
    for (int i = 0; text[i] != '\0'; i++) {
        glutBitmapCharacter(font, text[i]);
    }
}

void drawTextOverlay() {
    const Theme& t = themes[currentTheme];

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, winWidth, 0, winHeight, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.03f, 0.12f, 0.65f);

    glBegin(GL_QUADS);
    glVertex2f(14.0f, (float)winHeight - 14.0f);
    glVertex2f(420.0f, (float)winHeight - 14.0f);
    glVertex2f(420.0f, (float)winHeight - 134.0f);
    glVertex2f(14.0f, (float)winHeight - 134.0f);
    glEnd();

    glBegin(GL_QUADS);
    glVertex2f(14.0f, 10.0f);
    glVertex2f((float)winWidth - 14.0f, 10.0f);
    glVertex2f((float)winWidth - 14.0f, 100.0f);
    glVertex2f(14.0f, 100.0f);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(1.0f, 0.72f, 0.92f);
    drawBitmapText(26.0f, (float)winHeight - 36.0f, "BOBA-VERSE 3D  //  Y2K PASTEL STUDIO", GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.95f, 0.95f, 1.0f);
    drawBitmapText(26.0f, (float)winHeight - 58.0f, "Scene : Floor Grid + Boba Cup + Donut + Retro Console", GLUT_BITMAP_HELVETICA_12);

    const char* activeLabel = "None";
    switch (activeObject) {
    case 0:
        activeLabel = "All Objects";
        break;
    case 1:
        activeLabel = "Boba Cup";
        break;
    case 2:
        activeLabel = "Donut";
        break;
    case 3:
        activeLabel = "Retro Game Console";
        break;
    default:
        activeLabel = "None";
    }
    char currentObject[128];
    strcpy_s(currentObject, "Selected Object: ");
    strcat_s(currentObject, activeLabel);

    glColor3f(0.92f, 0.86f, 1.0f);
    drawBitmapText(26.0f, (float)winHeight - 80.0f, currentObject, GLUT_BITMAP_HELVETICA_12);

    char themeInfo[128];
    std::snprintf(themeInfo, sizeof(themeInfo), "Theme (F1): %s  |  Mode (F2): %s",
        t.name, isWireframe ? "Wireframe" : "Solid");
    glColor3f(0.65f, 0.95f, 1.0f);
    drawBitmapText(26.0f, (float)winHeight - 102.0f, themeInfo, GLUT_BITMAP_HELVETICA_12);

    char animInfo[128];
    std::snprintf(animInfo, sizeof(animInfo), "Animation (Space): %s", isPaused ? "PAUSED" : "ACTIVE");
    glColor3f(1.0f, 0.88f, 0.55f);
    drawBitmapText(26.0f, (float)winHeight - 124.0f, animInfo, GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.92f, 0.86f, 1.0f);
    drawBitmapText(26.0f, 80.0f, "Controls: ", GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.92f, 0.86f, 1.0f);
    drawBitmapText(26.0f, 60.0f,
        "1/2/3 - Select object, P - Select all objects, 0 - Unselect, R - Reset selected object, HOME - Reset all objects, ESC - Exit Program",
        GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.92f, 0.86f, 1.0f);
    drawBitmapText(26.0f, 40.0f,
        "W/S - Move Up/Down, A/D - Move Left/Right, Z/X - Forward/Backward, UP/DOWN ARROW - Rotate X, LEFT/RIGHT ARROW - Rotate Y, Q/E - Rotate Z",
        GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.92f, 0.86f, 1.0f);
    drawBitmapText(26.0f, 20.0f,
        "+/- or PgUp/PgDn - Scale up/down, SPACE - Pause/Resume Anim, F1 - Change Theme, F2 - Toggle Wireframe",
        GLUT_BITMAP_HELVETICA_12);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void idle() {
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    float dt = (nowMs - lastElapsedMs) / 1000.0f;
    lastElapsedMs = nowMs;

    if (dt > 0.1f) dt = 0.1f;

    if (!isPaused) {
        animTime += dt;
    }

    glutPostRedisplay();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    drawGradientBackground();

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(
        0.0, 1.35, 5.9,
        0.0, 0.00, 0.0,
        0.0, 1.00, 0.0
    );

    GLfloat lightPos[] = { 2.5f, 5.0f, 4.5f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    if (isWireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    drawFloorPlatform();

    for (int i = 0; i < 3; i++) {
        bool isActive = (activeObject == 0 || activeObject == i + 1);

        float bobOffset = std::sin(animTime * 2.1f + i * 1.4f) * 0.08f;
        float idleSpin = animTime * 18.0f;
        float pulseScale = isActive ? (1.0f + std::sin(animTime * 4.5f) * 0.035f) : 1.0f;

        glPushMatrix();
        glTranslatef(objects[i].x, objects[i].y + bobOffset, objects[i].z);

        glRotatef(objects[i].rx, 1.0f, 0.0f, 0.0f);
        glRotatef(objects[i].ry + idleSpin, 0.0f, 1.0f, 0.0f);
        glRotatef(objects[i].rz, 0.0f, 0.0f, 1.0f);

        glScalef(objects[i].scale * pulseScale,
            objects[i].scale * pulseScale,
            objects[i].scale * pulseScale);

        if (i == 0) drawBobaCup();
        else if (i == 1) drawDonut();
        else drawRetroConsole();

        if (isActive) drawActiveMarker();
        glPopMatrix();
    }

    drawTextOverlay();

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    winWidth = w;
    winHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / (double)h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    const float moveStep = 0.15f;
    const float rotateStep = 8.0f;
    const float scaleStep = 0.05f;

    switch (key) {
    case '0':
        activeObject = -1;
        break;
    case '1':
        activeObject = 1;
        break;
    case '2':
        activeObject = 2;
        break;
    case '3':
        activeObject = 3;
        break;
    case 'p':
    case 'P':
        activeObject = 0;
        break;

    case 'w':
    case 'W':
        applyTranslation(0.0f, moveStep, 0.0f);
        break;
    case 's':
    case 'S':
        applyTranslation(0.0f, -moveStep, 0.0f);
        break;
    case 'a':
    case 'A':
        applyTranslation(-moveStep, 0.0f, 0.0f);
        break;
    case 'd':
    case 'D':
        applyTranslation(moveStep, 0.0f, 0.0f);
        break;
    case 'z':
    case 'Z':
        applyTranslation(0.0f, 0.0f, moveStep);
        break;
    case 'x':
    case 'X':
        applyTranslation(0.0f, 0.0f, -moveStep);
        break;

    case 'q':
    case 'Q':
        applyRotation(0.0f, 0.0f, rotateStep);
        break;
    case 'e':
    case 'E':
        applyRotation(0.0f, 0.0f, -rotateStep);
        break;

    case '=':
    case '+':
        applyScale(scaleStep);
        break;
    case '-':
    case '_':
        applyScale(-scaleStep);
        break;

    case ' ':
        isPaused = !isPaused;
        break;

    case 'r':
    case 'R':
        if (activeObject == 0) resetAllObjects();
        else if (activeObject != -1) resetObject(activeObject - 1);
        break;

    case 27:
        std::exit(0);
        break;
    }

    glutPostRedisplay();
}

void specialKey(int key, int x, int y) {
    (void)x;
    (void)y;

    const float rotateStep = 8.0f;
    const float scaleStep = 0.05f;

    switch (key) {
    case GLUT_KEY_UP:
        applyRotation(-rotateStep, 0.0f, 0.0f);
        break;
    case GLUT_KEY_DOWN:
        applyRotation(rotateStep, 0.0f, 0.0f);
        break;
    case GLUT_KEY_LEFT:
        applyRotation(0.0f, -rotateStep, 0.0f);
        break;
    case GLUT_KEY_RIGHT:
        applyRotation(0.0f, rotateStep, 0.0f);
        break;

    case GLUT_KEY_PAGE_UP:
        applyScale(scaleStep);
        break;
    case GLUT_KEY_PAGE_DOWN:
        applyScale(-scaleStep);
        break;

    case GLUT_KEY_HOME:
        resetAllObjects();
        activeObject = -1;
        break;

    case GLUT_KEY_F1:
        currentTheme = (currentTheme + 1) % THEME_COUNT;
        break;

    case GLUT_KEY_F2:
        isWireframe = !isWireframe;
        break;
    }

    glutPostRedisplay();
}

void initOpenGL() {
    glClearColor(0.102f, 0.063f, 0.200f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    GLfloat ambientLight[] = { 0.35f, 0.30f, 0.45f, 1.0f };
    GLfloat diffuseLight[] = { 0.95f, 0.92f, 1.00f, 1.0f };
    GLfloat specularLight[] = { 0.85f, 0.85f, 0.95f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat matSpecular[] = { 0.45f, 0.45f, 0.50f, 1.0f };
    GLfloat matShininess[] = { 36.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);

    glShadeModel(GL_SMOOTH);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winWidth, winHeight);
    glutInitWindowPosition(100, 80);
    glutCreateWindow("BOBA-VERSE 3D - Y2K Pastel Neon World");

    initOpenGL();
    lastElapsedMs = glutGet(GLUT_ELAPSED_TIME);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKey);
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}