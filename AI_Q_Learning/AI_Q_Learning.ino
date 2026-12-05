#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

//******************************************************************************************************
// AI relevant
int buttonState_AI = 0; // для повороту кнопки: 1 ліворуч, 2 праворуч, 0 нічого
const int bx0 = 8;  //просто задав розміри для матриці маштаб 16/1
const int px0 = 8;
const int by0 = 3;
const int numL0 = 4;
int bx = 4;  // координати 16/1
int px = 4;
int by = 2;
float Q[bx0][px0][by0][numL0][3];
bool isStart = 1;   // просто треба для завантаження збереження з qMatrix після ребуту
float carrots = 0;
float alpha = 0.5;
float gammaVal = 0.5;
float imR = 0;
int numL = 1;
int bestAction = 0;
int oldBx = bx;
int oldPx = px;
int oldBy = by;
int oldNumL = numL;

//******************************************************************************************************
// game relevant


#define screenW 128
#define screenH 64

const int lButton = 26;
const int rButton = 25;
const int buzzerPin = 18;
int positionX = 64; //координати центру платформи
int delayTime0 = 5; // частота руху платформи
int delayTime1 = 50; // частота руху мяча
int platformVelocity = 3; //швидкість платформи // правильна 2
int platformX0 = 0; //координати лівого верхнього кута платформи
int platformY0 = 60;
int platformW = 32; //довжина і ширина платформи // правильна 32 
int platformH = 4;
int ballR = 3; //радіус мяча
int ballX0 = 64; //координати центру мяча
int ballY0 = 24;
int ballXVel = 2; //швидкість руху мяча по X i Y
int ballYVel = 3; // правильна 2
int ballVectorY = 1; // напрямок руху мячу 1, вниз -1 вгору
int ballVectorX = 0; //поки ?
int roofY0 = 16; //координати стелі
int roofX0 = 0;
int maxA = 3; // максимальний можливий нахил мяча 
int pointCount = 0;
int ballColidedWithPlatform0 = 0; //для нарахування очок
int ballColidedWithPlatform1 = 0; //для перевірки чи не програв тиб можливо це можна було зробити інакше но мені лень перероблять :)
int complexity = 1; // складінсть гри
int levelUP2 = 10; // кількість балів які треба набрати щоб підняти рівень
int levelUP3 = 20;
int levelUP4 = 30;
int buzzerOn = 0;

unsigned long lastSerialTime = 0;
unsigned long lastButtonPressedTime = 0;
unsigned long lastBalltime = 0;
unsigned long lastPointTime = 0;
unsigned long lastMTime = 0;

Adafruit_SSD1306 display(screenW, screenH, &Wire, -1);
Preferences prefs;
//******************************************************************************************************

 

void setup() {
 Wire.begin(21, 22);
 Serial.begin(115200);
 pinMode(lButton, INPUT_PULLUP);
 pinMode(rButton, INPUT_PULLUP);
 OLEDsetup();
 prefs.begin("pingpong", false); // створую папку для зберігання
  carrots = prefs.getBytes("qMatrix", Q, sizeof(Q));
}

void OLEDsetup(){
 display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
 display.clearDisplay();
 display.display();
}

void loop() {
  AI();
  phisik();
  display.clearDisplay();
  render();
  gameUI();
  debugMenu();
  display.display();
 
}

void AI(){
  uploadSave_AI();
  decision_AI();
  autoSave_AI();
}

void uploadSave_AI(){
  if(isStart == 1){
     prefs.getBytes("qMatrix", Q, sizeof(Q));
    isStart = 0;
  }
}

