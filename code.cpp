#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ============================================================================
// 1. HARDWARE CONFIGURATION & PIN DEFINITIONS (ESP32-S3 Example)
// ============================================================================

// Display Configuration (4x 128x64 OLEDs via TCA9548A I2C Mux at 0x70)
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define OLED_ADDR      0x3C
#define TCA9548A_ADDR  0x70

#define OLED_CH_CCP    0  // Screen 1: CCP [pulse ratio, time offset, pulse duration]
#define OLED_CH_QCW    1  // Screen 2: QCW [start/end voltage, curve shape]
#define OLED_CH_QCW2   2  // Screen 3: QCW2 [peak on time, ramp duration]
#define OLED_CH_ICP    3  // Screen 4: ICP [constant voltage, repetition frequency]

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Safety Inputs (Wire as Fail-Safe: LOW = Safe/Active, HIGH = Tripped/Off)
const int PIN_ESTOP        = 4;   // E-stop NC contact to GND
const int PIN_KEY_SWITCH   = 5;   // Keyed switch (LOW = Armed)

// Control Toggle Switches (INPUT_PULLUP, LOW = ON)
const int PIN_SW_QCW_PWR   = 6;   // QCW Power Enable
const int PIN_SW_NO_QCW    = 7;   // No-QCW Mode (Constant Voltage)
const int PIN_SW_ICP1_EN   = 15;  // ICP1 Enable
const int PIN_SW_ICP2_EN   = 16;  // ICP2 Enable
const int PIN_SW_ICP_BYP   = 17;  // ICP Bypass to regular PSU
const int PIN_SW_CCP_EN    = 18;  // CCP Enable (synced with QCW)
const int PIN_SW_CCP_CW    = 8;   // CCP Continuous Wave Override

// Outputs (Drivers / Gates / Indicators)
const int PIN_QCW_PWM      = 9;   // Buck Converter PWM Output
const int PIN_ICP1_OUT     = 10;  // Class E 1 Enable
const int PIN_ICP2_OUT     = 11;  // Class E 2 Enable
const int PIN_CCP_OUT      = 12;  // Class D / CCP Trigger Output

// Status LEDs (5 indicators)
const int PIN_LED_ARMED    = 13;
const int PIN_LED_ESTOP    = 14;
const int PIN_LED_QCW      = 21;
const int PIN_LED_ICP      = 47;
const int PIN_LED_CCP      = 48;

// Analog Potentiometers (10x 10k Pots)
const int POT_QCW_RAMP     = 1;   // Ramp time (ms)
const int POT_QCW_VSTART   = 2;   // Start voltage (0 - 36V)
const int POT_QCW_VEND     = 3;   // End voltage (0 - 36V)
const int POT_QCW_CURVE    = 19;  // Curve shape (Linear / Exp / S-Curve)
const int POT_QCW_PEAK_ON  = 20;  // Peak on time (ms)
const int POT_QCW_PRF      = 35;  // Pulse repetition frequency (Hz)
const int POT_NO_QCW_VOLT  = 36;  // Constant voltage when No-QCW active (0 - 36V)
const int POT_CCP_DUR      = 37;  // CCP pulse duration (us or ms)
const int POT_CCP_OFFSET   = 38;  // CCP time offset from ICP start (ms)
const int POT_CCP_RATIO    = 39;  // CCP pulse ratio (1 CCP per N ICP pulses)

// PWM Settings for QCW Buck Stage
const int PWM_CHANNEL      = 0;
const int PWM_FREQ_HZ      = 50000;  // 50 kHz buck switching
const int PWM_RES_BITS     = 10;     // 0 - 1023
const int PWM_MAX_DUTY     = (1 << PWM_RES_BITS) - 1;
const float MAX_BUS_VOLT   = 36.0f;  // 36V SMPS rail

// ============================================================================
// 2. DATA STRUCTURES & STATE MACHINE
// ============================================================================

