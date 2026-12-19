#include <raylib.h>
#include <string.h>

#define SQUARE_SIZE 23

#define ROW_COUNT 20
#define COLUMN_COUNT 14

typedef struct Vec2 {
    int r;
    int c;
} Vec2;

typedef struct Piece {
    // Position of top-left corner; used to determine the positions of other squares
    // of the matrix
    Vec2 position; 
    int type;
    int data[3][3];
} Piece;

static const int pieces[8][3][3] = {
    { // I
        {0, 0, 0},
        {1, 1, 1},
        {0, 0, 0}
    },
    { // O
        {1, 1, 0},
        {1, 1, 0},
        {0, 0, 0}
    },
    { // T
        {0, 1, 0},
        {1, 1, 1},
        {0, 0, 0}
    },
    { // L
        {0, 0, 1},
        {1, 1, 1},
        {0, 0, 0}
    },
    { // J
        {1, 0, 0},
        {1, 1, 1},
        {0, 0, 0}
    },
    { // S
        {0, 1, 1},
        {1, 1, 0},
        {0, 0, 0},
    },
    { // Z
        {1, 1, 0},
        {0, 1, 1},
        {0, 0, 0}
    },
    { // |..
        {0, 1, 0},
        {1, 1, 0},
        {0, 0, 0}
    }
};

static Color pieceColor[] = {
    (Color) {255, 13,  114, 255},
    (Color) {13,  194, 255, 255},
    (Color) {13,  255, 114, 255},
    (Color) {245, 56,  255, 255},
    (Color) {255, 142, 13,  255},
    (Color) {255, 225, 56,  255},
    (Color) {56,  119, 255, 255},
    MAROON
};

static Color ghostPieceColor[] = {
    (Color) {255, 13,  114, 70},
    (Color) {13,  194, 255, 70},
    (Color) {13,  255, 114, 70},
    (Color) {245, 56,  255, 70},
    (Color) {255, 142, 13,  70},
    (Color) {255, 225, 56,  70},
    (Color) {56,  119, 255, 70},
    (Color) {190, 33,  55,  70}
};

static const int SCREEN_WIDTH = 800;
static const int SCREEN_HEIGHT = 500;

static bool gameOver;
static bool paused;

static int linesCleared; // Score

static int gridTopLeftX;
static int gridTopLeftY;
static int gridBottomRightX;
static int gridBottomRightY;

static int incomingPieceType;

static float settledStateTimer;
static float gravityTimer;

static Piece currentPiece;
static Piece ghostPiece;

static int grid[ROW_COUNT][COLUMN_COUNT]; // Holds the `pieceType` of each square in grid
static int squareCounter[ROW_COUNT]; // Holds the number of `square` in each line;
                                     // Used to quickly locate filled lines

// ------------------------
// Helper Functions
// -----------------------

void MatrixRotateLeft(int matrix[3][3]) {
    int f = matrix[0][0];
    matrix[0][0] = matrix[0][2];
    matrix[0][2] = matrix[2][2];
    matrix[2][2] = matrix[2][0];
    matrix[2][0] = f;

    f = matrix[0][1];
    matrix[0][1] = matrix[1][2];
    matrix[1][2] = matrix[2][1];
    matrix[2][1] = matrix[1][0];
    matrix[1][0] = f;
}

void MatrixRotateRight(int matrix[3][3]) {
    int f = matrix[0][0];
    matrix[0][0] = matrix[2][0];
    matrix[2][0] = matrix[2][2];
    matrix[2][2] = matrix[0][2];
    matrix[0][2] = f;

    f = matrix[0][1];
    matrix[0][1] = matrix[1][0];
    matrix[1][0] = matrix[2][1];
    matrix[2][1] = matrix[1][2];
    matrix[1][2] = f;
}

bool IsPiecePlacable(int deltaR, int deltaC) {
    for (int i = 0; i < 3; i++) {
        int r = currentPiece.position.r + i + deltaR;

        for (int j = 0; j < 3; j++) {
            if (currentPiece.data[i][j] == 0)
                continue;

            int c = currentPiece.position.c + j + deltaC;
            
            if (r < 0 || c < 0 || r >= ROW_COUNT || c >= COLUMN_COUNT || grid[r][c] != -1)
                return false;
        }
    }
    return true;
}

void UpdateGhostPiece() {
    Vec2 pos = currentPiece.position;
    ghostPiece = currentPiece;

    while (IsPiecePlacable(1, 0)) {
        currentPiece.position.r++;
    }

    ghostPiece.position = currentPiece.position;
    currentPiece.position = pos;
}

