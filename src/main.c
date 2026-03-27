#include "raylib.h"
#include "particles.h"

int main(void)
{
    const int screenWidth  = 900;
    const int screenHeight = 600;

    InitWindow(screenWidth, screenHeight, "Particle Simulator");
    SetTargetFPS(60);

    ParticleSystem ps;
    PS_Init(&ps);

    ColourPickerFn pickColour = PS_PickColour;

    while (!WindowShouldClose())
    {
        Vector2 mouse = GetMousePosition();

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            PS_Spawn(&ps, mouse, pickColour);

        if (IsKeyPressed(KEY_G)) ps.gravityOn = !ps.gravityOn;
        if (IsKeyPressed(KEY_A)) ps.attractOn = !ps.attractOn;
        if (IsKeyPressed(KEY_C)) ps.colourMode = (ps.colourMode + 1) % MAX_COLOUR_MODES;
        if (IsKeyPressed(KEY_R)) PS_Reset(&ps);

        PS_Update(&ps, mouse, screenWidth, screenHeight);

        BeginDrawing();
            ClearBackground((Color){ 12, 14, 26, 255 });
            PS_Draw(&ps);
            DrawCircleLines((int)mouse.x, (int)mouse.y, 14, (Color){ 255, 255, 255, 160 });
            PS_DrawHUD(&ps);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
