#include <stdio.h>
#include <stdlib.h>

#define SIZE 9

void initializeBoard(char board[]) {
    for (int i = 0; i < SIZE; i++) {
        board[i] = '1' + i;
    }
}

void printBoard(char board[]) {
    printf("\n");
    printf(" %c | %c | %c\n", board[0], board[1], board[2]);
    printf("---+---+---\n");
    printf(" %c | %c | %c\n", board[3], board[4], board[5]);
    printf("---+---+---\n");
    printf(" %c | %c | %c\n", board[6], board[7], board[8]);
    printf("\n");
}

int isValidMove(char board[], int move) {
    if (move < 1 || move > 9) {
        return 0;
    }

    int index = move - 1;

    if (board[index] == 'X' || board[index] == 'O') {
        return 0;
    }

    return 1;
}

void makeMove(char board[], int move, char player) {
    int index = move - 1;
    board[index] = player;
}

int checkWinner(char board[]) {
    int wins[8][3] = {
        {0, 1, 2},
        {3, 4, 5},
        {6, 7, 8},
        {0, 3, 6},
        {1, 4, 7},
        {2, 5, 8},
        {0, 4, 8},
        {2, 4, 6}
    };

    for (int i = 0; i < 8; i++) {
        int a = wins[i][0];
        int b = wins[i][1];
        int c = wins[i][2];

        if (board[a] == board[b] && board[b] == board[c]) {
            return 1;
        }
    }

    return 0;
}

int isTie(char board[]) {
    for (int i = 0; i < SIZE; i++) {
        if (board[i] != 'X' && board[i] != 'O') {
            return 0;
        }
    }

    return 1;
}

char switchPlayer(char currentPlayer) {
    if (currentPlayer == 'X') {
        return 'O';
    } else {
        return 'X';
    }
}

int main() {
    char board[SIZE];
    char currentPlayer = 'X';
    int move;

    initializeBoard(board);

    printf("Tic-Tac-Toe\n");
    printf("Player X vs Player O\n");

    while (1) {
        printBoard(board);

        printf("Player %c, enter a move from 1-9: ", currentPlayer);

        if (scanf("%d", &move) != 1) {
            printf("Invalid input. Please enter a number from 1-9.\n");

            while (getchar() != '\n');

            continue;
        }

        if (!isValidMove(board, move)) {
            printf("Invalid move. Try again.\n");
            continue;
        }

        makeMove(board, move, currentPlayer);

        if (checkWinner(board)) {
            printBoard(board);
            printf("Player %c wins!\n", currentPlayer);
            break;
        }

        if (isTie(board)) {
            printBoard(board);
            printf("The game is a tie!\n");
            break;
        }

        currentPlayer = switchPlayer(currentPlayer);
    }

    return 0;
}
