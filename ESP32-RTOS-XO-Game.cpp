#define BLYNK_TEMPLATE_ID "TMPL6Ej92kiQq"
#define BLYNK_TEMPLATE_NAME "XO"
#define BLYNK_AUTH_TOKEN "O1tH3cNEzCLOY9gPOIDlBi_fT8bpIbCa"

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <LiquidCrystal_I2C.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

char ssid[] = "Cilantro";
char pass[] = "150150150";

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define PLAYER_X 'X'
#define PLAYER_O 'O'
#define EMPTY_CELL '-'
#define BOARD_SIZE 3
#define MAX_MOVES 9
#define ROLLBACK_DEFAULT 2
#define VP_ROLLBACK V10
#define VP_MESSAGE V20
#define PRIORITY_BLYNK 3
#define PRIORITY_GAME 2
#define PRIORITY_PLAYER 2
#define PRIORITY_DISPLAY 1

struct Move {
  int row;
  int col;
  char player;
};

char board[BOARD_SIZE][BOARD_SIZE];
int moveCount = 0;
int rollbackCount = ROLLBACK_DEFAULT;
char currentPlayer = PLAYER_X;
int scoreX = 0;
int scoreO = 0;
bool gameActive = true;
Move moveHistory[MAX_MOVES];
int moveHistoryIndex = 0;

volatile int lastRollbackChosen = ROLLBACK_DEFAULT;
volatile bool waitForRollback = false;
volatile bool rollbackReady = false;

QueueHandle_t moveQueue;
SemaphoreHandle_t semPlayerX;
SemaphoreHandle_t semPlayerO;
SemaphoreHandle_t mutexBoard;
SemaphoreHandle_t mutexButton;

volatile int lastButtonPressed = -1;

void printBoard() {
  Serial.println("\nCurrent Board:");
  for (int i = 0; i < BOARD_SIZE; i++) {
    for (int j = 0; j < BOARD_SIZE; j++) {
      Serial.print(board[i][j]);
      if (j < BOARD_SIZE - 1) Serial.print(" | ");
    }
    Serial.println();
    if (i < BOARD_SIZE - 1) Serial.println("--+---+--");
  }
}

void printGameStatus() {
  Serial.print("Player Turn: ");
  Serial.println(currentPlayer);
  Serial.print("Moves: ");
  Serial.println(moveCount);
  Serial.print("Score X: ");
  Serial.print(scoreX);
  Serial.print(" | Score O: ");
  Serial.println(scoreO);
  Serial.println("-----------------------");
}

void resetBoard() {
  for (int i = 0; i < BOARD_SIZE; i++)
    for (int j = 0; j < BOARD_SIZE; j++)
      board[i][j] = EMPTY_CELL;
  moveCount = 0;
  moveHistoryIndex = 0;
  currentPlayer = PLAYER_X;
  gameActive = true;
  Serial.println("Board Reset!");
  printBoard();
  printGameStatus();
}

void resetButtons() {
  for (int i = 0; i < MAX_MOVES; i++) Blynk.virtualWrite(V0 + i, "");
}

void updateButtonLabel(int index, char player) {
  if (index >= 0 && index < MAX_MOVES) {
    String label = (player == EMPTY_CELL || player == ' ') ? "" : String(player);
    Blynk.virtualWrite(V0 + index, label);
  }
}

void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (gameActive) {
    lcd.printf("Turn: %c  X:%d O:%d", currentPlayer, scoreX, scoreO);
    lcd.setCursor(0, 1);
    lcd.printf("Moves: %d", moveCount);
  } else {
    lcd.setCursor(0, 1);
    lcd.printf("X:%d O:%d", scoreX, scoreO);
  }
}

bool checkWin(char player) {
  for (int i = 0; i < BOARD_SIZE; i++)
    if (board[i][0] == player && board[i][1] == player && board[i][2] == player) return true;
  for (int i = 0; i < BOARD_SIZE; i++)
    if (board[0][i] == player && board[1][i] == player && board[2][i] == player) return true;
  if (board[0][0] == player && board[1][1] == player && board[2][2] == player) return true;
  if (board[0][2] == player && board[1][1] == player && board[2][0] == player) return true;
  return false;
}

void switchPlayer() {
  currentPlayer = (currentPlayer == PLAYER_X) ? PLAYER_O : PLAYER_X;
}

