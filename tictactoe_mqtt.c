#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BOARD_SIZE 9
#define PLAYER_X 'X'
#define PLAYER_O 'O'

typedef struct {
    char cells[BOARD_SIZE];
    char currentPlayer;
    int gameMode;      // 1 = Human vs Bot, 2 = Human vs Human
    int gameOver;
} TicTacToeGame;

/* ---------- Game Logic ---------- */

void initGame(TicTacToeGame *game, int mode) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        game->cells[i] = '1' + i;
    }

    game->currentPlayer = PLAYER_X;
    game->gameMode = mode;
    game->gameOver = 0;
}

void printBoard(TicTacToeGame *game) {
    printf("\n");
    printf(" %c | %c | %c\n", game->cells[0], game->cells[1], game->cells[2]);
    printf("---+---+---\n");
    printf(" %c | %c | %c\n", game->cells[3], game->cells[4], game->cells[5]);
    printf("---+---+---\n");
    printf(" %c | %c | %c\n", game->cells[6], game->cells[7], game->cells[8]);
    printf("\n");
}

int isValidMove(TicTacToeGame *game, int move) {
    if (move < 1 || move > 9) {
        return 0;
    }

    int index = move - 1;

    if (game->cells[index] == PLAYER_X || game->cells[index] == PLAYER_O) {
        return 0;
    }

    return 1;
}

void makeMove(TicTacToeGame *game, int move) {
    int index = move - 1;
    game->cells[index] = game->currentPlayer;
}

int checkWinner(TicTacToeGame *game) {
    // Check rows
    for (int row = 0; row < 3; row++) {
        int start = row * 3;

        if (game->cells[start] == game->cells[start + 1] &&
            game->cells[start + 1] == game->cells[start + 2]) {
            return 1;
        }
    }

    // Check columns
    for (int col = 0; col < 3; col++) {
        if (game->cells[col] == game->cells[col + 3] &&
            game->cells[col + 3] == game->cells[col + 6]) {
            return 1;
        }
    }

    // Check diagonals
    if (game->cells[0] == game->cells[4] &&
        game->cells[4] == game->cells[8]) {
        return 1;
    }

    if (game->cells[2] == game->cells[4] &&
        game->cells[4] == game->cells[6]) {
        return 1;
    }

    return 0;
}

int checkTie(TicTacToeGame *game) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        if (game->cells[i] != PLAYER_X && game->cells[i] != PLAYER_O) {
            return 0;
        }
    }

    return 1;
}

void switchPlayer(TicTacToeGame *game) {
    if (game->currentPlayer == PLAYER_X) {
        game->currentPlayer = PLAYER_O;
    } else {
        game->currentPlayer = PLAYER_X;
    }
}

/* ---------- MQTT Helper Functions ---------- */

void publishMessage(const char *topic, const char *message) {
    char command[512];

    snprintf(command, sizeof(command),
             "mosquitto_pub -h localhost -r -t %s -m \"%s\"",
             topic, message);

    system(command);
}

void publishStatus(const char *message) {
    publishMessage("tictactoe/status", message);
}

void publishMode(TicTacToeGame *game) {
    if (game->gameMode == 1) {
        publishMessage("tictactoe/mode", "1-player");
    } else {
        publishMessage("tictactoe/mode", "2-player");
    }
}

void publishTurn(TicTacToeGame *game) {
    char message[2];

    message[0] = game->currentPlayer;
    message[1] = '\0';

    publishMessage("tictactoe/turn", message);
}

void publishBoard(TicTacToeGame *game) {
    char message[128];

    snprintf(message, sizeof(message),
             "%c|%c|%c / %c|%c|%c / %c|%c|%c",
             game->cells[0], game->cells[1], game->cells[2],
             game->cells[3], game->cells[4], game->cells[5],
             game->cells[6], game->cells[7], game->cells[8]);

    publishMessage("tictactoe/board", message);
}

void publishAvailableMoves(TicTacToeGame *game) {
    char message[128] = "";
    char temp[8];
    int foundMove = 0;

    for (int i = 0; i < BOARD_SIZE; i++) {
        if (game->cells[i] != PLAYER_X && game->cells[i] != PLAYER_O) {
            snprintf(temp, sizeof(temp), "%d ", i + 1);
            strcat(message, temp);
            foundMove = 1;
        }
    }

    if (foundMove) {
        publishMessage("tictactoe/available", message);
    } else {
        publishMessage("tictactoe/available", "NONE");
    }
}

