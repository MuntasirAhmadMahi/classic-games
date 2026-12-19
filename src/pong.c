#include <raylib.h>
#include "float_compare.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

typedef struct Ball {
    float x; // x-coordinate of center
    float y; // y-coordinate of center
    Vector2 speed;
    Color color;
    // PLAYER1 -> The ball is resting on player-1's paddle
    // PLAYER2 -> The ball is resting on player-2's paddle
    // NONE    -> The ball is moving
    int owner; // PLAYER1, PLAYER2, NONE
} Ball;

enum {
    START,
    HELP,
    GAMEPLAY,
};

enum {
    PLAYER1,
    PLAYER2,
    NONE
};

static const int SCREEN_WIDTH  = 700;
static const int SCREEN_HEIGHT = 550;
static const int BUTTON_WIDTH  = 150;

static const int BALL_SIZE = 10;

static const int PADDLE_WIDTH  = 10;
static const int PADDLE_HEIGHT = 90;
static const int PADDLE_SPEED  = 10;

static int currentScreen; // START, HELP, GAMEPLAY

// -------Buttons-------
static bool isStartPressed;
static bool isHelpPressed;
static bool isQuitPressed;

static bool isBackPressed;
//----------------------

static bool paused;
static bool hittable; // Can any player hit the ball? Or will it go off-screen?

static Ball ball;
static Vector2 paddleLeft;
static Vector2 paddleRight;

static int player1Score;
static int player2Score;

void MoveBallToPlayer(int player)
{
    ball.color = MAROON;
    ball.owner = player;
    hittable   = true;

    if (player == PLAYER1) // Left Side
    {
        ball.x = paddleLeft.x + PADDLE_WIDTH;
        ball.y = paddleLeft.y + (PADDLE_HEIGHT - BALL_SIZE) / 2.0;
        ball.speed = (Vector2){ 1, -1 }; // Hardcoded
    }
    else
    {
        ball.x = paddleRight.x - PADDLE_WIDTH;
        ball.y = paddleRight.y + (PADDLE_HEIGHT - BALL_SIZE) / 2.0;
        ball.speed = (Vector2){ -1, 1 }; // Hardcoded
    }
}

Vector2 FindTouchingLocationWithPaddle(float ballX, float ballY, Rectangle paddle)
{
    float l = 0, r = 1;
    float nx, ny;

    while (fgreater(r - l, FLOAT_ABS_EPS) /*(r - l) > FLOAT_ABS_EPS*/)
    {
        float t = (l + r) / 2.0;
        nx = ballX + t * ball.speed.x;
        ny = ballY + t * ball.speed.y;
        
        if (CheckCollisionRecs(paddle, (Rectangle){ nx, ny, BALL_SIZE, BALL_SIZE }))
            r = t;
        else
            l = t;
    }

    return (Vector2){ nx, ny };
}

void InitGame()
{
    currentScreen = START;

    isStartPressed = false;
    isHelpPressed  = false;
    isQuitPressed  = false;

    isBackPressed = false;

    paddleLeft.x  = 5; // Hardcoded
    paddleRight.x = SCREEN_WIDTH - (PADDLE_WIDTH + 5);
}

void StartGame()
{
    currentScreen = GAMEPLAY;

    paddleLeft.y = paddleRight.y = (SCREEN_HEIGHT - PADDLE_HEIGHT) / 2.0;
    player1Score = player2Score = 0;

    // Initially, ball is in Player1's side (Left side)
    MoveBallToPlayer(PLAYER1);

    paused = false;
}