enum CurveShape {
  CURVE_LINEAR = 0,
  CURVE_EXPONENTIAL = 1,
  CURVE_SCURVE = 2
};

enum SystemState {
  STATE_LOCKED,         // Key switch off
  STATE_ESTOP,          // E-stop active
  STATE_READY,          // Armed, QCW power switch off
  STATE_RUNNING_QCW,    // Active pulsed QCW mode
  STATE_RUNNING_CV      // No-QCW constant voltage mode
};

struct Parameters {
  // QCW
  float rampTimeMs;     // 1.0 - 500.0 ms
  float vStart;         // 0.0 - 36.0 V
  float vEnd;           // 0.0 - 36.0 V
  CurveShape curve;     // Linear, Exponential, S-Curve
  float peakOnMs;       // 0.5 - 200.0 ms
  float prfHz;          // 0.5 - 50.0 Hz
  float cvVoltage;      // 0.0 - 36.0 V (No-QCW mode)
  bool qcwPowerOn;
  bool noQcwMode;

  // ICP
  bool icp1Enable;
  bool icp2Enable;
  bool icpBypass;

  // CCP
  float ccpDurationMs;  // 0.5 - 100.0 ms
  float ccpOffsetMs;    // 0.0 - 200.0 ms
  int ccpRatio;         // 1 to 10 (1 CCP pulse per N ICP/QCW pulses)
  bool ccpEnable;
  bool ccpCwOverride;

  // Safety
  bool keyArmed;
  bool estopTripped;
} params;

SystemState sysState = STATE_LOCKED;

// Timing tracking for pulse generation
unsigned long lastCycleStartUs = 0;
unsigned long icpPulseCounter  = 0;
unsigned long lastDisplayMs    = 0;

// ============================================================================
// 3. HELPER FUNCTIONS
// ============================================================================

void tcaSelect(uint8_t channel) {
  if (channel > 7) return;
  Wire.beginTransmission(TCA9548A_ADDR);
  Wire.write(1 << channel);
  Wire.endTransmission();
}

