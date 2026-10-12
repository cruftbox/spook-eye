// SPDX-FileCopyrightText: 2026 Liz Clark for Adafruit Industries
//
// SPDX-License-Identifier: MIT

// Pepper's ghost floating eye on the ESP32-2424S012 (ESP32-C3, 1.28" GC9A01)
// and the ESP32-4848S040 (ESP32-S3, 4" ST7701 RGB panel).
// Ported from Adafruit's peppersGhostQualia sketch (Liz Clark) and the
// Adafruit_Monster_Eyes library (after Phil Burgess's M4_Eyes).
//
// ESP32-2424S012, BOOT button (GPIO9):
//   short press  cycles hazel, demon, snake
//   long press   toggles the roll-away-and-return behavior (off at boot)
// Touching the screen also cycles to the next eye.
//
// ESP32-4848S040 has no free button, so the screen does both:
//   tap          cycles hazel, demon, snake
//   hold         toggles the roll
//
// Over serial, 'n' and 'r' do the same as a short and long press.

#if defined(BOARD_ESP32_4848S040)
#include <Arduino_GFX_Library.h>
#endif
#include <Adafruit_Monster_Eyes.h>
#include <Wire.h>

// The reflector flips the image. Set to 1 to mirror it horizontally so the
// reflection reads the right way round.
#ifndef MIRROR_IMAGE
#define MIRROR_IMAGE 0
#endif

#if defined(BOARD_ESP32_2424S012)

// ESP32-2424S012 pins, confirmed with a display test on this board.
#define TFT_SCLK 6
#define TFT_MOSI 7
#define TFT_CS 10
#define TFT_DC 2
#define TFT_BL 3
#define BUTTON_PIN 9

// CST816 touch controller, found at I2C 0x15 on these pins (chip ID 0xB6).
#define TOUCH_SDA 4
#define TOUCH_SCL 5
#define TOUCH_RST 1
#define TOUCH_ADDR 0x15
#define TOUCH_REG_FINGERS 0x02
#define TOUCH_POLL_MS 30

#define TFT_SPI_HZ 40000000

#elif defined(BOARD_ESP32_4848S040)

// ESP32-4848S040 pins, from the ESP32_4848S040_86BOX_GUITION entry in
// Arduino_GFX's Arduino_GFX_dev_device.h. GPIO0 (BOOT) is a panel data line,
// so there is no button.
#define TFT_BL 38
#define TFT_ROTATION 1
#define TFT_SCALE 2 // Panel pixels per rendered pixel: a 240 eye fills 480

// GT911 touch controller. It answers at 0x5D or 0x14 depending on how its INT
// pin sat at power-up, so begin() tries both.
#define TOUCH_SDA 19
#define TOUCH_SCL 45
#define TOUCH_REG_STATUS 0x814E
#define TOUCH_POLL_MS 30
#define TOUCH_HOLD 1 // Holding a finger down counts as a long press

#else
#error "Define BOARD_ESP32_2424S012 or BOARD_ESP32_4848S040"
#endif

#ifndef TOUCH_HOLD
#define TOUCH_HOLD 0
#endif

const char *eyeFiles[] = {
    "/hazel.eye",
    "/demon.eye",
    "/snake.eye",
};
const uint8_t eyeCount = sizeof(eyeFiles) / sizeof(eyeFiles[0]);
uint8_t eyeIndex = 0;

#define ROLL_DIR -1
#define ROLL_EVERY 5000  // Milliseconds between rolls
#define ROLL_OUT_MS 1000 // Time to slide up out of view
#define ROLL_HOLD_MS 250 // Time spent gone
#define ROLL_IN_MS 850   // Time to rise back into view
#define DEBOUNCE_DELAY 50 // Raise if one press counts twice
#define LONG_PRESS_MS 800 // Hold at least this long to toggle the roll
#define FPS_REPORT_MS 2000

enum RollState { IDLE, ROLL_AWAY, GONE, ROLL_BACK };
RollState rollState = IDLE;
uint32_t rollStart = 0;
int rollSpan = 0;        // Offset at which the eye is fully out of sight
bool rollEnabled = false; // Eye stays put until a long press turns the roll on

// Ease in and out, the same curve the built-in saccades use.
static float ease(float t) {
  if (t < 0.0f)
    t = 0.0f;
  else if (t > 1.0f)
    t = 1.0f;
  return 3.0f * t * t - 2.0f * t * t * t;
}

enum Press { NONE, SHORT_PRESS, LONG_PRESS };

// Debounced button that tells a short press (on release) from a long press
// (as soon as the hold time is reached, so the toggle is felt immediately).
struct Button {
  uint8_t pin;
  int state;                      // The debounced reading
  int lastReading;                // Previous raw reading
  unsigned long lastDebounceTime; // When the raw reading last changed
  unsigned long pressedAt;        // When the debounced press began
  bool longFired;                 // Long press already reported for this hold

