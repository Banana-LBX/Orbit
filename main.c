#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include <stdio.h>
#include <math.h>
#include <stdbool.h>

#define WIDTH 1280
#define HEIGHT 720

#define G 6.67430e-11f // gravitational constant
#define OBJ_COUNT 3

float scale = 1e-6f; // meters to pixels
float dt = 10.0f;    // simulation speed

float minScale = 1e-10f;
float maxScale = 1e-2f;
float mindt = 0.0f;
float maxdt = 1e6f;

typedef struct {
    Vector2 pos;   // meters
    Vector2 vel;   // m/s
    float mass;
    float radius;  // pixels (not affected by scale or physics)
    Color color;
    const char *name;
} Object;

// Add acceleration to velocity
void applyAcceleration(Object *obj, Vector2 acc) {
    obj->vel.x += acc.x * dt;
    obj->vel.y += acc.y * dt;
}

// Apply velocity to position
void updatePosition(Object *obj) {
    obj->pos.x += obj->vel.x * dt;
    obj->pos.y += obj->vel.y * dt;
}

// Calculate gravitational acceleration on obj from other
Vector2 GetAcceleration(Object obj, Object other) {
    float dx = other.pos.x - obj.pos.x;
    float dy = other.pos.y - obj.pos.y;

    float distSq = dx*dx + dy*dy;
    float distance = sqrtf(distSq);

    if (distance < 1.0f) return (Vector2){0, 0}; // avoid collision

    float force = (G * other.mass) / distSq;

    return (Vector2){
        force * dx / distance,
        force * dy / distance
    };
}

// Convert world pos to screen pos
Vector2 WorldToScreen(Vector2 pos, Camera2D camera) {
    return (Vector2){
        WIDTH/2 + (pos.x - camera.target.x) * scale,
        HEIGHT/2 + (pos.y - camera.target.y) * scale 
    };
}

// Check if the cursor is over an object
bool CheckHover(Object *object, Object *objects, Camera2D camera) {
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < OBJ_COUNT; i++) {
        Vector2 screenPos = WorldToScreen(objects[i].pos, camera);

        float dx = mouse.x - screenPos.x;
        float dy = mouse.y - screenPos.y;

        float distSq = dx * dx + dy * dy;
        float radius = objects[i].radius;

        if (distSq <= radius * radius && &objects[i] == object) {
            return true;
        }
    }

    return false;
}

int main(void) {
    InitWindow(WIDTH, HEIGHT, "Orbit Simulation");

    Object objects[OBJ_COUNT] = {
        // Sun
        {
            {0, 0},
            {0, 0},
            1.989e30,
            60,
            ORANGE,
            "Sun"
        },
        // Earth
        {
            {1.496e11, 0},
            {0, 29780},
            5.972e24,
            5,
            GREEN,
            "Earth"
        },
        // Moon
        {
            {1.496e11 + 3.844e8, 0},
            {0, 29780 + 1022},
            7.347e22,
            1,
            LIGHTGRAY,
            "Moon"
        }
    };

    int target = 0;

    Camera2D camera = {0};
    camera.target = objects[target].pos;
    camera.offset = (Vector2){WIDTH/2, HEIGHT/2};
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    bool dtEditMode = false;
    char dtText[32] = "60.0";

    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        // Physics calculations
        for (int i = 0; i < OBJ_COUNT; i++) {
            Vector2 totalAcc = {0, 0};
            for (int j = 0; j < OBJ_COUNT; j++) {
                if (i == j) continue;

                Vector2 acc = GetAcceleration(objects[i], objects[j]);
                totalAcc.x += acc.x;
                totalAcc.y += acc.y;
            }

            applyAcceleration(&objects[i], totalAcc);
        }

        for (int i = 0; i < OBJ_COUNT; i++) {
            updatePosition(&objects[i]);
        }

        BeginDrawing();
        ClearBackground(BLACK);
        // Render objects and center to camera
        for (int i = 0; i < OBJ_COUNT; i++) {
            Vector2 screenPos = WorldToScreen(objects[i].pos, camera);

            float drawRadius = objects[i].radius;
            if (drawRadius < 2) drawRadius = 2; // minimum size

            if (i == target)
                camera.target = objects[i].pos;

            DrawCircleV(screenPos, drawRadius, objects[i].color);
        }

        // Edit simulation values
        DrawText("SPEED: ", 5, 17, 10, PURPLE);
        if (GuiTextBox((Rectangle){50, 10, 200, 24}, dtText, 32, dtEditMode)) {
            dtEditMode = !dtEditMode;
            if (!dtEditMode)
                dt = strtof(dtText, NULL);
        }
        // Clamp values
        if (scale < minScale) scale = minScale;
        if (scale > maxScale) scale = maxScale;
        if (dt < mindt) dt = mindt;
        if (dt > maxdt) dt = maxdt;

        float zoomFactor = 1.1f;
        float mouseWheel = GetMouseWheelMove();
        if (mouseWheel > 0.0f) {
            scale *= zoomFactor;
        }
        else if (mouseWheel < 0.0f) {
            scale /= zoomFactor;
        }

        // Tooltip
        for (int i = 0; i < OBJ_COUNT; i++) {
            if (CheckHover(&objects[i], objects, camera)) {
                // Build text lines
                char lines[5][128];
                snprintf(lines[0], sizeof(lines[0]), "Name: %s", objects[i].name);
                snprintf(lines[1], sizeof(lines[1]), "Pos: %.2e, %.2e", objects[i].pos.x, objects[i].pos.y);
                snprintf(lines[2], sizeof(lines[2]), "Vel: %.2e, %.2e", objects[i].vel.x, objects[i].vel.y);
                snprintf(lines[3], sizeof(lines[3]), "Mass: %.2e", objects[i].mass);
                snprintf(lines[4], sizeof(lines[4]), "Radius: %.2f", objects[i].radius);

                int fontSize = 15;
                int padding = 6;
                int lineCount = 5;
                int lineHeight = fontSize + 2;

                // Measure max width
                int maxWidth = 0;
                for (int j = 0; j < lineCount; j++) {
                    int w = MeasureText(lines[j], fontSize);
                    if (w > maxWidth) maxWidth = w;
                }

                int boxWidth = maxWidth + padding * 2;
                int boxHeight = lineCount * lineHeight + padding * 2;

                // Follow mouse
                Vector2 mouse = GetMousePosition();
                Vector2 boxPos = {
                    mouse.x + 12,
                    mouse.y + 12
                };

                // Clamp to screen
                if (boxPos.x + boxWidth > WIDTH)
                    boxPos.x = WIDTH - boxWidth;

                if (boxPos.y + boxHeight > HEIGHT)
                    boxPos.y = HEIGHT - boxHeight;

                if (boxPos.x < 0) boxPos.x = 0;
                if (boxPos.y < 0) boxPos.y = 0;

                // Draw background
                DrawRectangle(boxPos.x, boxPos.y, boxWidth, boxHeight, Fade(BLACK, 0.7f));
                DrawRectangleLines(boxPos.x, boxPos.y, boxWidth, boxHeight, WHITE);

                // Draw text
                for (int j = 0; j < lineCount; j++) {
                    DrawText(lines[j], boxPos.x + padding, boxPos.y + padding + j * lineHeight, fontSize, PURPLE);
                }

                // Only show one tooltip at a time
                break;
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}