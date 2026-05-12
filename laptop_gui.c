#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_WIDTH 700
#define SCREEN_HEIGHT 600

#define BOARD_X 100
#define BOARD_Y 100
#define CELL_SIZE 120

#define BROKER "abdullahaazib2004.duckdns.org"

typedef struct {
    char cells[9];
    char status[256];
    char turn[32];
    char available[128];
} GuiState;

void initGuiState(GuiState *state) {
    for (int i = 0; i < 9; i++) {
        state->cells[i] = '1' + i;
    }

    strcpy(state->status, "Waiting for status...");
    strcpy(state->turn, "X");
    strcpy(state->available, "1 2 3 4 5 6 7 8 9");
}

void publishMove(int move) {
    char command[256];

    snprintf(command, sizeof(command),
             "mosquitto_pub -h %s -t tictactoe/move -m \"%d\"",
             BROKER, move);

    system(command);
}

void readTopic(const char *topic, char *buffer, int bufferSize) {
    FILE *fp;
    char command[256];

    snprintf(command, sizeof(command),
             "mosquitto_sub -h %s -t %s -C 1 -W 1",
             BROKER, topic);

    fp = popen(command, "r");

    if (fp == NULL) {
        return;
    }

    if (fgets(buffer, bufferSize, fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
    }

    pclose(fp);
}

void updateBoardFromMessage(GuiState *state, const char *message) {
    /*
       Expected board format from server:
       1|2|3 / 4|5|6 / 7|8|9
       X|O|3 / 4|X|6 / 7|8|O
    */

    int index = 0;

    for (int i = 0; message[i] != '\0' && index < 9; i++) {
        if ((message[i] >= '1' && message[i] <= '9') ||
            message[i] == 'X' ||
            message[i] == 'O') {
            state->cells[index] = message[i];
            index++;
        }
    }
}

void updateFromMQTT(GuiState *state) {
    char boardMessage[128];
    char statusMessage[256];
    char turnMessage[32];
    char availableMessage[128];

    boardMessage[0] = '\0';
    statusMessage[0] = '\0';
    turnMessage[0] = '\0';
    availableMessage[0] = '\0';

    readTopic("tictactoe/board", boardMessage, sizeof(boardMessage));
    readTopic("tictactoe/status", statusMessage, sizeof(statusMessage));
    readTopic("tictactoe/turn", turnMessage, sizeof(turnMessage));
    readTopic("tictactoe/available", availableMessage, sizeof(availableMessage));

    if (strlen(boardMessage) > 0) {
        updateBoardFromMessage(state, boardMessage);
    }

    if (strlen(statusMessage) > 0) {
        strncpy(state->status, statusMessage, sizeof(state->status) - 1);
        state->status[sizeof(state->status) - 1] = '\0';
    }

    if (strlen(turnMessage) > 0) {
        strncpy(state->turn, turnMessage, sizeof(state->turn) - 1);
        state->turn[sizeof(state->turn) - 1] = '\0';
    }

    if (strlen(availableMessage) > 0) {
        strncpy(state->available, availableMessage, sizeof(state->available) - 1);
        state->available[sizeof(state->available) - 1] = '\0';
    }
}

int getClickedCell(Vector2 mousePosition) {
    int col;
    int row;

    if (mousePosition.x < BOARD_X || mousePosition.x > BOARD_X + CELL_SIZE * 3) {
        return -1;
    }

    if (mousePosition.y < BOARD_Y || mousePosition.y > BOARD_Y + CELL_SIZE * 3) {
        return -1;
    }

    col = (mousePosition.x - BOARD_X) / CELL_SIZE;
    row = (mousePosition.y - BOARD_Y) / CELL_SIZE;

    return row * 3 + col;
}

void drawBoard(GuiState *state) {
    for (int i = 0; i <= 3; i++) {
        DrawLine(BOARD_X, BOARD_Y + i * CELL_SIZE,
                 BOARD_X + 3 * CELL_SIZE, BOARD_Y + i * CELL_SIZE,
                 BLACK);

        DrawLine(BOARD_X + i * CELL_SIZE, BOARD_Y,
                 BOARD_X + i * CELL_SIZE, BOARD_Y + 3 * CELL_SIZE,
                 BLACK);
    }

    for (int i = 0; i < 9; i++) {
        int row = i / 3;
        int col = i % 3;

        int x = BOARD_X + col * CELL_SIZE + 45;
        int y = BOARD_Y + row * CELL_SIZE + 35;

        char text[2];
        text[0] = state->cells[i];
        text[1] = '\0';

        if (state->cells[i] == 'X') {
            DrawText(text, x, y, 50, RED);
        }
        else if (state->cells[i] == 'O') {
            DrawText(text, x, y, 50, BLUE);
        }
        else {
            DrawText(text, x, y, 40, DARKGRAY);
        }
    }
}

void drawInfoPanel(GuiState *state) {
    DrawText("Tic-Tac-Toe MQTT GUI", 100, 30, 30, BLACK);

    DrawText("Click a square to send a move.", 100, 475, 20, DARKGRAY);

    DrawText("Turn:", 500, 120, 20, BLACK);
    DrawText(state->turn, 560, 120, 20, DARKBLUE);

    DrawText("Available:", 500, 170, 20, BLACK);
    DrawText(state->available, 500, 200, 18, DARKGRAY);

    DrawText("Status:", 500, 260, 20, BLACK);
    DrawText(state->status, 500, 290, 16, DARKGRAY);
}

int main(void) {
    GuiState state;
    double lastUpdateTime = 0;

    initGuiState(&state);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Tic-Tac-Toe MQTT GUI");
    
    if (!IsWindowReady()) {
        printf("Error: Raylib window failed to open.\n");
        printf("If you are running this on GCP or a terminal without a display, run it on your laptop instead.\n");
        return 1;
    }
    
    SetTargetFPS(60);

    updateFromMQTT(&state);

    while (!WindowShouldClose()) {
        if (GetTime() - lastUpdateTime > 1.0) {
            updateFromMQTT(&state);
            lastUpdateTime = GetTime();
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 mousePosition = GetMousePosition();
            int clickedCell = getClickedCell(mousePosition);

            if (clickedCell != -1) {
                int move = clickedCell + 1;

                publishMove(move);
                updateFromMQTT(&state);
            }
        }

        BeginDrawing();

        ClearBackground(RAYWHITE);

        drawBoard(&state);
        drawInfoPanel(&state);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
