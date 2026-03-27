#include "particles.h"
#include <math.h>
#include <stdio.h>

// ─────────────────────────────────────────────
//  INTERNAL HELPERS  (static = private to this file)
// ─────────────────────────────────────────────

// Clamps a float between a min and max value
static float Clampf(float value, float min, float max)
{
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

// Returns a colour with its alpha scaled by a 0.0–1.0 ratio
// Used to fade particles out as their lifetime drops
static Color FadeColour(Color c, float alpha)
{
    c.a = (unsigned char)(alpha * 255.0f);
    return c;
}

// ─────────────────────────────────────────────
//  COLOUR PICKER  (implements the function pointer type)
// ─────────────────────────────────────────────

Color PS_PickColour(int index, int mode)
{
    switch (mode)
    {
        case 0: // Cool blue/cyan
            return (Color){ 80, 180 + (index % 70), 255, 255 };

        case 1: // Warm orange/red
            return (Color){ 255, 120 + (index % 100), 60, 255 };

        case 2: // Electric green/yellow
            return (Color){ 120 + (index % 100), 255, 80, 255 };

        case 3: // Purple/pink
            return (Color){ 200 + (index % 55), 80, 200 + (index % 55), 255 };

        default:
            return WHITE;
    }
}

// ─────────────────────────────────────────────
//  PUBLIC FUNCTIONS
// ─────────────────────────────────────────────

void PS_Init(ParticleSystem *ps)
{
    // Set everything to zero/false using a loop
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        ps->particles[i].active   = false;
        ps->particles[i].lifetime = 0.0f;
    }

    ps->colourMode  = 0;
    ps->gravityOn   = false;
    ps->attractOn   = true;
    ps->activeCount = 0;
}

void PS_Spawn(ParticleSystem *ps, Vector2 origin, ColourPickerFn pickColour)
{
    // Spawn particles evenly spread around a full circle (2*PI radians)
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        float angle = ((float)i / (float)MAX_PARTICLES) * 2.0f * PI;
        float speed = 1.5f + (float)(i % 8) * 0.4f; // varied speeds

        Particle *p   = &ps->particles[i]; // pointer to avoid copying the struct
        p->position   = origin;
        p->velocity.x = cosf(angle) * speed;
        p->velocity.y = sinf(angle) * speed;
        p->radius     = 2.5f + (float)(i % 4) * 0.5f;
        p->lifetime   = LIFETIME_MAX - (float)(i % 40); // stagger lifetimes
        p->maxLifetime = p->lifetime;
        p->color      = pickColour(i, ps->colourMode); // call via function pointer
        p->active     = true;
    }

    ps->activeCount = MAX_PARTICLES;
}

void PS_Update(ParticleSystem *ps, Vector2 mousePos, int screenW, int screenH)
{
    ps->activeCount = 0; // recount each frame

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particle *p = &ps->particles[i];

        if (!p->active) continue;

        // ── Lifetime ──────────────────────────────
        p->lifetime -= 1.0f;
        if (p->lifetime <= 0.0f)
        {
            p->active = false;
            continue;
        }

        // ── Gravity ───────────────────────────────
        if (ps->gravityOn)
        {
            p->velocity.y += GRAVITY_STRENGTH;
        }

        // ── Mouse attraction ──────────────────────
        if (ps->attractOn)
        {
            float dx       = mousePos.x - p->position.x;
            float dy       = mousePos.y - p->position.y;
            float distSq   = dx * dx + dy * dy;

            // Only attract if not too close (avoids divide-by-near-zero)
            if (distSq > 100.0f)
            {
                float dist        = sqrtf(distSq);
                p->velocity.x    += (dx / dist) * MOUSE_ATTRACT;
                p->velocity.y    += (dy / dist) * MOUSE_ATTRACT;
            }
        }

        // ── Speed cap — stops particles flying away forever ──
        float speed = sqrtf(p->velocity.x * p->velocity.x + p->velocity.y * p->velocity.y);
        if (speed > 8.0f)
        {
            p->velocity.x = (p->velocity.x / speed) * 8.0f;
            p->velocity.y = (p->velocity.y / speed) * 8.0f;
        }

        // ── Move ──────────────────────────────────
        p->position.x += p->velocity.x;
        p->position.y += p->velocity.y;

        // ── Wall bouncing with damping ─────────────
        if (p->position.x <= p->radius || p->position.x >= screenW - p->radius)
        {
            p->velocity.x *= -BOUNCE_DAMPEN;
            p->position.x  = Clampf(p->position.x, p->radius, screenW - p->radius);
        }
        if (p->position.y <= p->radius || p->position.y >= screenH - p->radius)
        {
            p->velocity.y *= -BOUNCE_DAMPEN;
            p->position.y  = Clampf(p->position.y, p->radius, screenH - p->radius);
        }

        ps->activeCount++;
    }
}