void CreatePiece() {
    int type = incomingPieceType;;
    if (type == -1) {
        type = GetRandomValue(0, 7);
    }

    currentPiece.position = (Vec2) {0, 6}; // Hardcoded
    currentPiece.type = type;
    memcpy(currentPiece.data, pieces[type], sizeof(int) * 9);

    UpdateGhostPiece();

    incomingPieceType = GetRandomValue(0, 7);
}

void MergeIntoGrid() { // Permanently add `currentPiece` to grid
    for (int i = 0; i < 3; i++) {
        int r = currentPiece.position.r + i;

        for (int j = 0; j < 3; j++) {
            if (currentPiece.data[i][j] == 0)
                continue;

            int c = currentPiece.position.c + j;
            grid[r][c] = currentPiece.type;
            squareCounter[r]++;
        }
    }
}

void ClearLines() {
    for (int i = ROW_COUNT - 1; i >= 0; i--) {
        if (squareCounter[i] == COLUMN_COUNT) { // We can delete this line
            squareCounter[i] = 0;
            linesCleared++;

            for (int j = 0; j < COLUMN_COUNT; j++) {
                grid[i][j] = -1;
            }
        } else if (squareCounter[i] != 0) {
            int k = i;

            // Find the line, where current line will descend
            while (k + 1 < ROW_COUNT && squareCounter[k + 1] == 0) {
                k++;
            }

            if (k == i) // No empty-line found
                continue;

            for (int j = 0; j < COLUMN_COUNT; j++) {
                grid[k][j] = grid[i][j];
                grid[i][j] = -1;
            }

            squareCounter[k] = squareCounter[i];
            squareCounter[i] = 0;
        }
    }
}

// ----------------------
// Game Functions
// ----------------------

void InitGame() {
    gameOver = false;
    paused = false;

    linesCleared = 0;

    gridTopLeftX = (SCREEN_WIDTH - (COLUMN_COUNT * SQUARE_SIZE)) / 2;
    gridTopLeftY = 20; // Hardcoded

    gridBottomRightX = gridTopLeftX + COLUMN_COUNT * SQUARE_SIZE;
    gridBottomRightY = gridTopLeftY + ROW_COUNT * SQUARE_SIZE;

    settledStateTimer = 0.0;
    gravityTimer = 0.0;

    memset(grid, -1, sizeof(grid));
    memset(squareCounter, 0, sizeof(squareCounter));

    incomingPieceType = -1;
    CreatePiece();
}

void PlaceCurrentPiece() {
    MergeIntoGrid();
    ClearLines();
    CreatePiece();

    if (!IsPiecePlacable(0, 0)) {
        gameOver = true;
        return;
    }

    settledStateTimer = 0.0;
    gravityTimer = 0.0;
}

void UpdateGame() {
    if (gameOver) {
        if (IsKeyPressed(KEY_ENTER))
            InitGame();
        return;
    }

    if (IsKeyPressed('P'))
        paused = !paused;

    if (paused)
        return;

    /*
    settledState:
    `currentPiece` cannot go any further down, but we might
    be able to move it to the left or right.
    */

    if (settledStateTimer >= 1/*second*/) {
        PlaceCurrentPiece();
    } else {
        switch (GetKeyPressed()) {
            case KEY_LEFT:
                if (IsPiecePlacable(0, -1)) {
                    currentPiece.position.c--;
                    UpdateGhostPiece();
                }
                break;

            case KEY_RIGHT:
                if (IsPiecePlacable(0, 1)) {
                    currentPiece.position.c++;
                    UpdateGhostPiece();
                }
                break;

            case KEY_UP:
                if (currentPiece.type != 1) { // We won't rotate O
                    MatrixRotateLeft(currentPiece.data);

                    if (!IsPiecePlacable(0, 0)) { // Not rotatable
                        MatrixRotateRight(currentPiece.data);
                    } else {
                        UpdateGhostPiece();
                    }
                }
                break;

            case KEY_DOWN:
                if (IsPiecePlacable(1, 0)) {
                    currentPiece.position.r++;
                }
                break;

            case KEY_SPACE: // Hard Drop
                currentPiece = ghostPiece;
                PlaceCurrentPiece();
                return;
        }

        if (gravityTimer >= 0.5) {
            if (IsPiecePlacable(1, 0))
                currentPiece.position.r++;

            gravityTimer = 0.0;
        }

        if (IsPiecePlacable(1, 0)) {
            settledStateTimer = 0.0;
        } else {
            settledStateTimer += GetFrameTime();
        }
    }

    gravityTimer += GetFrameTime();
}