float mapFloat(float x, float inMin, float inMax, float outMin, float outMax) {
  return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

float readPotNormalized(int pin) {
  // 12-bit ADC (0 - 4095)
  int raw = analogRead(pin);
  return constrain((float)raw / 4095.0f, 0.0f, 1.0f);
}

void setQcwVoltage(float volts) {
  float clamped = constrain(volts, 0.0f, MAX_BUS_VOLT);
  int duty = (int)((clamped / MAX_BUS_VOLT) * PWM_MAX_DUTY);
  ledcWrite(PWM_CHANNEL, duty);
}

void killAllOutputs() {
  setQcwVoltage(0.0f);
  digitalWrite(PIN_ICP1_OUT, LOW);
  digitalWrite(PIN_ICP2_OUT, LOW);
  digitalWrite(PIN_CCP_OUT, LOW);
}

const char* curveName(CurveShape c) {
  switch (c) {
    case CURVE_LINEAR:      return "LINEAR";
    case CURVE_EXPONENTIAL: return "EXPONENTIAL";
    case CURVE_SCURVE:      return "S-CURVE";
    default:                return "UNKNOWN";
  }
}

// Evaluate ramp progress t in [0.0, 1.0]
float computeCurve(float t, CurveShape shape) {
  t = constrain(t, 0.0f, 1.0f);
  switch (shape) {
    case CURVE_LINEAR:
      return t;
    case CURVE_EXPONENTIAL:
      // Smooth exponential rise normalized to [0, 1]
      return (expf(3.0f * t) - 1.0f) / (expf(3.0f) - 1.0f);
    case CURVE_SCURVE:
      // Smoothstep S-curve: 3t^2 - 2t^3
      return t * t * (3.0f - 2.0f * t);
    default:
      return t;
  }
}

// ============================================================================
// 4. INPUT READING & SAFETY CHECK
// ============================================================================

void readInputs() {
  // Safety (Active LOW for fail-safe loops)
  params.estopTripped = (digitalRead(PIN_ESTOP) == HIGH);
  params.keyArmed     = (digitalRead(PIN_KEY_SWITCH) == LOW);

  // Switches (INPUT_PULLUP: LOW = ON)
  params.qcwPowerOn    = (digitalRead(PIN_SW_QCW_PWR) == LOW);
  params.noQcwMode     = (digitalRead(PIN_SW_NO_QCW) == LOW);
  params.icp1Enable    = (digitalRead(PIN_SW_ICP1_EN) == LOW);
  params.icp2Enable    = (digitalRead(PIN_SW_ICP2_EN) == LOW);
  params.icpBypass     = (digitalRead(PIN_SW_ICP_BYP) == LOW);
  params.ccpEnable     = (digitalRead(PIN_SW_CCP_EN) == LOW);
  params.ccpCwOverride = (digitalRead(PIN_SW_CCP_CW) == LOW);

  // Potentiometers
  params.rampTimeMs    = mapFloat(readPotNormalized(POT_QCW_RAMP), 0.0f, 1.0f, 1.0f, 500.0f);
  params.vStart        = mapFloat(readPotNormalized(POT_QCW_VSTART), 0.0f, 1.0f, 0.0f, MAX_BUS_VOLT);
  params.vEnd          = mapFloat(readPotNormalized(POT_QCW_VEND), 0.0f, 1.0f, 0.0f, MAX_BUS_VOLT);
  params.peakOnMs      = mapFloat(readPotNormalized(POT_QCW_PEAK_ON), 0.0f, 1.0f, 0.5f, 200.0f);
  params.prfHz         = mapFloat(readPotNormalized(POT_QCW_PRF), 0.0f, 1.0f, 0.5f, 50.0f);
  params.cvVoltage     = mapFloat(readPotNormalized(POT_NO_QCW_VOLT), 0.0f, 1.0f, 0.0f, MAX_BUS_VOLT);

  params.ccpDurationMs = mapFloat(readPotNormalized(POT_CCP_DUR), 0.0f, 1.0f, 0.5f, 100.0f);
  params.ccpOffsetMs   = mapFloat(readPotNormalized(POT_CCP_OFFSET), 0.0f, 1.0f, 0.0f, 200.0f);
  params.ccpRatio      = (int)roundf(mapFloat(readPotNormalized(POT_CCP_RATIO), 0.0f, 1.0f, 1.0f, 10.0f));

  float curveNorm = readPotNormalized(POT_QCW_CURVE);
  if (curveNorm < 0.33f)      params.curve = CURVE_LINEAR;
  else if (curveNorm < 0.66f) params.curve = CURVE_EXPONENTIAL;
  else                        params.curve = CURVE_SCURVE;
}

void updateStateMachine() {
  if (params.estopTripped) {
    sysState = STATE_ESTOP;
  } else if (!params.keyArmed) {
    sysState = STATE_LOCKED;
  } else if (!params.qcwPowerOn) {
    sysState = STATE_READY;
  } else if (params.noQcwMode) {
    sysState = STATE_RUNNING_CV;
  } else {
    sysState = STATE_RUNNING_QCW;
  }

  // Update Status LEDs
  digitalWrite(PIN_LED_ESTOP, sysState == STATE_ESTOP ? HIGH : LOW);
  digitalWrite(PIN_LED_ARMED, (sysState != STATE_ESTOP && sysState != STATE_LOCKED) ? HIGH : LOW);
}

// ============================================================================
// 5. PULSE & ENVELOPE EXECUTION
// ============================================================================

void runOutputs() {
  if (sysState == STATE_ESTOP || sysState == STATE_LOCKED || sysState == STATE_READY) {
    killAllOutputs();
    digitalWrite(PIN_LED_QCW, LOW);
    digitalWrite(PIN_LED_ICP, LOW);
    digitalWrite(PIN_LED_CCP, LOW);
    return;
  }

  // ---- Constant Voltage (No-QCW) Mode ----
  if (sysState == STATE_RUNNING_CV) {
    setQcwVoltage(params.cvVoltage);
    digitalWrite(PIN_LED_QCW, HIGH);

    bool icpActive1 = params.icp1Enable && !params.icpBypass;
    bool icpActive2 = params.icp2Enable && !params.icpBypass;
    digitalWrite(PIN_ICP1_OUT, icpActive1 ? HIGH : LOW);
    digitalWrite(PIN_ICP2_OUT, icpActive2 ? HIGH : LOW);
    digitalWrite(PIN_LED_ICP, (icpActive1 || icpActive2) ? HIGH : LOW);

    bool ccpActive = params.ccpCwOverride || params.ccpEnable;
    digitalWrite(PIN_CCP_OUT, ccpActive ? HIGH : LOW);
    digitalWrite(PIN_LED_CCP, ccpActive ? HIGH : LOW);
    return;
  }

  // ---- Pulsed QCW Mode ----
  unsigned long nowUs = micros();
  unsigned long periodUs = (unsigned long)(1000000.0f / params.prfHz);
  unsigned long rampUs   = (unsigned long)(params.rampTimeMs * 1000.0f);
  unsigned long peakUs   = (unsigned long)(params.peakOnMs * 1000.0f);
  unsigned long pulseEndUs = rampUs + peakUs;

  unsigned long elapsedUs = nowUs - lastCycleStartUs;
  if (elapsedUs >= periodUs) {
    lastCycleStartUs = nowUs;
    elapsedUs = 0;
    icpPulseCounter++;
  }

  // 1. QCW Buck Voltage Envelope
  bool qcwOn = (elapsedUs < pulseEndUs);
  if (elapsedUs < rampUs) {
    float t = (float)elapsedUs / (float)rampUs;
    float shaped = computeCurve(t, params.curve);
    float targetV = params.vStart + (params.vEnd - params.vStart) * shaped;
    setQcwVoltage(targetV);
  } else if (elapsedUs < pulseEndUs) {
    setQcwVoltage(params.vEnd);
  } else {
    setQcwVoltage(0.0f);
  }
  digitalWrite(PIN_LED_QCW, qcwOn ? HIGH : LOW);

  // 2. ICP Sync (Start oscillating only when QCW pulse starts)
  bool icpGate = qcwOn && !params.icpBypass;
  digitalWrite(PIN_ICP1_OUT, (params.icp1Enable && icpGate) ? HIGH : LOW);
  digitalWrite(PIN_ICP2_OUT, (params.icp2Enable && icpGate) ? HIGH : LOW);
  digitalWrite(PIN_LED_ICP, ((params.icp1Enable || params.icp2Enable) && icpGate) ? HIGH : LOW);

  // 3. CCP Sync (Ratio, Time Offset, Duration, or CW Override)
  bool ccpActive = false;
  if (params.ccpCwOverride) {
    ccpActive = true;
  } else if (params.ccpEnable && (icpPulseCounter % params.ccpRatio == 0)) {
    unsigned long ccpStartUs = (unsigned long)(params.ccpOffsetMs * 1000.0f);
    unsigned long ccpDurUs   = (unsigned long)(params.ccpDurationMs * 1000.0f);
    if (elapsedUs >= ccpStartUs && elapsedUs < (ccpStartUs + ccpDurUs)) {
      ccpActive = true;
    }
  }
  digitalWrite(PIN_CCP_OUT, ccpActive ? HIGH : LOW);
  digitalWrite(PIN_LED_CCP, ccpActive ? HIGH : LOW);
}

// ============================================================================
// 6. 4x OLED DISPLAY RENDERING
// ============================================================================

void renderOleds() {
  // Screen 1: CCP [pulse ratio, time offset, pulse duration]
  tcaSelect(OLED_CH_CCP);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("== CCP SETTINGS =="));
  display.printf("State:  %s\n", params.ccpCwOverride ? "CW OVR" : (params.ccpEnable ? "SYNC" : "OFF"));
  display.printf("Ratio:  1:%d ICP\n", params.ccpRatio);
  display.printf("Offset: %.1f ms\n", params.ccpOffsetMs);
  display.printf("Dur:    %.1f ms\n", params.ccpDurationMs);
  display.display();

  // Screen 2: QCW [start/end voltage, curve shape]
  tcaSelect(OLED_CH_QCW);
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("== QCW RAMP =="));
  display.printf("V Start: %.1f V\n", params.vStart);
  display.printf("V End:   %.1f V\n", params.vEnd);
  display.printf("Curve:   %s\n", curveName(params.curve));
  display.printf("Safety:  %s\n",
                 sysState == STATE_ESTOP ? "E-STOP!" :
                 (sysState == STATE_LOCKED ? "LOCKED" : "ARMED"));
  display.display();

  // Screen 3: QCW2 [peak on time, ramp duration]
  tcaSelect(OLED_CH_QCW2);
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("== QCW2 TIMING =="));
  display.printf("Peak On: %.1f ms\n", params.peakOnMs);
  display.printf("Ramp:    %.1f ms\n", params.rampTimeMs);
  display.printf("Power:   %s\n", params.qcwPowerOn ? "ON" : "OFF");
  display.printf("Mode:    %s\n", params.noQcwMode ? "NO-QCW CV" : "PULSED");
  display.display();

  // Screen 4: ICP [constant voltage, repetition frequency]
  tcaSelect(OLED_CH_ICP);
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("== ICP / BUS =="));
  display.printf("CV Volt: %.1f V\n", params.cvVoltage);
  display.printf("PRF:     %.1f Hz\n", params.prfHz);
  display.printf("ICP1/2:  %d / %d\n", params.icp1Enable, params.icp2Enable);
  display.printf("Bypass:  %s\n", params.icpBypass ? "EXT PSU" : "INT");
  display.display();
}

