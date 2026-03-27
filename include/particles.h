#ifndef PARTICLES_H
#define PARTICLES_H

#include "raylib.h"
#include <stdbool.h>

// ─────────────────────────────────────────────
//  CONSTANTS
// ─────────────────────────────────────────────

#define MAX_PARTICLES     300
#define MAX_COLOUR_MODES  4
#define GRAVITY_STRENGTH  0.06f
#define MOUSE_ATTRACT     0.025f
#define BOUNCE_DAMPEN     0.92f   // velocity multiplier on wall bounce
#define LIFETIME_MAX      300.0f  // frames a particle lives (3 seconds at 60fps)

// ─────────────────────────────────────────────
//  TYPES
// ─────────────────────────────────────────────

// A single particle with physics state and rendering data
typedef struct {
    Vector2 position;
    Vector2 velocity;
    float   radius;
    float   lifetime;     // counts down from LIFETIME_MAX to 0
    float   maxLifetime;  // stored so we can calculate fade ratio
    Color   color;
    bool    active;
} Particle;

// Holds all simulation state in one place
// This is good design practice — one struct owns all the data
typedef struct {
    Particle particles[MAX_PARTICLES];
    int      colourMode;
    bool     gravityOn;
    bool     attractOn;   // mouse attraction toggle
    int      activeCount; // tracked so we can display it cheaply
} ParticleSystem;

// A function pointer type for colour-picker functions
// This lets us swap colour behaviour at runtime — an advanced C pattern
typedef Color (*ColourPickerFn)(int index, int mode);

// ─────────────────────────────────────────────
//  PUBLIC FUNCTIONS
// ─────────────────────────────────────────────

// Initialise all particles to inactive state
void PS_Init(ParticleSystem *ps);

// Spawn a full burst of particles at a given position
void PS_Spawn(ParticleSystem *ps, Vector2 origin, ColourPickerFn pickColour);

// Update all active particles (physics, lifetime, bounds)
void PS_Update(ParticleSystem *ps, Vector2 mousePos, int screenW, int screenH);

// Draw all active particles with alpha fade based on lifetime
void PS_Draw(const ParticleSystem *ps);

// Reset all particles to inactive
void PS_Reset(ParticleSystem *ps);

// The colour picker function — selects colour based on index + mode
Color PS_PickColour(int index, int mode);

// Draw the HUD overlay (controls, stats)
void PS_DrawHUD(const ParticleSystem *ps);

#endif // PARTICLES_H
