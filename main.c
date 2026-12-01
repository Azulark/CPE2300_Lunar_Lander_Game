
 // CPE2300 - Lunar Lander
 // Main game file

#include "raylib.h"
#include "graphics/LL_graphics.h"
#include "rotations/rotation.h"

#include <math.h>
#include <stdbool.h>

// Rocket position and orientation
float rocket_x = 300.0f;
float rocket_y = 200.0f;

float rocket_angle = 0.0f;
float rotation_speed = 90.0f;

// Physics variables
float velocity_x = 0.0f;
float velocity_y = 0.0f;

float acceleration_x = 0.0f;
float acceleration_y = 0.0f;

float throttle = 0.0f;

// Landing platform
const float PAD_LEFT = 650.0f;
const float PAD_RIGHT = 770.0f;
const float PAD_TOP = 465.0f;

// Game states
typedef enum
{
    FLYING,
    PAUSED,
    LANDED,
    CRASHED
} GameState;

GameState game_state = FLYING;


// Reset all game variables
void ResetGame(void)
{
    rocket_x = 300.0f;
    rocket_y = 200.0f;

    rocket_angle = 0.0f;

    velocity_x = 0.0f;
    velocity_y = 0.0f;

    acceleration_x = 0.0f;
    acceleration_y = 0.0f;

    throttle = 0.0f;

    game_state = FLYING;
}


// Update rocket physics
void UpdatePhysics(float dt)
{
    const float gravity = 60.0f;
    const float max_thrust = 120.0f;

    if (IsKeyDown(KEY_W))
        throttle += dt;

    if (IsKeyDown(KEY_S))
        throttle -= dt;

    if (throttle > 1.0f)
        throttle = 1.0f;

    if (throttle < 0.0f)
        throttle = 0.0f;

    float angle = rocket_angle * DEG2RAD;
    float thrust = throttle * max_thrust;

    acceleration_x = thrust * sinf(angle);
    acceleration_y = gravity - thrust * cosf(angle);

    velocity_x += acceleration_x * dt;
    velocity_y += acceleration_y * dt;

    rocket_x += velocity_x * dt;
    rocket_y += velocity_y * dt;
}


// Calculate all four landing-gear endpoints
void GetFootEndpoints(
    float x,
    float y,
    float angle,
    Vector2 feet[4]
)
{
    Vector2 center = {x, y - 5.0f};

    feet[0] = RotatePoint(
        (Vector2){-35, 40}, center, angle
    );

    feet[1] = RotatePoint(
        (Vector2){-25, 40}, center, angle
    );

    feet[2] = RotatePoint(
        (Vector2){25, 40}, center, angle
    );

    feet[3] = RotatePoint(
        (Vector2){35, 40}, center, angle
    );
}


// Calculate terrain height at a given horizontal position
float GetTerrainHeight(float x)
{
    const Vector2 terrain[] = {
        {0, 480},
        {200, 450},
        {400, 490},
        {600, 470},
        {800, 470},
        {1000, 500}
    };

    // Green landing platform
    if (x >= PAD_LEFT && x <= PAD_RIGHT)
        return PAD_TOP;

    // Find the terrain segment containing x
    for (int i = 0; i < 5; i++)
    {
        if (x >= terrain[i].x && x <= terrain[i + 1].x)
        {
            float x1 = terrain[i].x;
            float y1 = terrain[i].y;

            float x2 = terrain[i + 1].x;
            float y2 = terrain[i + 1].y;

            float t = (x - x1) / (x2 - x1);

            return y1 + t * (y2 - y1);
        }
    }

    return SCREEN_HEIGHT;
}


// Keep rocket inside horizontal and upper screen boundaries
void CheckScreenBounds(void)
{
    const float margin_x = 40.0f;
    const float margin_y = 45.0f;

    if (rocket_x < margin_x)
    {
        rocket_x = margin_x;
        velocity_x = 0.0f;
    }

    if (rocket_x > SCREEN_WIDTH - margin_x)
    {
        rocket_x = SCREEN_WIDTH - margin_x;
        velocity_x = 0.0f;
    }

    if (rocket_y < margin_y)
    {
        rocket_y = margin_y;
        velocity_y = 0.0f;
    }
}