  Press poll() {
    const int reading = digitalRead(pin);
    const unsigned long now = millis();

    if (reading != lastReading)
      lastDebounceTime = now; // Still bouncing, restart the timer
    lastReading = reading;

    Press result = NONE;
    if ((now - lastDebounceTime) > DEBOUNCE_DELAY && reading != state) {
      state = reading;
      if (state == LOW) {
        pressedAt = now;
        longFired = false;
      } else if (!longFired) {
        result = SHORT_PRESS;
      }
    }
    if (state == LOW && !longFired && (now - pressedAt) >= LONG_PRESS_MS) {
      longFired = true;
      result = LONG_PRESS;
    }
    return result;
  }
};

#ifdef BUTTON_PIN
Button button = {BUTTON_PIN, HIGH, HIGH, 0, 0, false};
#endif

// Without TOUCH_HOLD, reports a short press once, when a finger first lands.
// With it, reports a short press when a brief touch lifts and a long press as
// soon as a touch has been held for the hold time.
struct Touch {
  bool down = false;
  uint32_t lastPoll = 0;
  uint32_t downAt = 0;    // When the current touch began
  bool longFired = false; // Long press already reported for this touch

#if defined(BOARD_ESP32_2424S012)
  void begin() {
    pinMode(TOUCH_RST, OUTPUT);
    digitalWrite(TOUCH_RST, LOW);
    delay(20);
    digitalWrite(TOUCH_RST, HIGH);
    delay(100);
    Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
  }

  // A failed read counts as no finger, since the controller may not answer
  // while it sleeps between touches.
  bool fingerDown() {
    uint8_t fingers = 0;
    Wire.beginTransmission(TOUCH_ADDR);
    Wire.write(TOUCH_REG_FINGERS);
    if (Wire.endTransmission(false) == 0 &&
        Wire.requestFrom(TOUCH_ADDR, 1) == 1)
      fingers = Wire.read();
    return fingers > 0;
  }
#elif defined(BOARD_ESP32_4848S040)
  uint8_t addr = 0; // 0 until the controller is found

  void begin() {
    Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
    for (uint8_t a : {0x5D, 0x14}) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) {
        addr = a;
        break;
      }
    }
    if (addr)
      Serial.printf("Touch: GT911 at 0x%02X\n", addr);
    else
      Serial.println("Touch: no GT911 found");
  }

  // The status register holds a fresh-data flag and the finger count. The
  // flag has to be cleared by hand before the controller reports again, and
  // between reports the last known state stands.
  bool fingerDown() {
    if (!addr)
      return false;
    Wire.beginTransmission(addr);
    Wire.write(TOUCH_REG_STATUS >> 8);
    Wire.write(TOUCH_REG_STATUS & 0xFF);
    if (Wire.endTransmission(false) != 0 ||
        Wire.requestFrom(addr, (uint8_t)1) != 1)
      return down;
    const uint8_t status = Wire.read();
    if (!(status & 0x80))
      return down;
    Wire.beginTransmission(addr);
    Wire.write(TOUCH_REG_STATUS >> 8);
    Wire.write(TOUCH_REG_STATUS & 0xFF);
    Wire.write(0);
    Wire.endTransmission();
    return (status & 0x0F) > 0;
  }
#endif

  Press poll() {
    const uint32_t now = millis();
    if (now - lastPoll < TOUCH_POLL_MS)
      return NONE;
    lastPoll = now;

    const bool wasDown = down;
    down = fingerDown();
    if (!TOUCH_HOLD)
      return (down && !wasDown) ? SHORT_PRESS : NONE;

    if (down && !wasDown) {
      downAt = now;
      longFired = false;
    } else if (!down && wasDown && !longFired) {
      return SHORT_PRESS;
    }
    if (down && !longFired && (now - downAt) >= LONG_PRESS_MS) {
      longFired = true;
      return LONG_PRESS;
    }
    return NONE;
  }
};

Touch touch;

#if defined(BOARD_ESP32_2424S012)
Eyes_ESPLCD display(EYES_ESPLCD_GC9A01A, 240, 240, TFT_SCLK, TFT_MOSI, TFT_CS,
                    TFT_DC, -1);
Adafruit_Monster_Eyes eyes(&display);
#elif defined(BOARD_ESP32_4848S040)
// The ST7701 takes its init commands over a 3-wire SPI side channel and its
// pixels over the parallel RGB bus.
Arduino_DataBus *panelBus =
    new Arduino_SWSPI(GFX_NOT_DEFINED /* DC */, 39 /* CS */, 48 /* SCK */,
                      47 /* MOSI */, GFX_NOT_DEFINED /* MISO */);
