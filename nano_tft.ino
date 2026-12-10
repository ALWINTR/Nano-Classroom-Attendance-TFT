#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

// ==========================================
// PIN DEFINITIONS
// ==========================================
// ST7735 1.8" TFT SPI
#define TFT_CS    10  // CS
#define TFT_DC     9  // A0 / DC
#define TFT_RST    8  // RESET / RES
// SCL / SCK  -> Pin D13
// SDA / MOSI -> Pin D11
// VCC        -> 5V or 3.3V
// GND        -> GND
// LED / BLK  -> 3.3V

// Dual IR Sensors
#define IR1_PIN    2  // Entrance (Outside)
#define IR2_PIN    3  // Classroom (Inside)
#define SENSOR_ACTIVE LOW // Most LM393 modules trigger LOW

// System Config
const int MAX_CAPACITY = 30; // Max classroom capacity for visual progress bar

// Color Palette (RGB565)
#define COLOR_BG        0x0821  // Deep Midnight Navy
#define COLOR_CARD_BG   0x10A2  // Dark Slate Card
#define COLOR_BORDER    0x2965  // Subtle Border
#define COLOR_ACCENT    0x067F  // Electric Cyan
#define COLOR_TEXT_DIM  0x8410  // Muted Gray
#define COLOR_GREEN     0x07E0  // Bright Neon Green
#define COLOR_RED       0xF800  // Bright Red
#define COLOR_YELLOW    0xFFE0  // Bright Amber Yellow
#define COLOR_WHITE     0xFFFF  // Crisp White
#define COLOR_LED_OFF   0x2104  // Dark Inactive LED

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

int classroomCount = 0;
int lastDrawnCount = -1;

// Sensor states
bool lastIr1State = false;
bool lastIr2State = false;

// Motion sequence tracking
bool ir1First = false;
bool ir2First = false;
unsigned long triggerTimer = 0;
const unsigned long TIMEOUT = 2000;

// Draw a stylized Student / Person icon
void drawPersonIcon(int x, int y) {
  // Head
  tft.fillCircle(x, y, 5, COLOR_YELLOW);
  tft.drawCircle(x, y, 5, COLOR_WHITE);

  // Body / Shoulders
  tft.fillRoundRect(x - 7, y + 7, 15, 14, 4, COLOR_ACCENT);
  // Collar / tie detail
  tft.drawLine(x, y + 7, x, y + 14, COLOR_WHITE);
}

// Draw Virtual LED Indicator
void drawLed(int x, int y, bool active, uint16_t activeColor) {
  tft.drawCircle(x, y, 5, COLOR_WHITE);
  if (active) {
    tft.fillCircle(x, y, 4, activeColor);
  } else {
    tft.fillCircle(x, y, 4, COLOR_LED_OFF);
  }
}

// Draw Dynamic Direction Arrow Banner
void drawDirection(int dir) {
  // Clear direction badge area
  tft.fillRect(110, 27, 42, 14, COLOR_CARD_BG);

  if (dir == 1) { // IN / Entry
    tft.fillTriangle(114, 34, 120, 29, 120, 39, COLOR_GREEN);
    tft.setTextColor(COLOR_GREEN, COLOR_CARD_BG);
    tft.setTextSize(1);
    tft.setCursor(124, 31);
    tft.print(F("+1 IN"));
  } else if (dir == -1) { // OUT / Exit
    tft.fillTriangle(148, 34, 142, 29, 142, 39, COLOR_RED);
    tft.setTextColor(COLOR_RED, COLOR_CARD_BG);
    tft.setTextSize(1);
    tft.setCursor(112, 31);
    tft.print(F("-1 OUT"));
  } else { // Idle
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_CARD_BG);
    tft.setTextSize(1);
    tft.setCursor(118, 31);
    tft.print(F("IDLE"));
  }
}

// Draw Capacity Bar Gauge
void updateCapacityBar(int count) {
  int barX = 12;
  int barY = 88;
  int barW = 136;
  int barH = 8;

  // Clamped percentage
  int clamped = constrain(count, 0, MAX_CAPACITY);
  int fillW = (clamped * (barW - 4)) / MAX_CAPACITY;

  // Determine color based on capacity percentage
  uint16_t barColor = COLOR_GREEN;
  if (count > (MAX_CAPACITY * 0.8)) {
    barColor = COLOR_RED;
  } else if (count > (MAX_CAPACITY * 0.5)) {
    barColor = COLOR_YELLOW;
  }

  // Draw filled bar
  if (fillW > 0) {
    tft.fillRect(barX + 2, barY + 2, fillW, barH - 4, barColor);
  }
  // Clear remainder
  if (fillW < (barW - 4)) {
    tft.fillRect(barX + 2 + fillW, barY + 2, (barW - 4) - fillW, barH - 4, COLOR_CARD_BG);
  }

  // Update capacity ratio label
  tft.fillRect(100, 77, 48, 9, COLOR_BG);
  tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(102, 78);
  tft.print(count);
  tft.print(F("/"));
  tft.print(MAX_CAPACITY);
}