// ============================================================================
// 7. SETUP & MAIN LOOP
// ============================================================================

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Initialize Safety & Switches
  pinMode(PIN_ESTOP, INPUT_PULLUP);
  pinMode(PIN_KEY_SWITCH, INPUT_PULLUP);
  pinMode(PIN_SW_QCW_PWR, INPUT_PULLUP);
  pinMode(PIN_SW_NO_QCW, INPUT_PULLUP);
  pinMode(PIN_SW_ICP1_EN, INPUT_PULLUP);
  pinMode(PIN_SW_ICP2_EN, INPUT_PULLUP);
  pinMode(PIN_SW_ICP_BYP, INPUT_PULLUP);
  pinMode(PIN_SW_CCP_EN, INPUT_PULLUP);
  pinMode(PIN_SW_CCP_CW, INPUT_PULLUP);

  // Initialize Digital Outputs
  pinMode(PIN_ICP1_OUT, OUTPUT);
  pinMode(PIN_ICP2_OUT, OUTPUT);
  pinMode(PIN_CCP_OUT, OUTPUT);
  pinMode(PIN_LED_ARMED, OUTPUT);
  pinMode(PIN_LED_ESTOP, OUTPUT);
  pinMode(PIN_LED_QCW, OUTPUT);
  pinMode(PIN_LED_ICP, OUTPUT);
  pinMode(PIN_LED_CCP, OUTPUT);

  // Initialize QCW Buck PWM
  ledcSetup(PWM_CHANNEL, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttachPin(PIN_QCW_PWM, PWM_CHANNEL);
  killAllOutputs();

  // Initialize all 4 OLEDs on TCA9548A channels 0-3
  for (uint8_t ch = 0; ch < 4; ch++) {
    tcaSelect(ch);
    display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
    display.clearDisplay();
    display.display();
  }

  lastCycleStartUs = micros();
}

void loop() {
  readInputs();
  updateStateMachine();
  runOutputs();

  // Refresh OLEDs at ~10 Hz so I2C doesn't stall pulse timing
  if (millis() - lastDisplayMs >= 100) {
    lastDisplayMs = millis();
    renderOleds();
  }
}
