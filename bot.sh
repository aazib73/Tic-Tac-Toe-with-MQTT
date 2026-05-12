#!/bin/bash

BROKER="localhost"
TURN_TOPIC="tictactoe/turn"
AVAILABLE_TOPIC="tictactoe/available"
MOVE_TOPIC="tictactoe/move"

last_turn=""

echo "Bot started."

while true
do
    turn=$(mosquitto_sub -h "$BROKER" -t "$TURN_TOPIC" -C 1)

    if [ "$turn" = "$last_turn" ]; then
        continue
    fi

    last_turn="$turn"

    echo "Current turn: $turn"

    if [ "$turn" != "O" ]; then
        echo "Player's turn."
        continue
    fi

    echo "Bot's turn."

    available=$(mosquitto_sub -h "$BROKER" -t "$AVAILABLE_TOPIC" -C 1)

    echo "Available moves: $available"

    if [ "$available" = "NONE" ]; then
        echo "No moves left."
        exit 0
    fi

    move=$(echo "$available" | tr ' ' '\n' | grep -E '^[1-9]$' | shuf -n 1)

    if [ -z "$move" ]; then
        echo "No valid move found."
        continue
    fi

    echo "Bot chooses: $move"

    sleep 1

    mosquitto_pub -h "$BROKER" -t "$MOVE_TOPIC" -m "$move"
done