void decision_AI(){
  
  oldBx = bx;
  oldPx = px;
  oldBy = by;
  oldNumL = numL;

  bx = constrain(ballX0 / 16, 0, bx0 - 1);
  px = constrain(positionX / 16, 0, px0 - 1);
  by = constrain((ballY0 - roofY0) / 16, 0, by0 - 1);
  numL = constrain(complexity - 1, 0, numL0 - 1);
  
  float q0 = Q[bx][px][by][numL][0];
  float q1 = Q[bx][px][by][numL][1];
  float q2 = Q[bx][px][by][numL][2]; 
  float maxQ = max(q0, max(q1, q2));
   
  Q[oldBx][oldPx][oldBy][oldNumL][bestAction] += alpha * (imR + gammaVal * maxQ - Q[oldBx][oldPx][oldBy][oldNumL][bestAction]);
 
  carrots += Q[oldBx][oldPx][oldBy][oldNumL][bestAction];

  int perC = random(0, 100); 
  if(perC <= 15){
    bestAction = random(0, 3);
  } else {
    bestAction = random(0, 3);
    if(q0 >= q1 && q0 >= q2){
      bestAction = 0;
    }else if(q1 >= q0 && q1 >= q2){
      bestAction = 1;
    } else {
      bestAction = 2;
    }
  }


  imR = 0;
  buttonState_AI = bestAction;
}

void autoSave_AI(){
    prefs.putFloat("carrots", carrots);
    prefs.putBytes("qMatrix", Q, sizeof(Q));
}

void phisik(){
  platformPhisik();
  ballPhisik();
  colisionPhisik();
}

void render(){
  platformRender();
  ballRender();
  roofRender();
}

void gameUI(){
  pointCounts();
  bestScore();
  dificulty();
  gameOverScreen();
}

void platformPhisik(){
 if((digitalRead(lButton) == LOW || buttonState_AI == 1) && positionX > platformW / 2 && millis() - lastButtonPressedTime >= delayTime0){
 positionX = positionX - platformVelocity;
 lastButtonPressedTime = millis(); 
 }
 if((digitalRead(rButton) == LOW || buttonState_AI == 2) && positionX < 128 - platformW / 2 && millis() - lastButtonPressedTime >= delayTime0){
 positionX = positionX + platformVelocity;
 lastButtonPressedTime = millis();
 }
 platformX0 = positionX - platformW / 2;
}

void ballPhisik(){
 if(millis() - lastBalltime >= delayTime1){
 lastBalltime = millis();
 ballY0 = ballY0 + ballVectorY * ballYVel; //руг мяча по осі у 
 ballX0 = ballX0 + ballVectorX * ballXVel; //руг мяча по осі x
 }
}

void colisionPhisik(){
 if(ballY0 >= platformY0){ // перевіряє чи торкнувся мяч дна, змінює його у вектор, пізніше треба додати перевірку чи торкнувся платформи 
 ballVectorY = -1;
 ballVectorX = random(-maxA, maxA);
 if(ballX0 >= platformX0 && ballX0 <= platformX0 + platformW){
 ballColidedWithPlatform0 = 1;
 ballColidedWithPlatform1 = 0;
 imR = 10;
 lastMTime = millis();
 
 } else {
 ballColidedWithPlatform1 = 1;
 ballColidedWithPlatform0 = 0;
 imR = -10;
 }
 
 }
 if(ballY0 <= roofY0){ // перевіряє чи торкнувся мяч стелі, змінює його у вектор
 ballVectorY = 1;
 ballVectorX = random(-maxA, maxA);
 }
 if(ballX0 <= 0){ //відбиває мяч від стінки
 ballVectorX = random(1, maxA);
 }
 if(ballX0 >= 128){ //відбиває мяч від стінки
 ballVectorX = random(-maxA, -1);
 }

}



void platformRender(){
 display.fillRect(platformX0, platformY0, platformW, platformH, 1);
}

void ballRender(){
 display.fillCircle(ballX0, ballY0, ballR, 1);
}

void roofRender(){
 display.fillRect(roofX0, roofY0, 128, 1, 1);
}