Arduino_ESP32RGBPanel *rgbPanel = new Arduino_ESP32RGBPanel(
    18 /* DE */, 17 /* VSYNC */, 16 /* HSYNC */, 21 /* PCLK */,
    11 /* R0 */, 12 /* R1 */, 13 /* R2 */, 14 /* R3 */, 0 /* R4 */,
    8 /* G0 */, 20 /* G1 */, 3 /* G2 */, 46 /* G3 */, 9 /* G4 */, 10 /* G5 */,
    4 /* B0 */, 5 /* B1 */, 6 /* B2 */, 7 /* B3 */, 15 /* B4 */,
    1 /* hsync_polarity */, 10 /* hsync_front_porch */,
    8 /* hsync_pulse_width */, 50 /* hsync_back_porch */,
    1 /* vsync_polarity */, 10 /* vsync_front_porch */,
    8 /* vsync_pulse_width */, 20 /* vsync_back_porch */,
    0 /* pclk_active_neg */, 12000000 /* prefer_speed */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
    480, 480, rgbPanel, TFT_ROTATION, true /* auto_flush */, panelBus,
    GFX_NOT_DEFINED /* RST */, st7701_type9_init_operations,
    sizeof(st7701_type9_init_operations));
Adafruit_Monster_Eyes eyes(gfx, TFT_SCALE);
#endif

uint32_t lastFpsReport = 0;

void setup() {
  Serial.begin(115200);
  eyes.setVerbose(Serial);

#ifdef BUTTON_PIN
  pinMode(BUTTON_PIN, INPUT_PULLUP);
#endif
  touch.begin();

#if defined(BOARD_ESP32_2424S012)
  display.setSPISpeed(TFT_SPI_HZ);
  display.setOrientation(true /* invert */, false, MIRROR_IMAGE, false);
  display.setBacklightPin(TFT_BL);
#endif

  eyes.setDriveModeEnabled(false);
  eyes.keepStorageMounted(true);
  eyes.setConfigFile(eyeFiles[eyeIndex]);

  if (!eyes.begin()) {
    Serial.print("Monster Eyes failed: ");
    Serial.println(eyes.errorString());
    while (1)
      delay(1000);
  }

#if defined(BOARD_ESP32_4848S040)
  // The RGB backend leaves the backlight to the sketch. It goes on only once
  // the framebuffer has been cleared.
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
#endif

  Serial.printf("Mirror %s, roll %s\n", MIRROR_IMAGE ? "ON" : "OFF",
                rollEnabled ? "ON" : "OFF");
  rollSpan = eyes.eyeSize() * ROLL_DIR;
  rollStart = millis();
  lastFpsReport = millis();
  eyes.frameRate(); // Start the first measurement window now
}

void loop() {
  const uint32_t now = millis();
  const uint32_t since = now - rollStart;

  Press press = NONE;
#ifdef BUTTON_PIN
  press = button.poll();
#endif
  // A tap on the screen also moves to the next eye
  const Press touched = touch.poll();
  if (touched != NONE)
    press = touched;
  // Serial stand-ins for the button: 'n' next eye, 'r' toggle the roll.
  if (Serial.available()) {
    const int c = Serial.read();
    if (c == 'n')
      press = SHORT_PRESS;
    else if (c == 'r')
      press = LONG_PRESS;
  }

  switch (press) {
  case SHORT_PRESS: {
    eyeIndex = (eyeIndex + 1) % eyeCount;
    Serial.printf("\nButton: loading %s\n", eyeFiles[eyeIndex]);
    const uint32_t t0 = millis();
    if (!eyes.loadEye(eyeFiles[eyeIndex])) {
      Serial.print("  failed: ");
      Serial.println(eyes.errorString());
    } else {
      Serial.printf("  loaded in %lu ms\n", millis() - t0);
    }
    eyes.frameRate(); // Don't count the load in the next fps report
    lastFpsReport = millis();
    return;
  }
  case LONG_PRESS:
    rollEnabled = !rollEnabled;
    Serial.printf("Eye roll %s\n", rollEnabled ? "ON" : "OFF");
    if (rollEnabled) {
      // Start one right away
      rollState = ROLL_AWAY;
      rollStart = now;
    }
    break;
  case NONE:
    break;
  }

  switch (rollState) {
  case IDLE:
    if (rollEnabled && (since >= ROLL_EVERY)) {
      rollState = ROLL_AWAY;
      rollStart = now;
    }
    break;

  case ROLL_AWAY: // Out of sight
    eyes.setDrawOffset(0, (int)(rollSpan * ease((float)since / ROLL_OUT_MS)));
    if (since >= ROLL_OUT_MS) {
      rollState = GONE;
      rollStart = now;
    }
    break;

  case GONE:
    // Park just past the opposite edge
    eyes.setDrawOffset(0, -rollSpan);
    if (since >= ROLL_HOLD_MS) {
      rollState = ROLL_BACK;
      rollStart = now;
    }
    break;

  case ROLL_BACK: // Back into view from the opposite edge
    eyes.setDrawOffset(
        0, (int)(-rollSpan * (1.0f - ease((float)since / ROLL_IN_MS))));
    if (since >= ROLL_IN_MS) {
      eyes.setDrawOffset(0, 0); // Exactly centred again
      rollState = IDLE;
      rollStart = now;
    }
    break;
  }

  eyes.animate();

  if (now - lastFpsReport >= FPS_REPORT_MS) {
    lastFpsReport = now;
    Serial.printf("fps %.1f  free heap %u\n", eyes.frameRate(),
                  (unsigned)ESP.getFreeHeap());
  }
}