// Check terrain and landing platform collisions
void CheckLanding(
    float previous_x,
    float previous_y,
    float previous_angle
)
{
    Vector2 feet[4];

    GetFootEndpoints(
        rocket_x,
        rocket_y,
        rocket_angle,
        feet
    );

    bool collision = false;
    bool all_feet_on_pad = true;

    // Check all four landing-gear endpoints
    for (int i = 0; i < 4; i++)
    {
        float ground_y = GetTerrainHeight(feet[i].x);

        // Any endpoint at or below the terrain is a collision
        if (feet[i].y >= ground_y)
        {
            collision = true;
        }

        // Every endpoint must be within the landing platform
        if (feet[i].x < PAD_LEFT + 5.0f ||
            feet[i].x > PAD_RIGHT - 5.0f)
        {
            all_feet_on_pad = false;
        }
    }

    // No contact detected
    if (!collision)
        return;

    // Calculate landing angle
    float normalized_angle =
        fabsf(remainderf(rocket_angle, 360.0f));

    // Landing requirements
    bool safe_angle =
        normalized_angle <= 10.0f;

    bool safe_vertical_speed =
        velocity_y <= 80.0f;

    bool safe_horizontal_speed =
        fabsf(velocity_x) <= 50.0f;

    // Successful landing
    if (all_feet_on_pad &&
        safe_angle &&
        safe_vertical_speed &&
        safe_horizontal_speed)
    {
        // Find the lowest landing-gear endpoint
        float lowest_foot = feet[0].y;

        for (int i = 1; i < 4; i++)
        {
            if (feet[i].y > lowest_foot)
            {
                lowest_foot = feet[i].y;
            }
        }

        // Position the landing gear on top of the platform
        rocket_y -= lowest_foot - PAD_TOP;

        velocity_x = 0.0f;
        velocity_y = 0.0f;

        acceleration_x = 0.0f;
        acceleration_y = 0.0f;

        game_state = LANDED;
    }
    else
    {
        // Restore the last safe rocket position
        rocket_x = previous_x;
        rocket_y = previous_y;
        rocket_angle = previous_angle;

        velocity_x = 0.0f;
        velocity_y = 0.0f;

        acceleration_x = 0.0f;
        acceleration_y = 0.0f;

        game_state = CRASHED;
    }
}


// Main game loop
int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Lunar Lander");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        // Restart
        if (IsKeyPressed(KEY_R))
        {
            ResetGame();
        }

        // Pause and resume
        if (IsKeyPressed(KEY_P))
        {
            if (game_state == FLYING)
            {
                game_state = PAUSED;
            }
            else if (game_state == PAUSED)
            {
                game_state = FLYING;
            }
        }

        // Update only while flying
        if (game_state == FLYING)
        {
            float dt = GetFrameTime();

            // Divide frame time into smaller physics steps
            const float max_step = 1.0f / 240.0f;

            int steps = (int)ceilf(dt / max_step);

            if (steps < 1)
                steps = 1;

            float step_dt = dt / steps;

            for (int i = 0; i < steps; i++)
            {
                if (game_state != FLYING)
                    break;

                // Save previous safe position and angle
                float previous_x = rocket_x;
                float previous_y = rocket_y;
                float previous_angle = rocket_angle;

                // Update rotation
                rocket_angle = UpdateRotation(
                    rocket_angle,
                    rotation_speed,
                    step_dt
                );

                // Update physics
                UpdatePhysics(step_dt);

                // Check collisions immediately
                CheckLanding(
                    previous_x,
                    previous_y,
                    previous_angle
                );

                // Apply screen boundaries if still flying
                if (game_state == FLYING)
                {
                    CheckScreenBounds();
                }
            }
        }

        // Draw everything
        BeginDrawing();

        DrawBackground();
        DrawTerrain();
        DrawRocket();
        DrawLandingPad();

        // Physics information
        DrawText(
            TextFormat("Angle: %.1f", rocket_angle),
            20, 20, 20, YELLOW
        );

        DrawText(
            TextFormat("Vertical Speed: %.1f", velocity_y),
            20, 45, 20, YELLOW
        );

        DrawText(
            TextFormat("Horizontal Speed: %.1f", velocity_x),
            20, 70, 20, YELLOW
        );

        DrawText(
            TextFormat("Throttle: %.0f%%", throttle * 100.0f),
            20, 95, 20, YELLOW
        );

        // Controls
        DrawText("W/S: Throttle", 20, 530, 18, WHITE);
        DrawText("A/D: Rotate", 20, 550, 18, WHITE);
        DrawText("P: Pause", 200, 530, 18, WHITE);
        DrawText("R: Restart", 200, 550, 18, WHITE);

        // Game status
        if (game_state == PAUSED)
        {
            DrawText("PAUSED", 420, 250, 40, YELLOW);
            DrawText("Press P to resume", 390, 300, 20, WHITE);
        }
        else if (game_state == LANDED)
        {
            DrawText("LANDING SUCCESSFUL!", 300, 250, 35, GREEN);
            DrawText("Press R to restart", 390, 300, 20, WHITE);
        }
        else if (game_state == CRASHED)
        {
            DrawText("CRASH!", 420, 250, 45, RED);
            DrawText("Press R to restart", 390, 310, 20, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