void rollbackMoves() {
  if (!gameActive || moveHistoryIndex == 0) return;
  int rollback = rollbackCount;
  if (rollback > moveHistoryIndex) rollback = moveHistoryIndex;
  if (rollback % 2 != 0) rollback--;

  for (int i = moveHistoryIndex - rollback; i < moveHistoryIndex; i++) {
    int r = moveHistory[i].row;
    int c = moveHistory[i].col;
    board[r][c] = EMPTY_CELL;
    updateButtonLabel(r * 3 + c, EMPTY_CELL);
  }

  moveHistoryIndex -= rollback;
  moveCount -= rollback;
  currentPlayer = (moveCount % 2 == 0) ? PLAYER_X : PLAYER_O;
  printBoard();
  printGameStatus();
}

void handleMoveFromBlynk(int btnIndex) {
  int row = btnIndex / 3;
  int col = btnIndex % 3;

  xSemaphoreTake(mutexBoard, portMAX_DELAY);
  bool isValidMove = gameActive && (board[row][col] == EMPTY_CELL);
  xSemaphoreGive(mutexBoard);

  Serial.printf("Button Pressed: V%d -> cell (%d, %d)\n", btnIndex, row, col);
  if (!isValidMove) {
    Serial.println("Invalid move: cell occupied or game over");
    return;
  }
  xSemaphoreTake(mutexButton, portMAX_DELAY);
  lastButtonPressed = btnIndex;
  xSemaphoreGive(mutexButton);

  if (currentPlayer == PLAYER_X)
    xSemaphoreGive(semPlayerX);
  else
    xSemaphoreGive(semPlayerO);
}

BLYNK_WRITE(V0) {
  handleMoveFromBlynk(0);
}
BLYNK_WRITE(V1) {
  handleMoveFromBlynk(1);
}
BLYNK_WRITE(V2) {
  handleMoveFromBlynk(2);
}
BLYNK_WRITE(V3) {
  handleMoveFromBlynk(3);
}
BLYNK_WRITE(V4) {
  handleMoveFromBlynk(4);
}
BLYNK_WRITE(V5) {
  handleMoveFromBlynk(5);
}
BLYNK_WRITE(V6) {
  handleMoveFromBlynk(6);
}
BLYNK_WRITE(V7) {
  handleMoveFromBlynk(7);
}
BLYNK_WRITE(V8) {
  handleMoveFromBlynk(8);
}

BLYNK_WRITE(V9) {
  handleMoveFromBlynk(9);
}

BLYNK_WRITE(VP_ROLLBACK) {
  int idx = param.asInt();
  int val = 0;

  if (idx == 0) val = 2;
  else if (idx == 1) val = 4;
  else if (idx == 2) val = 6;

  if (val == 2 || val == 4 || val == 6) {
    lastRollbackChosen = val;
    rollbackCount = val;

    if (waitForRollback) {
      rollbackReady = true;
      waitForRollback = false;
    }

    Blynk.virtualWrite(VP_MESSAGE, "Rollback Set to " + String(val));
    Serial.printf("Rollback value set to %d\n", rollbackCount);
  } else {
    Blynk.virtualWrite(VP_MESSAGE, "Invalid rollback value!");
    Serial.println("Invalid rollback index received.");
  }
}

void PlayerXTask(void* pv) {
  Move move;
  while (true) {
    if (xSemaphoreTake(semPlayerX, portMAX_DELAY) == pdTRUE) {
      xSemaphoreTake(mutexButton, portMAX_DELAY);
      int btn = lastButtonPressed;
      xSemaphoreGive(mutexButton);
      int r = btn / 3;
      int c = btn % 3;
      xSemaphoreTake(mutexBoard, portMAX_DELAY);
      if (gameActive && currentPlayer == PLAYER_X && board[r][c] == EMPTY_CELL) {
        move = { r, c, PLAYER_X };
        xQueueSend(moveQueue, &move, portMAX_DELAY);
        Serial.printf("Player X placed at (%d, %d)\n", r, c);
      }
      xSemaphoreGive(mutexBoard);
    }
  }
}