void publishGameState(TicTacToeGame *game) {
    publishMode(game);
    publishBoard(game);
    publishTurn(game);
    publishAvailableMoves(game);
}

int getMoveFromMQTT() {
    FILE *fp;
    char buffer[32];

    printf("Waiting for move on topic tictactoe/move...\n");

    fp = popen("mosquitto_sub -h localhost -t tictactoe/move -C 1", "r");

    if (fp == NULL) {
        printf("Error: could not run mosquitto_sub.\n");
        return -1;
    }

    if (fgets(buffer, sizeof(buffer), fp) == NULL) {
        printf("Error: could not read MQTT message.\n");
        pclose(fp);
        return -1;
    }

    pclose(fp);

    return atoi(buffer);
}

/* ---------- Game Server Flow ---------- */

void publishStartMessage(TicTacToeGame *game) {
    if (game->gameMode == 1) {
        publishStatus("Game started in 1-player mode. Human is X. Bot is O.");
    } else {
        publishStatus("Game started in 2-player mode. Player X turn.");
    }

    publishGameState(game);
}

void publishTurnMessage(TicTacToeGame *game) {
    char message[256];

    if (game->gameMode == 1) {
        if (game->currentPlayer == PLAYER_X) {
            snprintf(message, sizeof(message),
                     "Player X turn. Human sends move 1-9 to tictactoe/move.");
        } else {
            snprintf(message, sizeof(message),
                     "Player O turn. Bash bot should send move to tictactoe/move.");
        }
    } else {
        snprintf(message, sizeof(message),
                 "Player %c turn. Send move 1-9 to tictactoe/move.",
                 game->currentPlayer);
    }

    publishStatus(message);
}

void handleMove(TicTacToeGame *game, int move) {
    char message[256];

    if (!isValidMove(game, move)) {
        printf("Invalid move received: %d\n", move);
        publishStatus("Invalid move. Try again.");
        publishGameState(game);
        return;
    }

    makeMove(game, move);

    snprintf(message, sizeof(message),
             "Player %c moved to %d.",
             game->currentPlayer, move);

    printf("%s\n", message);
    publishStatus(message);
    publishBoard(game);
    publishAvailableMoves(game);

    if (checkWinner(game)) {
        printBoard(game);

        snprintf(message, sizeof(message),
                 "Player %c wins!",
                 game->currentPlayer);

        printf("%s\n", message);
        publishStatus(message);
        publishGameState(game);

        game->gameOver = 1;
        return;
    }

    if (checkTie(game)) {
        printBoard(game);

        printf("The game is a tie!\n");
        publishStatus("The game is a tie!");
        publishGameState(game);

        game->gameOver = 1;
        return;
    }

	switchPlayer(game);
	
    if (!game->gameOver) {
    	publishGameState(game);
    }
}

int getGameModeFromArgs(int argc, char *argv[]) {
    int mode;

    if (argc != 2) {
        printf("Usage: %s <mode>\n", argv[0]);
        printf("Mode 1 = 1-player mode: Human X vs Bash Bot O\n");
        printf("Mode 2 = 2-player mode: Human X vs Human O\n");
        exit(1);
    }

    mode = atoi(argv[1]);

    if (mode != 1 && mode != 2) {
        printf("Invalid mode.\n");
        printf("Use 1 for 1-player mode or 2 for 2-player mode.\n");
        exit(1);
    }

    return mode;
}

int main(int argc, char *argv[]) {
    TicTacToeGame game;
    int mode;
    int move;

    mode = getGameModeFromArgs(argc, argv);

    initGame(&game, mode);

    printf("MQTT Tic-Tac-Toe Server\n");

    if (game.gameMode == 1) {
        printf("Mode: 1-player Human vs Bot [O]\n");
    } else {
        printf("Mode: 2-player Human vs Human\n");
    }

    publishStartMessage(&game);

    while (!game.gameOver) {
        printBoard(&game);
        publishTurnMessage(&game);

        move = getMoveFromMQTT();

        handleMove(&game, move);
    }

    publishStatus("Game over. Restart server to play again.");

    return 0;
}
