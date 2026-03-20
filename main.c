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

    // Edit panel
    int selected = -1;
    // Editable buffers
    char nameText[32], redText[32];
    char greenText[32], blueText[32];
    char posXText[32], posYText[32];
    char velXText[32], velYText[32];
    char massText[32], radiusText[32];
    // Edit modes
    bool editName = false, editRed = false;
    bool editGreen = false, editBlue = false;
    bool editPosX = false, editPosY = false;
    bool editVelX = false, editVelY = false;
    bool editMass = false, editRadius = false;
    Vector2 panelPos = {0};
    Rectangle panelRect = {0};

    Camera2D camera = {0};
    camera.target = objects[target].pos;
    camera.offset = (Vector2){WIDTH/2, HEIGHT/2};
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    bool dtEditMode = false;
    char dtText[32] = "60.0";

    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        if (selected == -1) {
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
        }

        // Deselect panel when clicked on empty space
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            bool clickedObject = false;

            for (int i = 0; i < OBJ_COUNT; i++) {
                if (CheckHover(&objects[i], objects, camera)) {
                    clickedObject = true;
                    break;
                }
            }

            bool clickedPanel = CheckCollisionPointRec(GetMousePosition(), panelRect);

            if (!clickedObject && !clickedPanel) {
                selected = -1;
                // reset edit modes
                editPosX = editPosY = false;
                editVelX = editVelY = false;
                editMass = editRadius = false;
            }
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

        // Tooltip and Selection
        for (int i = 0; i < OBJ_COUNT; i++) {
            if (CheckHover(&objects[i], objects, camera)) {
                // Click to select
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    selected = i;

                    snprintf(nameText, 32, "%s", objects[i].name);
                    snprintf(posXText, 32, "%.2e", objects[i].pos.x);
                    snprintf(posYText, 32, "%.2e", objects[i].pos.y);
                    snprintf(velXText, 32, "%.2e", objects[i].vel.x);
                    snprintf(velYText, 32, "%.2e", objects[i].vel.y);
                    snprintf(massText, 32, "%.2e", objects[i].mass);
                    snprintf(radiusText, 32, "%.2f", objects[i].radius);
                    snprintf(redText, 32, "%d", objects[i].color.r);
                    snprintf(greenText, 32, "%d", objects[i].color.g);
                    snprintf(blueText, 32, "%d", objects[i].color.b);

                    panelPos = GetMousePosition(); // store position
                }

                // Stop tooltip when editing
                if (selected != -1) break;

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

        // Edit panel
        if (selected != -1) {
            Object *obj = &objects[selected];

            int fontSize = 15;
            int padding = 6;
            int width = 260;
            int lineHeight = 28;
            int height = lineHeight * 9 + padding * 2;

            Vector2 boxPos = { panelPos.x + 12, panelPos.y + 12 };
            panelRect = (Rectangle){boxPos.x, boxPos.y, width, height};

            if (boxPos.x + width > WIDTH) boxPos.x = WIDTH - width;
            if (boxPos.y + height > HEIGHT) boxPos.y = HEIGHT - height;

            DrawRectangle(boxPos.x, boxPos.y, width, height, Fade(BLACK, 0.8f));
            DrawRectangleLines(boxPos.x, boxPos.y, width, height, WHITE);

            int y = boxPos.y + padding;

            DrawText(obj->name, boxPos.x + padding, y, fontSize, PURPLE);
            y += lineHeight;

            DrawText("Name:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, nameText, 32, editName))
                editName = !editName;
            y += lineHeight;

            DrawText("Pos X:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, posXText, 32, editPosX))
                editPosX = !editPosX;
            y += lineHeight;

            DrawText("Pos Y:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, posYText, 32, editPosY))
                editPosY = !editPosY;
            y += lineHeight;

            DrawText("Vel X:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, velXText, 32, editVelX))
                editVelX = !editVelX;
            y += lineHeight;

            DrawText("Vel Y:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, velYText, 32, editVelY))
                editVelY = !editVelY;
            y += lineHeight;

            DrawText("Mass:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, massText, 32, editMass))
                editMass = !editMass;
            y += lineHeight;

            DrawText("Radius:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 150, 24}, radiusText, 32, editRadius))
                editRadius = !editRadius;
            y += lineHeight;

            DrawText("Color:", boxPos.x + padding, y, fontSize, WHITE);
            if (GuiTextBox((Rectangle){boxPos.x + 80, y, 48, 24}, redText, 32, editRed))
                editRed = !editRed;
            if (GuiTextBox((Rectangle){boxPos.x + 132, y, 48, 24}, greenText, 32, editGreen))
                editGreen = !editGreen;
            if (GuiTextBox((Rectangle){boxPos.x + 182, y, 48, 24}, blueText, 32, editBlue))
                editBlue = !editBlue;

            // Apply values
            if (!editName && strlen(nameText) > 0) obj->name = nameText;
            if (!editPosX && strlen(posXText) > 0) obj->pos.x = strtof(posXText, NULL);
            if (!editPosY && strlen(posYText) > 0) obj->pos.y = strtof(posYText, NULL);
            if (!editVelX && strlen(velXText) > 0) obj->vel.x = strtof(velXText, NULL);
            if (!editVelY && strlen(velYText) > 0) obj->vel.y = strtof(velYText, NULL);
            if (!editMass && strlen(massText) > 0) obj->mass = strtof(massText, NULL);
            if (!editRadius && strlen(radiusText) > 0) obj->radius = strtof(radiusText, NULL);
            if (!editRed && strlen(redText) > 0) obj->color.r = strtof(redText, NULL);
            if (!editGreen && strlen(greenText) > 0) obj->color.g = strtof(greenText, NULL);
            if (!editBlue && strlen(blueText) > 0) obj->color.b = strtof(blueText, NULL);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}