// Draw UI Dashboard Shell
void drawDashboardShell() {
  tft.fillScreen(COLOR_BG);

  // 1. Header Bar with decorative gradient accent
  tft.fillRect(0, 0, 160, 20, 0x0010);
  tft.drawFastHLine(0, 20, 160, COLOR_ACCENT);

  // Little school bell / star icon
  tft.fillCircle(12, 10, 3, COLOR_YELLOW);
  tft.drawLine(12, 5, 12, 7, COLOR_WHITE);

  // Header Title
  tft.setTextColor(COLOR_WHITE, 0x0010);
  tft.setTextSize(1);
  tft.setCursor(24, 6);
  tft.print(F("SMART ATTENDANCE"));

  // 2. Central Hero Card
  tft.fillRoundRect(6, 24, 148, 50, 6, COLOR_CARD_BG);
  tft.drawRoundRect(6, 24, 148, 50, 6, COLOR_BORDER);
  tft.drawRoundRect(7, 25, 146, 48, 5, COLOR_BORDER);

  // Person Icon on left side of card
  drawPersonIcon(22, 38);

  // Card Label
  tft.setTextColor(COLOR_ACCENT, COLOR_CARD_BG);
  tft.setTextSize(1);
  tft.setCursor(38, 29);
  tft.print(F("IN CLASS:"));

  // 3. Capacity Bar Shell
  tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(12, 78);
  tft.print(F("OCCUPANCY"));

  tft.drawRoundRect(12, 88, 136, 8, 3, COLOR_BORDER);

  // 4. Bottom Dock for Sensors
  tft.fillRoundRect(6, 102, 148, 22, 4, COLOR_CARD_BG);
  tft.drawRoundRect(6, 102, 148, 22, 4, COLOR_BORDER);

  tft.setTextColor(COLOR_WHITE, COLOR_CARD_BG);
  tft.setTextSize(1);
  tft.setCursor(14, 109);
  tft.print(F("IR1"));
  drawLed(40, 112, false, COLOR_GREEN);

  tft.setCursor(62, 109);
  tft.setTextColor(COLOR_TEXT_DIM, COLOR_CARD_BG);
  tft.print(F("GATEWAY"));

  tft.setTextColor(COLOR_WHITE, COLOR_CARD_BG);
  tft.setCursor(118, 109);
  tft.print(F("IR2"));
  drawLed(144, 112, false, COLOR_GREEN);
}

// Update the large attendance count display
void updateCountDisplay(int count, int dir) {
  // Clear number area inside the card
  tft.fillRect(40, 40, 68, 30, COLOR_CARD_BG);

  // Render glowing hero number
  tft.setTextColor(COLOR_GREEN, COLOR_CARD_BG);
  tft.setTextSize(3);

  int x = 54;
  if (count >= 10 && count < 100) x = 44;
  else if (count >= 100)         x = 34;

  tft.setCursor(x, 42);
  tft.print(count);

  // Update dynamic direction badge (+1 IN / -1 OUT / IDLE)
  drawDirection(dir);

  // Update progress bar
  updateCapacityBar(count);
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("Smart Attendance System Initializing..."));

  pinMode(IR1_PIN, INPUT_PULLUP);
  pinMode(IR2_PIN, INPUT_PULLUP);

  // Initialize ST7735 TFT
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1); // Landscape 160x128

  // Draw full graphics layout
  drawDashboardShell();
  updateCountDisplay(classroomCount, 0);
  lastDrawnCount = classroomCount;
}

void loop() {
  bool ir1 = (digitalRead(IR1_PIN) == SENSOR_ACTIVE);
  bool ir2 = (digitalRead(IR2_PIN) == SENSOR_ACTIVE);
  unsigned long now = millis();

  // Real-time sensor LED animation
  if (ir1 != lastIr1State) {
    lastIr1State = ir1;
    drawLed(40, 112, ir1, COLOR_GREEN);
  }
  if (ir2 != lastIr2State) {
    lastIr2State = ir2;
    drawLed(144, 112, ir2, COLOR_GREEN);
  }

  // --- BIDIRECTIONAL LOGIC ---
  // Entry: IR1 -> then IR2
  if (ir1 && !ir2First && !ir1First) {
    ir1First = true;
    triggerTimer = now;
  }
  if (ir1First && ir2) {
    classroomCount++;
    Serial.print(F("Student Entered! Count: "));
    Serial.println(classroomCount);

    updateCountDisplay(classroomCount, 1);
    ir1First = false;

    // Wait until sensors clear
    while (digitalRead(IR1_PIN) == SENSOR_ACTIVE || digitalRead(IR2_PIN) == SENSOR_ACTIVE) {
      delay(20);
    }
    delay(200); // Debounce
    drawDirection(0); // Return badge to IDLE
  }

  // Exit: IR2 -> then IR1
  if (ir2 && !ir1First && !ir2First) {
    ir2First = true;
    triggerTimer = now;
  }
  if (ir2First && ir1) {
    if (classroomCount > 0) {
      classroomCount--;
    } else {
      classroomCount = 0; // Prevent negative count
    }
    Serial.print(F("Student Exited! Count: "));
    Serial.println(classroomCount);

    updateCountDisplay(classroomCount, -1);
    ir2First = false;

    // Wait until sensors clear
    while (digitalRead(IR1_PIN) == SENSOR_ACTIVE || digitalRead(IR2_PIN) == SENSOR_ACTIVE) {
      delay(20);
    }
    delay(200); // Debounce
    drawDirection(0); // Return badge to IDLE
  }

  // Reset timeout if someone steps halfway and turns back
  if ((ir1First || ir2First) && (now - triggerTimer > TIMEOUT)) {
    ir1First = false;
    ir2First = false;
    drawDirection(0);
  }

  delay(20);
}
