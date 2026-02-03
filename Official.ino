#include <SPI.h>
#include <TFT_22_ILI9225.h>

#define TFT_RST  8
#define TFT_RS   9
#define TFT_CS   10
#define TFT_LED  -1
#define BUZZER   6
#define JOY_X    A0
#define JOY_Y    A1

// ---------- ЭКРАН ----------
const int SCREEN_W = 176;
const int SCREEN_H = 220;
const int playTop = 0;
const int playBottom = SCREEN_H - 30;
const int scoreY = SCREEN_H - 20;

TFT_22_ILI9225 tft(TFT_RST, TFT_RS, TFT_CS, TFT_LED);

// ---------- МЕНЮ ----------
int menuPos = 0; // 0 - Pong 2P, 1 - Pong AI, 2 - Snake
bool aiMode = false;

// ---------- PONG ----------
int paddleHeight = 30;
int paddleWidth  = 6;
int leftTop, leftBot, rightTop, rightBot;
const int paddleXLeft  = 25;
const int paddleXRight = 145;
int bx, by, br = 2;
int dx, dy;
int scoreLeft, scoreRight;

// ---------- SNAKE ----------
struct Segment { int x; int y; };
Segment snake[100];
int snakeLen, dirX, dirY, foodX, foodY, snakeScore;


// Общие функции

void playTone(int freq, int dur){
  tone(BUZZER, freq, dur);
  delay(dur);
  noTone(BUZZER);
}

void playWin(){
  int notes[] = {523,494,440,392,349,330,294,262};
  for(int i=0;i<8;i++) playTone(notes[i],50);
}


// Меню

void drawMenu() {
  tft.clear();
  tft.setFont(Terminal12x16);
  tft.drawText(20, 30, "GAME MENU", COLOR_YELLOW);

  tft.drawText(20, 80,  (menuPos == 0 ? "> Pong 2P" : "  Pong 2P"), COLOR_WHITE);
  tft.drawText(20, 110, (menuPos == 1 ? "> Pong AI" : "  Pong AI"), COLOR_WHITE);
  tft.drawText(20, 140, (menuPos == 2 ? "> Snake"   : "  Snake"),   COLOR_WHITE);

  
}

void menuLoop() {
  drawMenu();
  while (1) {
    if (digitalRead(2) == LOW) { menuPos = (menuPos - 1 + 3) % 3; drawMenu(); delay(200); }
    if (digitalRead(3) == LOW) { menuPos = (menuPos + 1) % 3; drawMenu(); delay(200); }
    if (digitalRead(4) == LOW) { delay(300); tft.clear(); return; }
  }
}


// PONG

void drawPaddles(uint16_t color) {
  tft.fillRectangle(paddleXLeft,  leftTop,  paddleXLeft  + paddleWidth, leftBot,  color);
  tft.fillRectangle(paddleXRight, rightTop, paddleXRight + paddleWidth, rightBot, color);
}

void drawBall(int x, int y, uint16_t color) {
  tft.fillCircle(x, y, br, color);
}

void drawScore() {
  tft.setFont(Terminal12x16);
  tft.fillRectangle(0, scoreY - 2, SCREEN_W, scoreY + 18, COLOR_BLACK);
  char buf[10];
  sprintf(buf, "%d : %d", scoreLeft, scoreRight);
  tft.drawText((SCREEN_W / 2) - 20, scoreY, buf, COLOR_WHITE);
}

void showWinner(const char* msg) {
  tft.clear();
  tft.setFont(Terminal12x16);
  tft.drawText(20, SCREEN_H / 2 - 8, msg, COLOR_YELLOW);
  playWin();
  delay(2000);
  setup(); // возврат в меню
}

void pongSetup() {
  leftTop = rightTop = 80;
  leftBot = leftTop + paddleHeight;
  rightBot = rightTop + paddleHeight;
  bx = SCREEN_W / 2; by = SCREEN_H / 2;
  dx = 3; dy = 3;
  scoreLeft = scoreRight = 0;
  drawPaddles(COLOR_RED);
  drawBall(bx, by, COLOR_YELLOW);
  drawScore();
}