void PS_Draw(const ParticleSystem *ps)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        const Particle *p = &ps->particles[i];
        if (!p->active) continue;

        // Calculate fade: 1.0 when new, 0.0 when dead
        float lifeRatio = p->lifetime / p->maxLifetime;
        lifeRatio       = Clampf(lifeRatio, 0.0f, 1.0f);

        Color faded = FadeColour(p->color, lifeRatio);

        // Draw a glow by layering a larger semi-transparent circle behind
        Color glow  = FadeColour(p->color, lifeRatio * 0.25f);
        DrawCircleV(p->position, p->radius * 2.2f, glow);
        DrawCircleV(p->position, p->radius,         faded);
    }
}

void PS_Reset(ParticleSystem *ps)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        ps->particles[i].active   = false;
        ps->particles[i].lifetime = 0.0f;
    }
    ps->activeCount = 0;
}

void PS_DrawHUD(const ParticleSystem *ps)
{
    // ── Title ─────────────────────────────────
    DrawText("PARTICLE SIMULATOR", 20, 18, 26, WHITE);

    // ── Controls ──────────────────────────────
    int y = 62;
    DrawText("Left Click  : spawn particles",  20, y,       18, LIGHTGRAY);
    DrawText("G  : toggle gravity",            20, y + 24,  18, LIGHTGRAY);
    DrawText("A  : toggle attraction",         20, y + 48,  18, LIGHTGRAY);
    DrawText("C  : cycle colour mode",         20, y + 72,  18, LIGHTGRAY);
    DrawText("R  : reset",                     20, y + 96,  18, LIGHTGRAY);

    // ── Status indicators ─────────────────────
    int sy = y + 136;
    DrawText("Gravity",   20, sy,      18, GRAY);
    DrawText(ps->gravityOn ? "ON"  : "OFF",
             90, sy, 18, ps->gravityOn ? GREEN : RED);

    DrawText("Attract",   20, sy + 26, 18, GRAY);
    DrawText(ps->attractOn ? "ON" : "OFF",
             90, sy + 26, 18, ps->attractOn ? GREEN : RED);

    // ── Particle count ────────────────────────
    char countBuf[32];
    sprintf(countBuf, "Particles: %d / %d", ps->activeCount, MAX_PARTICLES);
    DrawText(countBuf, 20, sy + 56, 18, LIGHTGRAY);

    // Colour mode label
    const char *modeNames[MAX_COLOUR_MODES] = { "BLUE", "ORANGE", "GREEN", "PURPLE" };
    char modeBuf[32];
    sprintf(modeBuf, "Mode: %s", modeNames[ps->colourMode]);
    DrawText(modeBuf, 20, sy + 80, 18, LIGHTGRAY);

    // ── FPS (top right) ───────────────────────
    char fpsBuf[16];
    sprintf(fpsBuf, "FPS: %d", GetFPS());
    DrawText(fpsBuf, 820, 18, 18, WHITE);
}