void PlayerOTask(void* pv) {
  Move move;
  while (true) {
    if (xSemaphoreTake(semPlayerO, portMAX_DELAY) == pdTRUE) {
      xSemaphoreTake(mutexButton, portMAX_DELAY);
      int btn = lastButtonPressed;
      xSemaphoreGive(mutexButton);
      int r = btn / 3;
      int c = btn % 3;
      xSemaphoreTake(mutexBoard, portMAX_DELAY);
      if (gameActive && currentPlayer == PLAYER_O && board[r][c] == EMPTY_CELL) {
        move = { r, c, PLAYER_O };
        xQueueSend(moveQueue, &move, portMAX_DELAY);
        Serial.printf("Player O placed at (%d, %d)\n", r, c);
      }
      xSemaphoreGive(mutexBoard);
    }
  }
}

void GameCoordinatorTask(void* pv) {
  Move move;
  while (true) {
    if (xQueueReceive(moveQueue, &move, portMAX_DELAY) == pdTRUE) {
      xSemaphoreTake(mutexBoard, portMAX_DELAY);
      if (gameActive && board[move.row][move.col] == EMPTY_CELL && move.player == currentPlayer) {
        board[move.row][move.col] = move.player;
        moveHistory[moveHistoryIndex++] = move;
        moveCount++;
        updateButtonLabel(move.row * 3 + move.col, move.player);
        printBoard();
        printGameStatus();

        if (checkWin(move.player)) {
          if (move.player == PLAYER_X) scoreX++;
          else scoreO++;
          gameActive = false;
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.printf("Winner: %c", move.player);
          vTaskDelay(3000 / portTICK_PERIOD_MS);
          resetBoard();
          resetButtons();
          updateLCD();

        } else if (moveCount == MAX_MOVES) {
          gameActive = false;
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Game Draw!");

          waitForRollback = true;
          rollbackReady = false;
          rollbackCount = lastRollbackChosen;

          lcd.setCursor(0, 1);
          lcd.print("Wait rollback...");
          Serial.println("Waiting for rollback selection from Blynk...");

          while (!rollbackReady) {
            vTaskDelay(100 / portTICK_PERIOD_MS);
          }

          Serial.printf("Executing rollback of %d moves\n", rollbackCount);

          int keepCount = moveHistoryIndex - rollbackCount;
          if (keepCount < 0) keepCount = 0;

          Move tempHistory[MAX_MOVES];
          for (int i = 0; i < keepCount; i++) {
            tempHistory[i] = moveHistory[i + rollbackCount];
          }

          resetBoard();
          resetButtons();

          for (int i = 0; i < keepCount; i++) {
            Move m = tempHistory[i];
            board[m.row][m.col] = m.player;
            updateButtonLabel(m.row * 3 + m.col, m.player);
            moveHistory[i] = m;
          }

          moveHistoryIndex = keepCount;
          moveCount = keepCount;
          currentPlayer = (moveCount % 2 == 0) ? PLAYER_X : PLAYER_O;
          gameActive = true;

          printBoard();
          printGameStatus();
          updateLCD();
        }

        else {
          switchPlayer();
        }
      }
      xSemaphoreGive(mutexBoard);
    }
  }
}

void BlynkTask(void* pv) {
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  while (true) {
    Blynk.run();
    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

void DisplayTask(void* pv) {
  while (true) {
    xSemaphoreTake(mutexBoard, portMAX_DELAY);
    updateLCD();
    xSemaphoreGive(mutexBoard);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.print("Connecting...");
  resetBoard();

  moveQueue = xQueueCreate(10, sizeof(Move));
  semPlayerX = xSemaphoreCreateBinary();
  semPlayerO = xSemaphoreCreateBinary();
  mutexBoard = xSemaphoreCreateMutex();
  mutexButton = xSemaphoreCreateMutex();

  xTaskCreatePinnedToCore(PlayerXTask, "PlayerX", 4096, NULL, PRIORITY_PLAYER, NULL, 1);
  xTaskCreatePinnedToCore(PlayerOTask, "PlayerO", 4096, NULL, PRIORITY_PLAYER, NULL, 1);
  xTaskCreatePinnedToCore(GameCoordinatorTask, "Coordinator", 4096, NULL, PRIORITY_GAME, NULL, 1);
  xTaskCreatePinnedToCore(BlynkTask, "Blynk", 4096, NULL, PRIORITY_BLYNK, NULL, 0);
  xTaskCreatePinnedToCore(DisplayTask, "Display", 2048, NULL, PRIORITY_DISPLAY, NULL, 1);
}

void loop() {
}