void pongLoop() {
  if (scoreLeft >= 10) showWinner("Left wins!");
  if (scoreRight >= 10) showWinner("Right wins!");

  drawBall(bx, by, COLOR_BLACK);
  drawPaddles(COLOR_BLACK);

  if (!aiMode) {
    if (digitalRead(2) == LOW) { rightTop -= 4; rightBot -= 4; }
    if (digitalRead(3) == LOW) { rightTop += 4; rightBot += 4; }
  } else {
    if (by < rightTop + paddleHeight/2) { rightTop -= 3; rightBot -= 3; }
    if (by > rightBot - paddleHeight/2) { rightTop += 3; rightBot += 3; }
  }

  if (digitalRead(4) == LOW) { leftTop -= 4; leftBot -= 4; }
  if (digitalRead(5) == LOW) { leftTop += 4; leftBot += 4; }

  if (leftBot > playBottom)  { leftBot = playBottom;  leftTop = leftBot - paddleHeight; }
  if (rightBot > playBottom) { rightBot = playBottom; rightTop = rightBot - paddleHeight; }
  if (leftTop < playTop)  { leftTop = playTop;  leftBot = leftTop + paddleHeight; }
  if (rightTop < playTop) { rightTop = playTop; rightBot = rightTop + paddleHeight; }

  bx += dx; by += dy;

  if (by - br <= playTop) { by = playTop + br + 1; dy = -dy; }
  if (by + br >= playBottom) { by = playBottom - br - 1; dy = -dy; }

  if (bx - br <= 0) { scoreRight++; bx = SCREEN_W/2; by = SCREEN_H/2; dx = 3; dy = 3; drawScore(); }
  if (bx + br >= SCREEN_W) { scoreLeft++; bx = SCREEN_W/2; by = SCREEN_H/2; dx = -3; dy = 3; drawScore(); }

  if (bx - br <= paddleXLeft + paddleWidth && by >= leftTop && by <= leftBot) { bx = paddleXLeft + paddleWidth + br + 1; dx = -dx; playTone(1000,50); }
  if (bx + br >= paddleXRight && by >= rightTop && by <= rightBot) { bx = paddleXRight - br - 1; dx = -dx; playTone(1000,50); }

  drawPaddles(COLOR_RED);
  drawBall(bx, by, COLOR_YELLOW);
  delay(15);
}


// SNAKE

void drawSnake(uint16_t color){
  for(int i=0;i<snakeLen;i++){
    tft.fillRectangle(snake[i].x, snake[i].y, snake[i].x+4, snake[i].y+4, color);
  }
}

void drawFood(){
  tft.fillRectangle(foodX, foodY, foodX+4, foodY+4, COLOR_RED);
}

void drawSnakeScore(){
  tft.setFont(Terminal12x16);
  tft.fillRectangle(0, scoreY-2, SCREEN_W, scoreY+18, COLOR_BLACK);
  char buf[10];
  sprintf(buf,"%d",snakeScore);
  tft.drawText((SCREEN_W/2)-10,scoreY,buf,COLOR_WHITE);
}

void spawnFood(){
  foodX = random(10, SCREEN_W-10);
  foodY = random(10, playBottom-10);
}

void snakeSetup(){
  snakeLen=3; snakeScore=0; dirX=1; dirY=0;
  for(int i=0;i<snakeLen;i++){ snake[i].x = 40 - i*5; snake[i].y = 40; }
  spawnFood();
  drawSnake(COLOR_GREEN);
  drawFood();
  drawSnakeScore();
}
void snakeLoop(){
  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);
  int newDirX = dirX, newDirY = dirY;

  if(xVal < 400){ newDirX=-1; newDirY=0; }
  else if(xVal > 600){ newDirX=1; newDirY=0; }
  else if(yVal < 400){ newDirX=0; newDirY=-1; }
  else if(yVal > 600){ newDirX=0; newDirY=1; }

  // запрет разворота назад
  if(!(newDirX==-dirX && newDirY==-dirY)){
    dirX=newDirX;
    dirY=newDirY;
  }

  // стираем хвост
  tft.fillRectangle(snake[snakeLen-1].x, snake[snakeLen-1].y,
                    snake[snakeLen-1].x+4, snake[snakeLen-1].y+4, COLOR_BLACK);

  // сдвигаем тело
  for(int i=snakeLen-1;i>0;i--){
    snake[i]=snake[i-1];
  }
  snake[0].x += dirX*5;
  snake[0].y += dirY*5;

  // столкновение со стенами
  if(snake[0].x<0 || snake[0].x>SCREEN_W-5 || snake[0].y<0 || snake[0].y>playBottom-5){
    playWin();
    tft.clear();
    tft.drawText(20, SCREEN_H/2-8, "Snake died!", COLOR_YELLOW);
    delay(2000);
    setup(); // возврат в меню
    return;
  }

  // столкновение с телом
  for(int i=1;i<snakeLen;i++){
    if(snake[0].x==snake[i].x && snake[0].y==snake[i].y){
      playWin();
      tft.clear();
      tft.drawText(20, SCREEN_H/2-8, "Snake died!", COLOR_YELLOW);
      delay(2000);
      setup(); // возврат в меню
      return;
    }
  }

  // проверка еды
  if(abs(snake[0].x-foodX)<5 && abs(snake[0].y-foodY)<5){
    snakeLen++;
    if(snakeLen>99) snakeLen=99;
    snake[snakeLen-1]=snake[snakeLen-2];
    snakeScore++;
    tft.fillRectangle(foodX, foodY, foodX+4, foodY+4, COLOR_BLACK);
    spawnFood();
    drawSnakeScore();
    playTone(800,80);
  }

  drawSnake(COLOR_GREEN);
  drawFood();

  delay(120);
}


// Главный setup и loop

void setup() {
  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  pinMode(4, INPUT_PULLUP);
  pinMode(5, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  tft.begin();
  tft.clear();
  tft.setBacklight(true);

  menuLoop();

  if (menuPos == 0) { aiMode = false; pongSetup(); }
  if (menuPos == 1) { aiMode = true;  pongSetup(); }
  if (menuPos == 2) { snakeSetup(); }
}

void loop() {
  if (menuPos == 0 || menuPos == 1) pongLoop();
  if (menuPos == 2) snakeLoop();
}