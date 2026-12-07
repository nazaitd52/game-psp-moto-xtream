#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <psprtc.h>
#include <psppower.h>

#include <cmath>

PSP_MODULE_INFO("RiderRush", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512

static unsigned int __attribute__((aligned(16))) displayList[0x4000];

struct Bike {
    float x = 60.0f;
    float y = 180.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float angle = 0.0f;
    float angularVelocity = 0.0f;
    bool onGround = false;
};

struct Platform {
    float x;
    float y;
    float width;
    float height;
};

static Bike bike;

static Platform platforms[] = {
    {0.0f, 240.0f, 300.0f, 40.0f},
    {360.0f, 220.0f, 180.0f, 40.0f},
    {620.0f, 200.0f, 180.0f, 40.0f},
    {900.0f, 240.0f, 400.0f, 40.0f}
};

static float finishX = 1250.0f;
static bool finished = false;

float GetDeltaTime() {
    static unsigned long long lastTime = 0;
    unsigned long long now = sceKernelGetSystemTimeWide();

    float dt = (float)(now - lastTime) / 1000000.0f;
    lastTime = now;

    if (dt <= 0.0f || dt > 0.05f) {
        dt = 1.0f / 60.0f;
    }

    return dt;
}

void ResetBike() {
    bike.x = 60.0f;
    bike.y = 180.0f;
    bike.vx = 0.0f;
    bike.vy = 0.0f;
    bike.angle = 0.0f;
    bike.angularVelocity = 0.0f;
    bike.onGround = false;
    finished = false;
}

void UpdateBike(const SceCtrlData &pad, float dt) {
    const float enginePower = 700.0f;
    const float brakePower = 500.0f;
    const float tiltPower = 5.0f;
    const float gravity = 1400.0f;

    if (!finished) {
        if (pad.Buttons & PSP_CTRL_UP) {
            bike.vx += enginePower * dt;
        }

        if (pad.Buttons & PSP_CTRL_DOWN) {
            bike.vx -= brakePower * dt;
        }

        if (pad.Buttons & PSP_CTRL_LEFT) {
            bike.angularVelocity -= tiltPower * dt;
        }

        if (pad.Buttons & PSP_CTRL_RIGHT) {
            bike.angularVelocity += tiltPower * dt;
        }
    }

    bike.vx *= 0.995f;
    bike.vy += gravity * dt;

    bike.x += bike.vx * dt;
    bike.y += bike.vy * dt;
    bike.angle += bike.angularVelocity * dt;

    bike.onGround = false;

    for (const Platform &platform : platforms) {
        float bikeBottom = bike.y + 14.0f;
        float bikeLeft = bike.x - 18.0f;
        float bikeRight = bike.x + 18.0f;

        bool insideX = bikeRight > platform.x && bikeLeft < platform.x + platform.width;
        bool landing = bikeBottom >= platform.y && bikeBottom <= platform.y + 25.0f;

        if (insideX && landing && bike.vy >= 0.0f) {
            bike.y = platform.y - 14.0f;
            bike.vy = 0.0f;
            bike.onGround = true;
            bike.angularVelocity *= 0.5f;
        }
    }

    if (bike.y > SCREEN_HEIGHT + 100.0f) {
        ResetBike();
    }

    if (bike.x >= finishX) {
        finished = true;
    }

    if (bike.x < 0.0f) {
        bike.x = 0.0f;
        bike.vx = 0.0f;
    }
}

void DrawRect(float x, float y, float width, float height, unsigned int color) {
    sceGuColor(color);

    ScePspFVector3 vertices[2];
    vertices[0].x = x;
    vertices[0].y = y;
    vertices[0].z = 0.0f;

    vertices[1].x = x + width;
    vertices[1].y = y + height;
    vertices[1].z = 0.0f;

    sceGumDrawArray(
        GU_SPRITES,
        GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        2,
        0,
        vertices
    );
}

void Render() {
    sceGuStart(GU_DIRECT, displayList);

    sceGuClearColor(0xFF2E86C1);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumLoadIdentity();

    for (const Platform &platform : platforms) {
        DrawRect(
            platform.x,
            platform.y,
            platform.width,
            platform.height,
            0xFF27AE60
        );
    }

    DrawRect(finishX, 160.0f, 20.0f, 120.0f, 0xFFF1C40F);

    sceGuColor(0xFFE74C3C);

    ScePspFVector3 bikeVertices[2];
    bikeVertices[0].x = bike.x - 18.0f;
    bikeVertices[0].y = bike.y - 14.0f;
    bikeVertices[0].z = 0.0f;

    bikeVertices[1].x = bike.x + 18.0f;
    bikeVertices[1].y = bike.y + 14.0f;
    bikeVertices[1].z = 0.0f;

    sceGumDrawArray(
        GU_SPRITES,
        GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        2,
        0,
        bikeVertices
    );

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    sceGuInit();

    void *framebuffer0 = NULL;
    void *framebuffer1 = NULL;

    framebuffer0 = sceGuGetMemory(BUFFER_WIDTH * SCREEN_HEIGHT * 4);
    framebuffer1 = sceGuGetMemory(BUFFER_WIDTH * SCREEN_HEIGHT * 4);

    sceGuStart(GU_DIRECT, displayList);
    sceGuDrawBuffer(GU_PSM_8888, framebuffer0, BUFFER_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, framebuffer1, BUFFER_WIDTH);
    sceGuDepthBuffer(framebuffer0, BUFFER_WIDTH);

    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);

    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);

    sceGuFinish();
    sceGuDisplay(GU_TRUE);

    ResetBike();

    while (true) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        float dt = GetDeltaTime();
        UpdateBike(pad, dt);
        Render();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
