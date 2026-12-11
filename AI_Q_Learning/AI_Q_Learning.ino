#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <nvs_flash.h>
#include <WiFi.h>


// змінив наніч для павербанку
int render_AI = 1;   //вдень 1
int delayTime0 = 5; // частота руху платформи // вдень 5
int delayTime1 = 50; // частота руху мяча   // вдень 50
int serialSetup0 = 1; /// 0
//******************************************************************************************************
//WI FI relevant
const char* ssid = "WI_FI_Menu";   
const char* password = "123";
WiFiServer server(80);

//******************************************************************************************************
// AI relevant
int buttonState_AI = 0; // для повороту кнопки: 1 ліворуч, 2 праворуч, 0 нічого                                        
int bx = 4;  // координати 16/1
int px = 4;
int by = 2;
const int bx0 = 8;  //просто задав розміри для матриці маштаб 16/1
const int px0 = 8;
const int by0 = 3;
const int numL0 = 4;
int vectorY = 1;
int newVectorY =1;
const int vectorY0 = 2;
int16_t Q0[bx0][px0][by0][numL0][vectorY0];   //afk
int16_t Q1[bx0][px0][by0][numL0][vectorY0];   //left
int16_t Q2[bx0][px0][by0][numL0][vectorY0];   //right
bool isStart = 1;   // просто треба для завантаження збереження з qMatrix після ребуту
float carrots = 0;
float alpha = 0.2;
float gammaVal = 0.95;
float imR = 0;
int numL = 1;
int bestAction = 0;
int oldBx = bx;
int oldPx = px;
int oldBy = by;
int oldNumL = numL;

int lenght0;
int timeOfTick = 0;

String incomingText = "";

//******************************************************************************************************
// game relevant


#define screenW 128
#define screenH 64

const int lButton = 26;
const int rButton = 25;
const int buzzerPin = 18;
int positionX = 64; //координати центру платформи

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
int ballVectorY = 1; // напрямок руху мячу 1 вниз, -1 вгору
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
int menuOpened = 0;
float pointPerInterval = 0;
int gamesPlayed0 = 0;  
int totalPoints0 = 0;

unsigned long lastSerialTime = 0;
unsigned long lastButtonPressedTime = 0;
unsigned long lastBalltime = 0;
unsigned long lastPointTime = 0;
unsigned long lastSave = 0;
unsigned long lastMTime = 0;
unsigned long lastTickTime = 0;
unsigned long gamesPlayed = 0;
unsigned long totalPoints = 0;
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
  randomSeed(analogRead(34));
  prefs.getBytes("Q0", Q0, sizeof(Q0));
  prefs.getBytes("Q1", Q1, sizeof(Q1));
  prefs.getBytes("Q2", Q2, sizeof(Q2));
  gamesPlayed = prefs.getULong("gamesP", 0);
  totalPoints = prefs.getULong("totalP", 0);
  WIFIsetup();
}

void OLEDsetup(){
 display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
 display.clearDisplay();
 display.display();
}

void WIFIsetup(){
    if (!WiFi.softAP(ssid)) {
    log_e("Soft AP creation failed.");
    while(1);
  }
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);
  server.begin();

  Serial.println("Server started");
}

void loop() {
  lastTickTime = millis();
  if (millis() - lastButtonPressedTime >= delayTime0) {
    AI();
  }
  phisik();
  if(render_AI == 1){
      display.clearDisplay();
  }
  render();
  gameUI();
  debugMenu();
  serialCom();
  WIFI();
  if(render_AI == 1){
    display.display();
  }
  timeOfTick = millis() - lastTickTime;
}

void AI(){
  uploadSave_AI();
  calculation_AI();
  decision_AI();
  autoSave_AI();
}

void uploadSave_AI(){

}

void calculation_AI(){
  int newBx = constrain(ballX0 / 16, 0, bx0 - 1);
  int newPx = constrain(positionX / 16, 0, px0 - 1);
  int newBy = constrain((ballY0 - roofY0) / 16, 0, by0 - 1);
  int newNumL = constrain(complexity - 1, 0, numL0 - 1);
  if(ballVectorY == 1){
    newVectorY = 0;
  } else {
    newVectorY = 1;
  }
  int newQ0 = Q0[newBx][newPx][newBy][newNumL][newVectorY];
  int newQ1 = Q1[newBx][newPx][newBy][newNumL][newVectorY];
  int newQ2 = Q2[newBx][newPx][newBy][newNumL][newVectorY];
  float maxNextQ = max(newQ0, max(newQ1, newQ2));

  if (abs(ballX0 - positionX) <= 2 && ballVectorY == 1 && imR == 0) {
    imR = 10;
  } else if (ballVectorY == 1 && imR == 0) {
    imR = -2.0 - (8.0 * abs(ballX0 - positionX) / 128.0);
  }

  if(buttonState_AI == 0){
    Q0[bx][px][by][numL][vectorY] += alpha * (imR + gammaVal * maxNextQ - Q0[bx][px][by][numL][vectorY]);
  } else if(buttonState_AI == 1) {
    Q1[bx][px][by][numL][vectorY] += alpha * (imR + gammaVal * maxNextQ - Q1[bx][px][by][numL][vectorY]);
  } else {
    Q2[bx][px][by][numL][vectorY] += alpha * (imR + gammaVal * maxNextQ - Q2[bx][px][by][numL][vectorY]);
  }
  imR = 0;
}

