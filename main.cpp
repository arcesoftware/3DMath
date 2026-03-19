#include <SDL3/SDL.h>
#include <vector>
#include <cmath>
#include <algorithm>

struct Vec3 { float x, y, z; };
struct Particle { Vec3 pos; SDL_Color color; };

enum Mode {
    IMPLICIT,
    SDF_SHAPE,
    FRACTAL
};

int WIDTH = 1280;
int HEIGHT = 800;

std::vector<Particle> particles;
Mode currentMode = IMPLICIT;

// Camera
float camYaw = 0.0f;
float camPitch = 0.0f;
float camDist = 120.0f;
bool mouseDown = false;
int lastMouseX = 0, lastMouseY = 0;

// ------------------ MATH FUNCTIONS ------------------

float implicitFunc(float x, float y, float z) {
    return std::sin(x * 0.2f) +
        std::sin(y * 0.2f) +
        std::sin(z * 0.2f) +
        std::sin(x * y * 0.02f) -
        std::cos(z * x * 0.02f);
}

float sdf(Vec3 p) {
    float sphere = sqrt(p.x * p.x + p.y * p.y + p.z * p.z) - 15.0f;
    float waves = sin(p.x * 0.3f) * sin(p.y * 0.3f) * sin(p.z * 0.3f);
    return sphere + waves * 4.0f;
}

float mandelbulb(Vec3 p) {
    Vec3 z = p;
    float r = 0.0f;

    for (int i = 0; i < 6; i++) {
        r = sqrt(z.x * z.x + z.y * z.y + z.z * z.z);
        if (r > 2.0f) break;

        float theta = acos(z.z / (r + 0.0001f));
        float phi = atan2(z.y, z.x);
        float power = 6.0f;

        float zr = pow(r, power);
        theta *= power;
        phi *= power;

        z = {
            zr * sin(theta) * cos(phi),
            zr * sin(theta) * sin(phi),
            zr * cos(theta)
        };

        z.x += p.x;
        z.y += p.y;
        z.z += p.z;
    }

    return r;
}

// ------------------ GENERATORS ------------------

void generateImplicit() {
    particles.clear();

    for (float x = -30; x < 30; x += 1.0f) {
        for (float y = -30; y < 30; y += 1.0f) {
            for (float z = -30; z < 30; z += 1.0f) {

                float v = implicitFunc(x, y, z);

                if (fabs(v) < 0.2f) {
                    Uint8 r = (Uint8)((sin(x * 0.1f) + 1) * 127);
                    Uint8 g = (Uint8)((sin(y * 0.1f) + 1) * 127);
                    Uint8 b = (Uint8)((sin(z * 0.1f) + 1) * 127);

                    particles.push_back({ {x,y,z},{r,g,b,255} });
                }
            }
        }
    }
}

void generateSDF() {
    particles.clear();

    for (float x = -30; x < 30; x += 1.0f) {
        for (float y = -30; y < 30; y += 1.0f) {
            for (float z = -30; z < 30; z += 1.0f) {

                float d = sdf({ x,y,z });

                if (fabs(d) < 0.5f) {
                    Uint8 r = (Uint8)(255 - fabs(d) * 200);
                    Uint8 g = (Uint8)(100 + fabs(d) * 100);
                    Uint8 b = 255;

                    particles.push_back({ {x,y,z},{r,g,b,255} });
                }
            }
        }
    }
}

void generateFractal() {
    particles.clear();

    for (float x = -2; x < 2; x += 0.1f) {
        for (float y = -2; y < 2; y += 0.1f) {
            for (float z = -2; z < 2; z += 0.1f) {

                float m = mandelbulb({ x,y,z });

                if (m < 2.0f) {
                    Uint8 c = (Uint8)(m * 120);
                 
                }
            }
        }
    }
}

// ------------------ CAMERA ------------------

void handleMouse(SDL_Event& e) {
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        mouseDown = true;
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        mouseDown = false;
    }
    if (e.type == SDL_EVENT_MOUSE_MOTION && mouseDown) {
        camYaw += e.motion.xrel * 0.005f;
        camPitch += e.motion.yrel * 0.005f;

        camPitch = std::clamp(camPitch, -1.5f, 1.5f);
    }
}

// ------------------ MAIN ------------------

int main(int argc, char* argv[]) {

    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window* window = SDL_CreateWindow(
        "3D Math Geometry Engine",
        WIDTH, HEIGHT,
        SDL_WINDOW_RESIZABLE
    );

    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    generateImplicit();

    bool running = true;
    SDL_Event e;

    while (running) {

        while (SDL_PollEvent(&e)) {

            if (e.type == SDL_EVENT_QUIT)
                running = false;

            handleMouse(e);

            if (e.type == SDL_EVENT_KEY_DOWN) {
                if (e.key.key == SDLK_1) { currentMode = IMPLICIT; generateImplicit(); }
                if (e.key.key == SDLK_2) { currentMode = SDF_SHAPE; generateSDF(); }
                if (e.key.key == SDLK_3) { currentMode = FRACTAL; generateFractal(); }
                if (e.key.scancode == SDL_SCANCODE_R) {
                    if (currentMode == IMPLICIT) generateImplicit();
                    if (currentMode == SDF_SHAPE) generateSDF();
                    if (currentMode == FRACTAL) generateFractal();
                }
            }
        }

        const bool* keys = SDL_GetKeyboardState(NULL);

        if (keys[SDL_SCANCODE_W]) camDist -= 2.0f;
        if (keys[SDL_SCANCODE_S]) camDist += 2.0f;

        // ------------------ RENDER ------------------

        SDL_SetRenderDrawColor(renderer, 5, 5, 10, 255);
        SDL_RenderClear(renderer);

        float cY = cos(-camYaw), sY = sin(-camYaw);
        float cP = cos(-camPitch), sP = sin(-camPitch);

        for (auto& p : particles) {

            float wx = p.pos.x;
            float wy = p.pos.y;
            float wz = p.pos.z;

            float rx = wx * cY - wz * sY;
            float rz_t = wx * sY + wz * cY;

            float ry = wy * cP - rz_t * sP;
            float rz = wy * sP + rz_t * cP + camDist;

            if (rz > 1.0f) {
                float sx = rx * 800.0f / rz + WIDTH / 2;
                float sy = ry * 800.0f / rz + HEIGHT / 2;

                if (sx >= 0 && sx < WIDTH && sy >= 0 && sy < HEIGHT) {
                    SDL_SetRenderDrawColor(renderer, p.color.r, p.color.g, p.color.b, 255);
                    SDL_RenderPoint(renderer, sx, sy);

                }
            }
        }

        SDL_RenderPresent(renderer);
    }

    SDL_Quit();
    return 0;
}