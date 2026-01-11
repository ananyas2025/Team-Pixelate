#include <FastLED.h>
#include <math.h>

#define LED_PIN     14
#define COLOR_ORDER GRB
#define CHIPSET     WS2812B
#define kMatrixWidth   19
#define kMatrixHeight  19
#define NUM_LEDS (kMatrixWidth * kMatrixHeight)
#define IS_SIMULATOR 1

CRGB leds[NUM_LEDS];

// ================= MATRIX MAPPING =================
uint16_t XY(uint8_t x, uint8_t y) {
  if (x >= kMatrixWidth || y >= kMatrixHeight) return NUM_LEDS;
  if (IS_SIMULATOR) return y * kMatrixWidth + x;
  return (y % 2 == 0) ? (y * kMatrixWidth + x)
                      : (y * kMatrixWidth + (18 - x));
}

// ================= CONSTANTS =================
const int waterTop = 11;
float waveTime = 0.0;
float sunT = 0.0;   // 0 → 1 across sky

// ================= DRAW SKY =================
void drawSky() {

  // ---- SUN PROGRESS ----
  sunT += 0.006;
  if (sunT > 1.2) sunT = 0.0;  // extra night time

  int sunX = map(sunT * 1000, 0, 1000, 0, 18);
  float arc = sin(constrain(sunT, 0.0, 1.0) * PI);
  int sunY = map(arc * 1000, 0, 1000, waterTop - 1, 2);

  // ---- SKY COLOR LOGIC ----
  CRGB skyColor;

  if (sunT < 1.0 && sunX < 12) {
    // DAY SKY (light blue)
    skyColor = CRGB(120, 190, 255);
  }
  else if (sunT < 1.0 && sunX < 17) {
    // SUNSET (yellow → orange → red)
    float p = map(sunX, 12, 16, 0, 255) / 255.0;
    skyColor = CRGB(
      255,
      200 - p * 140,
      120 - p * 120
    );
  }
  else {
    // NIGHT
    skyColor = CRGB(10, 10, 40);
  }

  // ---- DRAW SKY GRADIENT ----
  for (int y = 0; y < waterTop; y++) {
    uint8_t dim = map(y, 0, waterTop - 1, 100, 180);
    for (int x = 0; x < 19; x++) {
      leds[XY(x, y)] = skyColor;
      leds[XY(x, y)].fadeLightBy(255 - dim);
    }
  }

  // ---- SUN (ONLY WHILE ABOVE HORIZON) ----
  if (sunT < 1.0) {
    for (int dy = -1; dy <= 1; dy++) {
      for (int dx = -1; dx <= 1; dx++) {
        int x = sunX + dx;
        int y = sunY + dy;
        if (x >= 0 && x < 19 && y >= 0 && y < waterTop) {
          leds[XY(x, y)] = CRGB(255, 190, 60);
        }
      }
    }
  }

  // ---- STARS (ONLY AFTER SUN SETS) ----
  if (sunT >= 1.0) {
    if (random(0, 18) == 0) {   // slow twinkle
      int x = random(0, 19);
      int y = random(0, waterTop);
      leds[XY(x, y)] = CRGB::White;
    }
  }
}

// ================= DRAW WAVES =================
void drawWaves() {
  for (int y = waterTop; y < 19; y++) {

    float wave =
      sin(waveTime + 0.4 * (y - waterTop)) +
      0.6 * sin(waveTime * 0.7);

    for (int x = 0; x < 19; x++) {

      float crest = sin((x * 0.6) + wave + waveTime);

      CRGB color;
      if (crest > 0.65)
        color = CRGB(120, 200, 255);   // crest
      else if (crest > 0)
        color = CRGB(0, 0, 128);       // navy
      else
        color = CRGB(0, 0, 40);        // midnight

      leds[XY(x, y)] = color;
    }
  }
}

// ================= SETUP =================
void setup() {
  delay(1000);
  FastLED.addLeds<CHIPSET, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(127);
  randomSeed(analogRead(0));
}

// ================= LOOP =================
void loop() {
  FastLED.clear();

  drawSky();
  drawWaves();

  FastLED.show();

  waveTime += 0.06;
  delay(35);
}