void decision_AI(){
  bx = constrain(ballX0 / 16, 0, bx0 - 1);
  px = constrain(positionX / 16, 0, px0 - 1);
  by = constrain((ballY0 - roofY0) / 16, 0, by0 - 1);
  numL = constrain(complexity - 1, 0, numL0 - 1);
  if(ballVectorY == 1){
    vectorY = 0;
  } else {
    vectorY = 1;
  }

  float q0 = Q0[bx][px][by][numL][vectorY];
  float q1 = Q1[bx][px][by][numL][vectorY];
  float q2 = Q2[bx][px][by][numL][vectorY];
  float maxQ = max(q2, max(q1, q0));
  float minQ = min(q2, min(q1, q0));
  int perC = random(0, 100);

  if(perC <= 15 && serialSetup0 == 0){   //дає можливість вчитись для ші
    buttonState_AI = random(0,3);
  
  } else {
    if(maxQ == q0 && maxQ != q1 && maxQ != q2){                  // перевіряє у кого найбільше нначення з трьох рухів 
    buttonState_AI = 0;
    } else if(maxQ == q1 && maxQ != q0 && maxQ != q2) {
    buttonState_AI = 1;
    } else if(maxQ == q2 && maxQ != q1 && maxQ != q0) {
    buttonState_AI = 2;
    } else {                // якщо принаймні 2 значення рівні то число вибириаться на рандом 
      if(minQ == q0 && minQ != q1){
        buttonState_AI = random(0, 3);
        while(buttonState_AI == 0){
          buttonState_AI = random(0, 3);
        }
      } else if(minQ == q1 && minQ != q0) {
        buttonState_AI = random(0, 3);
        while(buttonState_AI == 1){
          buttonState_AI = random(0, 3);
        }
      } else if(minQ == q2 && minQ != q0) {
        buttonState_AI = random(0, 3);
        while(buttonState_AI == 2){
          buttonState_AI = random(0, 3);
        }
      } else {
        buttonState_AI = random(0,3);
      }
    }
  }
}

void autoSave_AI(){
 if(millis() - lastSave >= 60000){
    prefs.putBytes("Q0", Q0, sizeof(Q0));
    prefs.putBytes("Q1", Q1, sizeof(Q1));
    prefs.putBytes("Q2", Q2, sizeof(Q2));
    prefs.putULong("gamesP", gamesPlayed);
    prefs.putULong("totalP", totalPoints);
    lastSave = millis();
 }
}


void phisik(){
  platformPhisik();
  ballPhisik();
  colisionPhisik();
}

