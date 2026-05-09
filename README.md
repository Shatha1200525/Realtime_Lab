ESP32 XO Game with Blynk and FreeRTOS

 Project Overview
This project is a real-time embedded systems implementation of a Tic-Tac-Toe (XO) game using ESP32 , it integrates IoT functionality through the Blynk platform,
real-time multitasking using FreeRTOS, and hardware interaction using an LCD display. 
The system simulates a two-player game with synchronization mechanisms and task-based execution.

System Architecture
The system is built on ESP32 and uses FreeRTOS to manage multiple concurrent tasks:
- Player X Task
- Player O Task
- Game Coordinator Task
- Blynk Communication Task
- Display Task (LCD)

Each task operates independently and communicates through queues and semaphores to ensure safe and synchronized execution.

Hardware Components
- ESP32 Development Board
- 16x2 LCD Display with I2C module
- WiFi connection
- Blynk IoT platform (mobile application)

 Software Components
- Arduino framework (C++)
- FreeRTOS (task scheduling, synchronization)
- Blynk library (IoT communication)
- LiquidCrystal_I2C library (LCD control)

 Game Logic
- The game is played on a 3x3 board.
- Two players (X and O) take turns selecting cells.
- Each move is validated before being applied.
- The system checks for win conditions after every move:
  - Row match
  - Column match
  - Diagonal match
- If all cells are filled without a winner, the game ends in a draw.

 Blynk Integration
The Blynk platform is used to:
- Send player input through virtual pins (V0–V8)
- Control game actions remotely from a mobile application
- Set rollback configuration using a dropdown menu (VP_ROLLBACK)
- Display system messages (VP_MESSAGE)

Each button in the Blynk app corresponds to a cell in the 3x3 board.

FreeRTOS Task Design
The system uses multitasking:
- Player Tasks: Handle input from Blynk and validate moves
- Game Coordinator Task: Applies moves, checks win/draw conditions, and manages game state
- Display Task: Updates LCD with current game status
- Blynk Task: Maintains connection with IoT platform

Synchronization is achieved using:
- Semaphores for player coordination
- Mutexes for shared resources (board, input handling)
- Queues for move transmission

 Rollback Feature
The system includes a rollback mechanism:
- In case of a draw, the system can revert a selected number of moves (2, 4, or 6)
- The user selects rollback value via Blynk interface
- The game state is reconstructed based on move history

 LCD Display Output
The LCD shows:
- Current player turn
- Score of Player X and Player O
- Number of moves played
- Game state (win or draw)

 Key Features
- Real-time multitasking using FreeRTOS
- IoT control using Blynk mobile application
- Hardware-based display using LCD
- Synchronization using semaphores and mutexes
- Rollback mechanism for draw situations
- Fully interactive two-player game

