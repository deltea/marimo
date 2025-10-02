#include <SPI.h>
#include <Arduino.h>
#include <Adafruit_SSD1351.h>
#include <constants.h>

Adafruit_SSD1351 display = Adafruit_SSD1351(SCREEN_WIDTH, SCREEN_HEIGHT, &SPI, OLED_CS, OLED_DC, OLED_RST);

GFXcanvas16 currentFrame(SCREEN_WIDTH, SCREEN_HEIGHT);
GFXcanvas16 lastFrame(SCREEN_WIDTH, SCREEN_HEIGHT);

struct Point { float x, y; };

Point quad_bezier(Point p0, Point p1, Point p2, float t) {
  float u = 1.0f - t;
  float tt = t * t;
  float uu = u * u;
  Point p;
  p.x = uu * p0.x + 2.0f * u * t * p1.x + tt * p2.x;
  p.y = uu * p0.y + 2.0f * u * t * p1.y + tt * p2.y;
  return p;
}

void draw_smile(Adafruit_GFX &disp, Point p0, Point ctrl, Point p2, int thickness) {
  const int steps = max(12, int(disp.width() * 0.25)); // more steps for smoother curve on larger displays
  // draw round-cap by painting a circle at endpoints
  int r = thickness / 2;
  disp.fillCircle(int(p0.x), int(p0.y), r, FG);
  disp.fillCircle(int(p2.x), int(p2.y), r, FG);

  for (int i = 0; i <= steps; ++i) {
    float t = i / float(steps);
    Point p = quad_bezier(p0, ctrl, p2, t);
    // draw circle at each sample to simulate thick rounded stroke
    disp.fillCircle(int(round(p.x)), int(round(p.y)), r, FG);
  }
}

void setup() {
  Serial.begin(9600);
  SPI.begin();

  // display initialization
  display.begin();
  display.fillScreen(BG);
  display.setSPISpeed(8000000);
  display.setTextColor(FG);
}

void loop() {
  currentFrame.fillScreen(BG);

  static unsigned long lastBlinkTime = 0;
  static bool isBlinking = false;
  unsigned long currentTime = millis();

  // Check if it's time to blink (every 3 seconds)
  if (currentTime - lastBlinkTime >= 3000) {
    isBlinking = true;
    lastBlinkTime = currentTime;
  }

  // Stop blinking after 150ms
  if (isBlinking && currentTime - lastBlinkTime >= 150) {
    isBlinking = false;
  }

  // Draw eyes (only if not blinking)
  if (!isBlinking) {
    currentFrame.fillCircle(SCREEN_WIDTH / 7 * 2, SCREEN_HEIGHT / 5 * 2 + 6, EYE_RADIUS, FG);
    currentFrame.fillCircle(SCREEN_WIDTH / 7 * 5, SCREEN_HEIGHT / 5 * 2 + 6, EYE_RADIUS, FG);
  }

  Point p0 { SCREEN_WIDTH / 7 * 3, SCREEN_HEIGHT / 5 * 3 - 4 };
  Point ctrl { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 5 * 3 + 4 };
  Point p2 { SCREEN_WIDTH / 7 * 4, SCREEN_HEIGHT / 5 * 3 - 4 };

  draw_smile(currentFrame, p0, ctrl, p2, 5);

  // compare and update only changed pixels
  uint16_t* curr = currentFrame.getBuffer();
  uint16_t* prev = lastFrame.getBuffer();

  for (int y = 0; y < SCREEN_HEIGHT; y++) {
    for (int x = 0; x < SCREEN_WIDTH; x++) {
      int index = y * SCREEN_WIDTH + x;
      if (curr[index] != prev[index]) {
        display.drawPixel(x, y, curr[index]);
        prev[index] = curr[index];
      }
    }
  }
}
