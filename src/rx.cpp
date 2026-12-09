#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <ESP32Servo.h>
#include <SPI.h>
#define OLED_DC 12
#define OLED_RES 13
#define OLED_CS 5
#define SERVO_PIN 14
#define TRIG_PIN 26
#define ECHO_PIN 27
#define MAX_DIST_CM 200
#define ANGLE_STEP 2
#define SERVO_SETTLE_MS 20
#define ECHO_TIMEOUT_US 30000
#define PING_GAP_MS 30
#define PINGS_PER_STEP 2
#define MIRROR false
#define SCR_W 128
#define SCR_H 64
#define CX (SCR_W / 2)
#define CY (SCR_H - 1)
#define RADIUS 54
#define NUM_ANGLES (180 / ANGLE_STEP + 1)
Servo servo;
Adafruit_SH1106G display(SCR_W, SCR_H, &SPI, OLED_DC, OLED_RES, OLED_CS);
int distances[NUM_ANGLES];
#define NO_ECHO -1
#define ECHO_STUCK -2

int pingOnce() {
  unsigned long t0 = millis();
  while (digitalRead(ECHO_PIN) == HIGH) {
    if (millis() - t0 > 100)
      return ECHO_STUCK;
  }
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(4);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(12);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (us == 0)
    return NO_ECHO;
  int cm = us / 58;
  if (cm < 2)
    return NO_ECHO;
  return cm;
}

int measureDistance() {
  int best = NO_ECHO;
  for (int i = 0; i < PINGS_PER_STEP; i++) {
    if (i)
      delay(PING_GAP_MS);
    int d = pingOnce();
    if (d == ECHO_STUCK)
      return ECHO_STUCK;
    if (d > 0 && (best < 0 || d < best))
      best = d;
  }
  return best;
}

void sonarSelfTest() {
  Serial.println("\n=== Sonar self-test (TRIG=" + String(TRIG_PIN) +
                 ", ECHO=" + String(ECHO_PIN) + ") ===");
  Serial.printf("ECHO idle level: %d\n", digitalRead(ECHO_PIN));
  int ok = 0, noEcho = 0, stuck = 0;
  for (int i = 0; i < 10; i++) {
    int d = pingOnce();
    Serial.printf("ping %d: %d\n", i, d);
    if (d > 0)
      ok++;
    else if (d == ECHO_STUCK)
      stuck++;
    else
      noEcho++;
    delay(60);
  }
  Serial.printf("ok=%d no_echo=%d stuck=%d\n", ok, noEcho, stuck);
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Sonar self-test");
  display.printf("ok:%d none:%d stuck:%d\n", ok, noEcho, stuck);
  if (stuck)
    display.println("ECHO stuck HIGH!");
  else if (ok == 0)
    display.println("No echo: check wiring");
  else
    display.println("Sonar OK");
  display.display();
  delay(2000);
}

void polarToXY(int angleDeg, float r, int &x, int &y) {
  float rad = radians(MIRROR ? 180 - angleDeg : angleDeg);
  x = CX + (int)roundf(r * cosf(rad));
  y = CY - (int)roundf(r * sinf(rad));
}

void drawGrid() {
  for (int i = 1; i <= 3; i++) {
    display.drawCircle(CX, CY, RADIUS * i / 3, SH110X_WHITE);
  }
  for (int a = 30; a < 180; a += 30) {
    for (int r = 4; r <= RADIUS; r += 4) {
      int x, y;
      polarToXY(a, r, x, y);
      display.drawPixel(x, y, SH110X_WHITE);
    }
  }
  display.drawFastHLine(0, CY, SCR_W, SH110X_WHITE);
}

void drawTargets() {
  for (int i = 0; i < NUM_ANGLES; i++) {
    int d = distances[i];
    if (d < 0 || d > MAX_DIST_CM)
      continue;
    float r = (float)d * RADIUS / MAX_DIST_CM;
    int x, y;
    polarToXY(i * ANGLE_STEP, r, x, y);
    display.fillRect(x - 1, y - 1, 3, 3, SH110X_WHITE);
  }
}

void drawSweep(int angle) {
  int x, y;
  polarToXY(angle, RADIUS, x, y);
  display.drawLine(CX, CY, x, y, SH110X_WHITE);
}

void drawInfo(int angle, int dist) {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.printf("%3d%c", angle, 0xF8);
  display.setCursor(SCR_W - 6 * 6, 0);
  if (dist == ECHO_STUCK)
    display.print(" ERR!");
  else if (dist < 0)
    display.print("  ---");
  else
    display.printf("%3dcm", dist);
  display.setCursor(CX + RADIUS + 2, CY - 7);
  display.print(MAX_DIST_CM);
}

void render(int angle, int dist) {
  display.clearDisplay();
  drawGrid();
  drawTargets();
  drawSweep(angle);
  drawInfo(angle, dist);
  display.display();
}

void scanStep(int angle) {
  servo.write(angle);
  delay(SERVO_SETTLE_MS);
  int d = measureDistance();
  distances[angle / ANGLE_STEP] = d;
  Serial.printf("angle:%d,distance:%d cm\n", angle, d);
  render(angle, d);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  servo.attach(SERVO_PIN);
  display.begin(0, true);
  display.cp437(true);
  display.setTextColor(SH110X_WHITE);
  display.setFont();
  for (int i = 0; i < NUM_ANGLES; i++)
    distances[i] = -1;
  sonarSelfTest();
  servo.write(0);
  delay(500);
}

void loop() {
  for (int a = 0; a <= 180; a += ANGLE_STEP)
    scanStep(a);
  for (int a = 180; a >= 0; a -= ANGLE_STEP)
    scanStep(a);
}