static inline void DrawRect(int r, int c, Color color) {
    DrawRectangle(
        gridTopLeftX + c * SQUARE_SIZE,
        gridTopLeftY + r * SQUARE_SIZE,
        SQUARE_SIZE,
        SQUARE_SIZE,
        color
    );
}

void DrawGame() {
    ClearBackground(RAYWHITE);

    if (gameOver) {
        const char *text = "Press [ENTER] to play again";
        DrawText(text, (GetScreenWidth() - MeasureText(text, 35)) / 2, (GetScreenHeight() - 35) / 2, 35, GRAY);  // Hardcoded 
        return;
    }

    DrawText(
        "Controls:\n"
        "[LEFT] [RIGHT] : Move\n"
        "[UP] : Rotate\n"
        "[DOWN] : Drop\n"
        "[SPACE] : Hard Drop\n",
        10, 10, 18, DARKGRAY
    );

    // Draw ghostPiece
    for (int i = 0; i < 3; i++) {
        int r = ghostPiece.position.r + i;

        for (int j = 0; j < 3; j++) {
            if (!ghostPiece.data[i][j])
                continue;

            int c = ghostPiece.position.c + j;
            DrawRect(r, c, ghostPieceColor[ghostPiece.type]);
        }
    }

    // Draw currentPiece
    for (int i = 0; i < 3; i++) {
        int r = currentPiece.position.r + i;

        for (int j = 0; j < 3; j++) {
            if (!currentPiece.data[i][j])
                continue;

            int c = currentPiece.position.c + j;
            DrawRect(r, c, pieceColor[currentPiece.type]);
        }
    }

    // Draw rest of the grid
    for (int i = 0; i < ROW_COUNT; i++) {
        for (int j = 0; j < COLUMN_COUNT; j++) {
            if (grid[i][j] != -1) {
                DrawRect(i, j, pieceColor[grid[i][j]]);
            }
        }
    }

    // Draw horizontal lines
    for (int i = 0; i <= ROW_COUNT; i++) {
        int y = gridTopLeftY + i * SQUARE_SIZE;
        DrawLineV(
            (Vector2) { gridTopLeftX, y },
            (Vector2) { gridBottomRightX, y },
            BLACK
        );
    }

    // Draw vertical lines
    for (int i = 0; i <= COLUMN_COUNT; i++) {
        int x = gridTopLeftX + i * SQUARE_SIZE;
        DrawLineV(
            (Vector2) { x, gridTopLeftY },
            (Vector2) { x, gridBottomRightY },
            BLACK
        );
    }

    int tx = gridBottomRightX + 30; // Hardcoded
    int ty = gridTopLeftY + 30; // Hardcoded

    DrawText("Next:", tx, ty, 20, DARKGRAY);
    ty += 30; // Hardcoded

    // Draw incoming piece
    for (int i = 0; i < 3; i++) {
        int y = ty + i * SQUARE_SIZE;

        for (int j = 0; j < 3; j++) {
            int x = tx + j * SQUARE_SIZE;

            if (pieces[incomingPieceType][i][j] != 0) {
                DrawRectangle(x, y, SQUARE_SIZE, SQUARE_SIZE, pieceColor[incomingPieceType]);
            }
        }
    }

    // Draw black-bordered squares
    for (int i = 0; i < 3; i++) {
        int y = ty + i * SQUARE_SIZE;

        for (int j = 0; j < 3; j++) {
            int x = tx + j * SQUARE_SIZE;

            DrawRectangleLines(x, y, SQUARE_SIZE, SQUARE_SIZE, BLACK);
        }
    }

    ty += 3 * SQUARE_SIZE + 5; // Hardcoded

    DrawText(TextFormat("Lines: %03i", linesCleared), tx, ty, 15, DARKGRAY);

    if (paused) {
        const char *text = "Game Paused (Press [P] to start).";
        DrawText(text, (GetScreenWidth() - MeasureText(text, 30)) / 2, (GetScreenHeight() - 30) / 2, 30, DARKGRAY);
    }
}

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Tetris");
    SetTargetFPS(60);

    InitGame();

    while (!WindowShouldClose()) {
        UpdateGame();
        BeginDrawing();
        DrawGame();
        EndDrawing();
    }

    CloseWindow();

    return 0;
}