void UpdateGame()
{
    if (currentScreen == START)
    {
        if (isStartPressed)
            StartGame();
        else if (isHelpPressed)
            currentScreen = HELP;
        else if (isQuitPressed)
            exit(0);

        return;
    }

    if (currentScreen == HELP)
    {
        if (isBackPressed)
            currentScreen = START;

        return;
    }

    if (IsKeyPressed('Q')) // Quit game
    {
        currentScreen = START;
        return;
    }

    // -----------
    // Game Logic
    // -----------
    if (IsKeyPressed('P'))
        paused = !paused;

    if (paused)
        return;

    // Player 1
    if (IsKeyDown(KEY_W))
    {
        if (paddleLeft.y >= PADDLE_SPEED)
        {
            paddleLeft.y -= PADDLE_SPEED;
            if (ball.owner == PLAYER1)
                ball.y -= PADDLE_SPEED;
        }
    }
    else if (IsKeyDown(KEY_S))
    {
        if ((paddleLeft.y + PADDLE_HEIGHT + PADDLE_SPEED) <= SCREEN_HEIGHT)
        {
            paddleLeft.y += PADDLE_SPEED;
            if (ball.owner == PLAYER1)
                ball.y += PADDLE_SPEED;
        }
    }

    // Player 2
    if (IsKeyDown(KEY_UP))
    {
        if (paddleRight.y >= PADDLE_SPEED)
        {
            paddleRight.y -= PADDLE_SPEED;
            if (ball.owner == PLAYER2)
                ball.y -= PADDLE_SPEED;
        }
    }
    else if (IsKeyDown(KEY_DOWN))
    {
        if ((paddleRight.y + PADDLE_HEIGHT + PADDLE_SPEED) <= SCREEN_HEIGHT)
        {
            paddleRight.y += PADDLE_SPEED;
            if (ball.owner == PLAYER2)
                ball.y += PADDLE_SPEED;
        }
    }

    if (IsKeyPressed(KEY_SPACE))
        ball.owner = NONE; // Ball is now moving...

    if (ball.owner != NONE)
        return;

    // Coordinates before moving on this frame
    float bx = ball.x;
    float by = ball.y;

    ball.x += ball.speed.x;
    ball.y += ball.speed.y;

    if (ball.y < 0) // Top Wall
    {
        ball.y = 0;
        ball.speed.y *= -1;
    }
    else if (ball.y + BALL_SIZE > SCREEN_HEIGHT) // Bottom Wall
    {
        ball.y = SCREEN_HEIGHT - BALL_SIZE;
        ball.speed.y *= -1;
    }

    Rectangle pleft  = (Rectangle){ paddleLeft.x, paddleLeft.y, PADDLE_WIDTH, PADDLE_HEIGHT };
    Rectangle pright = (Rectangle){ paddleRight.x, paddleRight.y, PADDLE_WIDTH, PADDLE_HEIGHT };
    Rectangle brec   = (Rectangle){ ball.x, ball.y, BALL_SIZE, BALL_SIZE };

    if (hittable && CheckCollisionRecs(pleft, brec)) // Collided with Player1's paddle
    {
        Vector2 loc = FindTouchingLocationWithPaddle(bx, by, pleft);
        if (fless(loc.x, paddleLeft.x + PADDLE_WIDTH)) // Not hittable anymore
        {
            ball.color = RED;
            hittable = false;
        }
        else
        {
            ball.x = loc.x;
            ball.y = loc.y;
            ball.speed.x *= -1;
        }
    }
    else if (hittable && CheckCollisionRecs(pright, brec)) // Collided with Player2's paddle
    {
        Vector2 loc = FindTouchingLocationWithPaddle(bx, by, pright);
        if (fgreater(loc.x + BALL_SIZE, paddleRight.x)) // Not hittable anymore
        {
            ball.color = RED;
            hittable = false;
        }
        else
        {
            ball.x = loc.x;
            ball.y = loc.y;
            ball.speed.x *= -1;
        }
    }

    if (ball.x <= -BALL_SIZE) // Ball went completely out off-screen
    {
        player2Score++;
        MoveBallToPlayer(PLAYER2);
    }
    else if (ball.x > SCREEN_WIDTH) // Ball went completely out off-screen
    {
        player1Score++;
        MoveBallToPlayer(PLAYER1);
    }
}

void ResetButtonStates()
{
    isStartPressed = false;
    isHelpPressed  = false;
    isQuitPressed  = false;

    isBackPressed = false;
}

void DrawGame()
{
    ClearBackground(RAYWHITE);

    if (currentScreen == START)
    {
        int x = (SCREEN_WIDTH - BUTTON_WIDTH) / 2;
        int y = 170; // Hardcoded
        
        isStartPressed = GuiButton((Rectangle){ x, y, BUTTON_WIDTH, 30 }, "START GAME");
        y += 35;
        isHelpPressed = GuiButton((Rectangle){ x, y, BUTTON_WIDTH, 30 }, "HELP");
        y += 35;
        isQuitPressed = GuiButton((Rectangle){ x, y, BUTTON_WIDTH, 30 }, "QUIT");
        return;
    }

    if (currentScreen == HELP)
    {
        isBackPressed = GuiButton((Rectangle){ 100, 100, 100, 30 }, "#114# BACK");
        DrawText(
            "Controls:\n"
            "\n"
            "[SPACE] : Shot Ball\n"
            "\n"
            "Player 1:\n"
            "[W] [S] : Move paddle Up/Down\n"
            "\n"
            "Player 2:\n"
            "[UP] [DOWN] : Move paddle Up/Down\n"
            "\n"
            "Info:\n"
            "When playing press [Q]\n"
            "to get back to home\n",
            230, 100, 20, DARKGRAY
        );
        return;
    }

    // Draw paddles
    DrawRectangle(paddleLeft.x, paddleLeft.y, PADDLE_WIDTH, PADDLE_HEIGHT, DARKGRAY);
    DrawRectangle(paddleRight.x, paddleRight.y, PADDLE_WIDTH, PADDLE_HEIGHT, DARKGRAY);

    // Draw ball
    DrawRectangle(ball.x, ball.y, BALL_SIZE, BALL_SIZE, ball.color);

    // Draw scores
    const char *p1Score = TextFormat("%04i", player1Score);
    const char *p2Score = TextFormat("%04i", player2Score);
    DrawText(p1Score, (SCREEN_WIDTH / 2) - (MeasureText(p1Score, 30) + 30), 5, 30, DARKGRAY);
    DrawText(p2Score, (SCREEN_WIDTH / 2) + 30, 5, 30, DARKGRAY);

    // Draw dashed-line twice to make it look thick
    DrawLineDashed((Vector2){ SCREEN_WIDTH / 2.0, 0 }, (Vector2){ SCREEN_WIDTH / 2.0, SCREEN_HEIGHT }, 10, 10, DARKGRAY);
    DrawLineDashed((Vector2){ SCREEN_WIDTH / 2.0 + 1, 0 }, (Vector2){ SCREEN_WIDTH / 2.0 + 1, SCREEN_HEIGHT }, 10, 10, DARKGRAY);

    if (paused)
    {
        const char *text = "Game Paused (Press [P] to start).";
        DrawText(text, (GetScreenWidth() - MeasureText(text, 30)) / 2, (GetScreenHeight() - 30) / 2, 30, DARKGRAY);
    }
}

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Pong");
    SetTargetFPS(60);
    InitGame();

    while (!WindowShouldClose())
    {
        BeginDrawing();
        UpdateGame();
        ResetButtonStates();
        DrawGame();
        EndDrawing();
    }
}