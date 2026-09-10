// Falling Sphere Viscometer (FIXED UNITS + LCD)
// LCD library compatible with lcd.begin() ONLY

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x24, 16, 2);

// ---------------- USER CONSTANTS ----------------

// Thresholds
const int threshold1 = 1000;   // A1 beam BROKEN if a1 > threshold1
const int threshold2 = 1000;   // A2 beam BROKEN if a2 > threshold2

// Distance between sensors (meters)
const float d = 0.09f;

// Sphere radius (meters)
const float r_sphere = 0.005f;

// Constants
const float g  = 9.81f;
const float Pi = 3.141592654f;

// Sphere mass (kg)
const float m_sphere = 0.00700f;

// Syrup mass + volume
const float m_syrup = 0.127f;
const float V_syrup = 0.000080f;

// Button pin
const int buttonPin = 12;
// --------------------------------------------------

// Computed density
float rho_syrup = 0.0f;

// State machine
enum State { WAIT_T1, WAIT_T2 };
State state = WAIT_T1;

// Button toggle
bool armed = false;
bool lastButtonState = HIGH;

// Timing
unsigned long t_start = 0;
unsigned long t_end   = 0;

// Edge detection
bool lastBroken1 = false;
bool lastBroken2 = false;

// ---------- LCD helper ----------
void lcdShow(const char* l1, const char* l2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(l1);
  lcd.setCursor(0, 1);
  lcd.print(l2);
}

void setup() {
  Serial.begin(9600);
  pinMode(buttonPin, INPUT_PULLUP);

  // I2C + LCD init (MATCHES your working example)
  Wire.begin();
  lcd.begin();
  lcd.backlight();

  lcdShow("DISARMED", "Press Button");

  // Density calculation
  rho_syrup = m_syrup / V_syrup;

  Serial.println("=== Falling Sphere Viscometer ===");
  Serial.print("rho_syrup (kg/m^3): ");
  Serial.println(rho_syrup, 2);
}

void loop() {
  // ---------- BUTTON ----------
  bool buttonState = digitalRead(buttonPin);

  if (buttonState == LOW && lastButtonState == HIGH) {
    armed = !armed;

    if (armed) {
      state = WAIT_T1;
      lastBroken1 = false;
      lastBroken2 = false;
      lcdShow("ARMED", "Waiting A1/A2");
      Serial.println("ARMED");
    } else {
      lcdShow("DISARMED", "Press Button");
      Serial.println("DISARMED");
    }
    delay(250);
  }
  lastButtonState = buttonState;

  if (!armed) return;

  // ---------- READ SENSORS ----------
  int a1 = analogRead(A1);
  int a2 = analogRead(A2);

  bool broken1 = (a1 > threshold1);
  bool broken2 = (a2 > threshold2);

  bool trig1 = (broken1 && !lastBroken1);
  bool trig2 = (broken2 && !lastBroken2);

  lastBroken1 = broken1;
  lastBroken2 = broken2;

  // ---------- STATE MACHINE ----------
  if (state == WAIT_T1 && trig1) {
    t_start = millis();
    state = WAIT_T2;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("A1 Triggered");
    lcd.setCursor(0, 1);
    lcd.print("t0=");
    lcd.print(t_start);

    Serial.println("A1 TRIGGERED");
    delay(30);
  }

  if (state == WAIT_T2 && trig2) {
    t_end = millis();

    unsigned long dt_ms = t_end - t_start;
    float dt_s = dt_ms / 1000.0f;

    if (dt_s <= 0.0f) {
      lcdShow("ERROR", "dt <= 0");
      Serial.println("ERROR: dt <= 0");
    } else {
      // Velocity
      float v = d / dt_s;

      // Sphere volume
      float V_sphere = (4.0f * Pi * r_sphere * r_sphere * r_sphere) / 3.0f;

      // Effective mass
      float m_effective = m_sphere - (rho_syrup * V_sphere);

      if (m_effective <= 0.0f) {
        lcdShow("ERROR", "Density issue");
        Serial.println("ERROR: m_effective <= 0");
      } else {
        // Viscosity
        float mu = g * m_effective / (6.0f * Pi * r_sphere * v);

        // ---------- LCD RESULT ----------
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("mu=");
        lcd.print(mu, 2);
        lcd.print(" Pa.s");

        lcd.setCursor(0, 1);
        lcd.print("v=");
        lcd.print(v, 2);
        lcd.print(" dt=");
        lcd.print(dt_ms);

        // ---------- SERIAL ----------
        Serial.println("----------------------------");
        Serial.print("dt (ms): "); Serial.println(dt_ms);
        Serial.print("v (m/s): "); Serial.println(v, 6);
        Serial.print("mu (Pa.s): "); Serial.println(mu, 6);
        Serial.println("----------------------------");
      }
    }

    armed = false;
    state = WAIT_T1;

   
  }

  delay(5);
}
