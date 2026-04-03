#!/bin/bash

# Start the server in the background
./kvstore > /dev/null 2>&1 &
SERVER_PID=$!

# Wait briefly so the server has time to start
sleep 1

# Clear the screen
clear

# Launch the client shell
./client

# When client exits, stop the server too
kill $SERVER_PID 2>/dev/null