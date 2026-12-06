#include <raylib.h>
#include <string.h>

#define SQUARE_SIZE 31

typedef struct Padding {
    int top;
    int bottom;
    int left;
    int right;
} Padding;

typedef struct Vec2 {
    int r;
    int c;
} Vec2;

typedef enum Direction {
    LEFT,
    RIGHT,
    UP,
    DOWN
} Direction;

enum {
    EMPTY,
    FILLED
};

typedef struct Food {
    Vec2 position;
    bool active;
} Food;

typedef struct Snake {
    Vec2 body[256];
    int length;
} Snake;

static const int SCREEN_WIDTH = 700;
static const int SCREEN_HEIGHT = 500;

static bool gameOver;
static bool paused;

static bool moveAllowed;
static int score;
static int frameCounter;

static Snake snake;
static Direction direction;
static Food food;

static int row;
static int column;
static Padding gridPadding;

bool grid[256][256];

void InitGame() {
    gameOver = false;
    paused = false;

    moveAllowed = false;
    score = 0;
    frameCounter = 0;

    snake.body[0] = (Vec2) {0, 0};
    snake.length = 1;
    direction = RIGHT; // initial direction
    food.active = false;

    // -------------------------------------------
    // 10 + HeightOf('Score') + 10 = 40 (Assuming)
    // -------------------------------------------

    int offset = SCREEN_WIDTH % SQUARE_SIZE;
    gridPadding.left   = offset / 2;
    gridPadding.right  = offset / 2;
    gridPadding.top    = 40; // Hardcoded
    gridPadding.bottom = (SCREEN_HEIGHT - 40) % SQUARE_SIZE;

    row    = (SCREEN_HEIGHT - 40) / SQUARE_SIZE;
    column = SCREEN_WIDTH / SQUARE_SIZE;

    memset(grid, 0, sizeof(grid));
    grid[0][0] = FILLED;
}

void UpdateGame() {
    if (gameOver) {
        if (IsKeyPressed(KEY_ENTER))
            InitGame();
        return;
    }

    if (IsKeyPressed('P')) {
        paused = !paused;
    }

    if (paused) {
        return;
    }

    if (moveAllowed) {
        // We can move only perpendicular
        if (direction == UP || direction == DOWN) {
            if (IsKeyPressed(KEY_LEFT)) {
                direction = LEFT;
                moveAllowed = false;
            } else if (IsKeyPressed(KEY_RIGHT)) {
                direction = RIGHT;
                moveAllowed = false;
            }
        } else if (direction == LEFT || direction == RIGHT) {
            if (IsKeyPressed(KEY_UP)) {
                direction = UP;
                moveAllowed = false;
            } else if (IsKeyPressed(KEY_DOWN)) {
                direction = DOWN;
                moveAllowed = false;
            }
        }
    }

    Vec2 *head = &snake.body[0];
    Vec2 tail = snake.body[snake.length - 1];

    // Move snake forward
    if (frameCounter % 20 == 0) { // approximately 333.34 millisecond
        grid[tail.r][tail.c] = EMPTY;
        moveAllowed = true;

        for (int i = snake.length - 1; i > 0; i--) {
            snake.body[i] = snake.body[i - 1];
        }

        switch (direction) {
            case LEFT:
                head->c--;
                break;
            case RIGHT:
                head->c++;
                break;
            case UP:
                head->r--;
                break;
            case DOWN:
                head->r++;
                break;
        }

        // Wall collision
        if (head->r < 0 || head->c < 0 || head->r >= row || head->c >= column) {
            gameOver = true;
            return;
        }

        // Self collision, O(1)
        if (grid[head->r][head->c] == FILLED) {
            gameOver = true;
            return;
        }
        grid[head->r][head->c] = FILLED;
    }

    // Generate food
    if (!food.active) {
        int remSquares = (row * column) - snake.length;
        if (remSquares == 0) {
            gameOver = true;
            return;
        }

        food.active = true;
        
        while (true) {
            int r = GetRandomValue(0, row - 1);
            int c = GetRandomValue(0, column - 1);
            if (grid[r][c] == EMPTY) {
                food.position = (Vec2) {r, c};
                break;
            }
        }
    }

    // Ate food?
    if (head->r == food.position.r && head->c == food.position.c) {
        food.active = false;
        grid[tail.r][tail.c] = FILLED;
        snake.body[snake.length] = tail;
        snake.length++;
        score++;
    }

    frameCounter++;
}

void DrawRect(int r, int c, Color color) {
    DrawRectangleV(
        (Vector2) { gridPadding.left + c * SQUARE_SIZE, gridPadding.top + r * SQUARE_SIZE },
        (Vector2) { SQUARE_SIZE, SQUARE_SIZE },
        color
    );
}

void DrawGame() {
    BeginDrawing();
    ClearBackground(RAYWHITE);

    if (gameOver) {
        const char *text = "Press [ENTER] to play again";
        DrawText(text, (GetScreenWidth() - MeasureText(text, 35)) / 2, (GetScreenHeight() - 35) / 2, 35, GRAY);  // Hardcoded 
        EndDrawing();
        return;
    }

    const char *score_text = TextFormat("Score: %03i", score);
    int tw = MeasureText(score_text, 20);
    DrawText(score_text, SCREEN_WIDTH - (tw + 10), 10, 20, GRAY); // Hardcoded padding
    
    // Draw horizontal lines
    for (int i = 0; i <= row; i++) {
        int start_x = gridPadding.left;
        int start_y = gridPadding.top + i * SQUARE_SIZE;

        int end_x = SCREEN_WIDTH - gridPadding.right;
        int end_y = start_y;

        DrawLineV((Vector2) { start_x, start_y }, (Vector2) { end_x, end_y }, GRAY);
    }

    // Draw vertical lines
    for (int i = 0; i <= column; i++) {
        int start_x = gridPadding.left + i * SQUARE_SIZE;
        int start_y = gridPadding.top;

        int end_x = start_x;
        int end_y = SCREEN_HEIGHT - gridPadding.bottom;

        DrawLineV((Vector2) { start_x, start_y }, (Vector2) { end_x, end_y }, GRAY);
    }

    // Draw head first
    DrawRect(snake.body[0].r, snake.body[0].c, DARKGREEN);

    // Draw rest of the body
    for (int i = 1; i < snake.length; i++) {
        DrawRect(snake.body[i].r, snake.body[i].c, GREEN);
    }

    if (food.active) {
        DrawRect(food.position.r, food.position.c, ORANGE);
    }

    if (paused) {
        const char *text = "Game Paused (Press [P] to start).";
        DrawText(text, (GetScreenWidth() - MeasureText(text, 30)) / 2, (GetScreenHeight() - 30) / 2, 30, GRAY);
    }

    EndDrawing();
}

void UpdateDrawFrame() {
    UpdateGame();
    DrawGame();
}

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");
    InitGame();
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        UpdateDrawFrame();
    }

    CloseWindow();

    return 0;
}