void pointCounts(){
 if(ballColidedWithPlatform0 == 1 && millis() - lastPointTime >= 100){
 pointCount = pointCount + complexity;
 ballColidedWithPlatform0 = 0;
 lastPointTime = millis();
 } else {
 ballColidedWithPlatform0 = 0;
 } 
 display.setCursor(0, 0);
 display.setTextSize(1);
 display.setTextColor(SSD1306_WHITE);
 display.println("Points:" + String(pointCount));
 
}

void bestScore(){
 if(prefs.getInt("bestScore") < pointCount){
 prefs.putInt("bestScore", pointCount);
 }
 
 display.setCursor(64, 0);
 display.setTextSize(1);
 display.setTextColor(SSD1306_WHITE);
 display.println("BestS:" + String(prefs.getInt("bestScore")));
 
}

void dificulty(){
 if(pointCount < levelUP2){
 complexity = 1;
 }
 if(pointCount >= levelUP2 && pointCount < levelUP3){ 
 if(pointCount == levelUP2){ 
 while(complexity == 1){
 display.println("It won't be so easy");
 display.display();
 delay(3000);
 display.fillRect(0, 9, 128, 8, 0);
 complexity = 2;
 }
 }
 display.setCursor(0, 9);
 display.setTextSize(1);
 display.setTextColor(SSD1306_WHITE);
 display.print("Dificulty: ");
 display.println("Normal");
 complexity = 2;
 }
 if(pointCount >= levelUP3 && pointCount < levelUP4){
 display.setCursor(0, 9);
 display.setTextSize(1);
 display.setTextColor(SSD1306_WHITE);
 display.print("Dificulty: ");
 display.println("Hard"); 
 complexity = 3; 
 }
 if(pointCount >= levelUP4){
 display.setCursor(0, 9);
 display.setTextSize(1);
 display.setTextColor(SSD1306_WHITE);
 display.print("Dificulty: ");
 display.println("Extra Hell"); 
 complexity = 4; 
 }
 complexitySetup();
}

void complexitySetup(){
 if(complexity == 1){
 ballXVel = 2; 
 ballYVel = 2;
 platformW = 32;
 maxA = 3;
 platformVelocity = 4;
 }
 if(complexity == 2){
 ballXVel = 3; 
 ballYVel = 3;
 platformW = 32;
 maxA = 3;
 platformVelocity = 4;
 }
 if(complexity == 3){
 ballXVel = 3; 
 ballYVel = 3;
 platformW = 16;
 maxA = 3;
 platformVelocity = 4;
 }
 if(complexity == 4){
 ballXVel = 4; 
 ballYVel = 4;
 platformW = 8;
 maxA = 3;
 platformVelocity = 6;
 }
}

void gameOverScreen(){
 if(ballColidedWithPlatform1 == 1){
 display.clearDisplay();
 display.setCursor(0, 0);
 display.setTextSize(2);
 display.setTextColor(SSD1306_WHITE);
 display.println(" Game Over");
 display.println("Points:" + String(pointCount));
 display.println("BestS:" + String(prefs.getInt("bestScore")));
 display.setTextSize(1);
 display.println("To restart press both buttons");
 display.display();
 delay(100);
 reset();
 }
}

void reset(){
  display.clearDisplay();
  ballX0 = 64;
  ballY0 = 24;
  positionX = 64;
  pointCount = 0;
  ballColidedWithPlatform1 = 0;
}

void debugMenu() {
  if (millis() - lastSerialTime >= 1000) {
    Serial.print("Carrots: "); Serial.println(carrots);
    Serial.print("Points: ");  Serial.println(pointCount);
    Serial.print("Q[Stay, Left, Right]: ");
    Serial.print(Q[oldBx][oldPx][oldBy][oldNumL][0]); Serial.print(" | ");
    Serial.print(Q[oldBx][oldPx][oldBy][oldNumL][1]); Serial.print(" | ");
    Serial.println(Q[oldBx][oldPx][oldBy][oldNumL][2]);
    lastSerialTime = millis();
  }
}





//   to do list:
//  кнопка вимекнення навчання ші 
//  кнопка вимекнення екрану під час навчання
//
//
//