void render(){
  if(render_AI == 1){
    platformRender();
    ballRender();
    roofRender();
  }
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
 imR = 1000;
 lastMTime = millis();
 
 } else {
 ballColidedWithPlatform1 = 1;
 ballColidedWithPlatform0 = 0;
 imRCalculation();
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

void  imRCalculation(){
  lenght0 = abs(ballX0 - positionX);
  imR = -200.0 - (800.0 * lenght0 / 128.0); // якщо вони промахнулись і були в одному квадраті то -200
  Serial.println(imR); 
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
    if(render_AI == 1){
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.println("Points:" + String(pointCount));
  }
}

void bestScore(){
  if(prefs.getInt("bestScore") < pointCount){
    prefs.putInt("bestScore", pointCount);
  }
  if(render_AI == 1){
    display.setCursor(64, 0);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.println("BestS:" + String(prefs.getInt("bestScore")));
  }
}

void dificulty(){
  if(pointCount < levelUP2){
  complexity = 1;
  }
  if(pointCount >= levelUP2 && pointCount < levelUP3){ 
  if(pointCount == levelUP2){ 
    if (complexity == 1){
      if(render_AI == 1){
        display.println("It won't be so easy");
        display.display();
        delay(3000);
        display.fillRect(0, 9, 128, 8, 0);
      }
      complexity = 2;
    }
  }
  if(render_AI == 1){
    display.setCursor(0, 9);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.print("Dificulty: ");
    display.println("Normal");
  }
  complexity = 2;
  }
  if(pointCount >= levelUP3 && pointCount < levelUP4){
    if(render_AI == 1){
      display.setCursor(0, 9);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.print("Dificulty: ");
      display.println("Hard"); 
    }
    complexity = 3; 
  }
  if(pointCount >= levelUP4){
    if(render_AI == 1){
      display.setCursor(0, 9);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.print("Dificulty: ");
      display.println("Extra Hell"); 
    }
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
  calculation_AI();
  gamesPlayed ++;
  totalPoints += pointCount;
  if(render_AI == 1){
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
    delay(50);
  }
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
    Serial.println(Q0[bx][px][by][numL][vectorY]);
    Serial.println(Q1[bx][px][by][numL][vectorY]);
    Serial.println(Q2[bx][px][by][numL][vectorY]);
    Serial.print(("imR:"));
    Serial.println(imR);
    Serial.print(("timeOfTick:"));
    Serial.println(timeOfTick);
    Serial.print("point:");
    Serial.println(pointCount);
    lastSerialTime = millis();

  }
}
 
void serialCom() {
  serialRead();
  if (incomingText != "") {
    mainMenu();
    Wipe_All_Memory();
    serialSetup();
    renderSetup();
    turboModeSetup();
  }
}

void Wipe_All_Memory(){
  if (incomingText == "Wipe_All_Memory") {
      clearALLMemory();
      Serial.println("Memory_clear");
  } 
}

void serialSetup(){
  if(incomingText == "serialSetupOFF") {
    serialSetup0 = 1;
    Serial.println("serialSetupOFF");
  } else if(incomingText == "serialSetupON") {
    serialSetup0 = 0;
    Serial.println("serialSetupON");
  }
}

void renderSetup(){
  if(incomingText == "render0") {
    render_AI = 0;
    delay(10);
    display.clearDisplay();
    display.display();
    delay(10);
    Serial.println("renderOFF");
  } else if(incomingText == "render1") {
    render_AI = 1;
    Serial.println("renderON");
  }
} 

void turboModeSetup(){
  if(incomingText == "turboON") {
    delayTime0 = 1;
    delayTime1 = delayTime0 * 10;
    Serial.println("turboModeON");
  } else if(incomingText == "turboOFF") {
    delayTime0 = 5;
    delayTime1 = delayTime0 * 10;
    Serial.println("turboModeOFF");
  }
}

void printMainMenu() {
  Serial.println("--------------------Main Menu--------------------");
  Serial.println("- To open Statistic, in the terminal print 'S1'");
  Serial.println("- To open Settings, in the terminal print 'S2'");
  Serial.println("- To Exit, in the terminal print 'Exit'");
  Serial.println("------------------------------------------------");
}
void pointPerInterval_AI(){  
  if(gamesPlayed - gamesPlayed0 >= 100){    
    pointPerInterval = (totalPoints - totalPoints0) / 100;
    gamesPlayed0 = gamesPlayed;  
    totalPoints0 = totalPoints;
  }
}

void mainMenu() {
pointPerInterval_AI();

  if (incomingText == "OpenMenu") {
    menuOpened = 1;
    printMainMenu();

    while (menuOpened > 0) {
      serialRead();
      if (incomingText != "") {
        if (menuOpened == 1) {
          statSetup();
          setSetup();
          exitMenu();
        } else if (menuOpened == 2) {
          backToMain();
          exitMenu();
        } else if (menuOpened == 3) {
          Wipe_All_Memory();
          serialSetup();
          renderSetup();
          turboModeSetup();
          backToMain();
          exitMenu();
        }
      }
    }
  }
}

void statSetup() {
  if (incomingText == "S1") {
    menuOpened = 2;
    Serial.println("-----------------Statistic Menu-----------------");
    Serial.println("- Best Score: " + String(prefs.getInt("bestScore")));
    Serial.println("- Games Played: " + String(gamesPlayed));
    Serial.println("- Total Points: " + String(totalPoints));
    Serial.println("- Point Per Interval, 100 games: " + String(pointPerInterval));   
    Serial.println("- Print 'Back' to return or 'Exit' to close");
    Serial.println("-------------------------------------------------");
  }
}

void setSetup() {
  if (incomingText == "S2") {
    menuOpened = 3;
    Serial.println("---------------------Settings Menu------------------");
    Serial.println("- Commands: turboON, turboOFF, render0, render1, serialSetupON, serialSetupOFF, Wipe_All_Memory");
    Serial.println("- Print 'Back' to return or 'Exit' to close");
    Serial.println("----------------------------------------------------");
  }
}

void exitMenu(){
  if(incomingText == "Exit") {
    menuOpened = 0;
  }
}

void backToMain() {
  if (incomingText == "Back") {
    menuOpened = 1;
    printMainMenu();
  }
}

void serialRead() {
  if (Serial.available() > 0) {
    incomingText = Serial.readStringUntil('\n');
    incomingText.trim();
  } else {
    incomingText = ""; // Очищаємо, щоб стара команда не спрацювала двічі!
  }
}
void clearALLMemory(){
  prefs.end();         
  nvs_flash_erase();
  nvs_flash_init();     // Ініціалізуємо чистий NVS знову
  prefs.begin("pingpong", false); 
  memset(Q0, 0, sizeof(Q0)); //  Обнуляємо масиви в оперативній пам'яті
  memset(Q1, 0, sizeof(Q1));
  memset(Q2, 0, sizeof(Q2));
  gamesPlayed = 0;
  totalPoints = 0;
}

void WIFI(){
  newClient();
}

void newClient(){
  WiFiClient client = server.accept(); 
  if(client){
    Serial.println("New clinet conected");
    
  }
  if (client.available() > 0) {
      Serial.println("clinet conected");
      delay(1000);
  }
}
