// Portfolio bench build: load commands are printed over serial.
// Physical load outputs remain inputs. Use an isolated low-voltage fixture.
// Keep the public build offline unless a local test configuration is supplied.
#ifndef PORTFOLIO_ENABLE_NETWORK
#define PORTFOLIO_ENABLE_NETWORK 0
#endif
#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_BLYNK_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

static void recordLoadCommand(uint8_t pin, uint8_t request) {
  static bool seen[64] = {};
  static uint8_t previous[64] = {};
  if (pin >= 64 || (seen[pin] && previous[pin] == request)) return;
  seen[pin] = true;
  previous[pin] = request;
  Serial.print("Load request on GPIO ");
  Serial.print(pin);
  Serial.print(": ");
  Serial.println(request);
}


char ssid[] = "YOUR_SSID";
char pass[] = "YOUR_PASS";

// ─── Pin Definitions ───────────────────────────
#define RELAY1      2    // EV / Vehicle Charging
#define RELAY2      4    // Battery → Inverter (backup power)
#define RELAY3      5    // Extra (manual)
#define VOLTAGE_PIN 34   // 12V WAPDA supply voltage sensor

// ─── Thresholds (Hysteresis) ───────────────────
#define WAPDA_ON_THRESHOLD  9.0   // Voltage > 9V = WAPDA ON
#define WAPDA_OFF_THRESHOLD 8.0   // Voltage < 8V = WAPDA OFF

// ─── State Variables ───────────────────────────
bool evChargeEnabled = false;  // V2: EV charging button
bool priorityFlag    = false;  // V1: Battery backup priority
bool relay3State     = false;  // V3: Extra relay
bool isWAPDA_ON      = false;  // Current WAPDA status

float supplyVoltage = 0.0;

BlynkTimer timer;

// ─── ADC Averaging (Noise Fix) ─────────────────
int readADCAverage(int pin, int samples = 40) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return sum / samples;
}

// ─── Blynk Connect Handler ─────────────────────
// Yeh ZARURI hai: reconnect par server ki saved state sync karta hai
// Agar priority server par ON saved thi to yahan sync hogi properly
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V1);  // Priority
  Blynk.syncVirtual(V2);  // EV charge button
  Blynk.syncVirtual(V3);  // Extra relay
}

// ─── Blynk Virtual Pin Handlers ────────────────
BLYNK_WRITE(V1) {
  priorityFlag = param.asInt();
  Serial.print("Priority Flag Updated: ");
  Serial.println(priorityFlag ? "ON" : "OFF");
}

BLYNK_WRITE(V2) {
  // Sirf state store karo — systemLogic relay control karega
  // V2 ab khud OFF nahi hoga (bug fix)
  evChargeEnabled = param.asInt();
  Serial.print("EV Charge Button: ");
  Serial.println(evChargeEnabled ? "ON" : "OFF");
}

BLYNK_WRITE(V3) {
  relay3State = param.asInt();
  recordLoadCommand(RELAY3, relay3State ? LOW : HIGH);
}

// ─── Status Update to Blynk App ────────────────
void updateBlynkDisplay() {
  String status = "";

  if (isWAPDA_ON) {
    status = "WAPDA: ON";
    status += evChargeEnabled ? " | EV: ON" : " | EV: OFF";
  } else {
    status = "WAPDA: OFF";
    status += priorityFlag ? " | Battery: Inverter ON" : " | Inverter: OFF";
  }

  status += " | " + String(supplyVoltage, 1) + "V";

  Blynk.virtualWrite(V0, status);
  Blynk.virtualWrite(V4, supplyVoltage);
}

// ─── Main System Logic (1 second interval) ─────
void systemLogic() {

  // 1. Voltage Reading with Averaging
  int rawADC = readADCAverage(VOLTAGE_PIN, 40);
  supplyVoltage = (rawADC / 4095.0) * 25.0;

  // 2. Hysteresis: WAPDA status stable rakhna
  if (!isWAPDA_ON && supplyVoltage > WAPDA_ON_THRESHOLD) {
    isWAPDA_ON = true;
    
    // NEW ADDITION: Auto-enable EV charging when WAPDA connects
    evChargeEnabled = true;
    Blynk.virtualWrite(V2, 1); // Sync app button
    
    Serial.println(">>> WAPDA DETECTED - Switching to Grid Power");
  } else if (isWAPDA_ON && supplyVoltage < WAPDA_OFF_THRESHOLD) {
    isWAPDA_ON = false;
    Serial.println(">>> WAPDA LOST - Checking Priority...");
  }

  // 3. Serial Monitor
  Serial.println("================================");
  Serial.print("Supply Voltage : "); Serial.print(supplyVoltage, 2); Serial.println(" V");
  Serial.print("WAPDA Status   : "); Serial.println(isWAPDA_ON ? "ON" : "OFF");
  Serial.print("Priority (V1)  : "); Serial.println(priorityFlag ? "ON" : "OFF");
  Serial.print("EV Enable (V2) : "); Serial.println(evChargeEnabled ? "ON" : "OFF");
  Serial.println("--------------------------------");

  // 4. Relay Control Logic
  if (isWAPDA_ON) {
    // ════ WAPDA ON ════
    // Battery relay band — WAPDA inverter ko power de raha hai
    recordLoadCommand(RELAY2, HIGH);
    Serial.println("Inverter Power : WAPDA (Battery relay OFF)");

    // EV charging: V2 button se control
    if (evChargeEnabled) {
      recordLoadCommand(RELAY1, LOW);
      Serial.println("EV Charging    : ON");
      // NEW ADDITION: Custom Serial Message
      Serial.println("Status         : WAPDA connected EV charging ON"); 
    } else {
      recordLoadCommand(RELAY1, HIGH);
      Serial.println("EV Charging    : OFF");
    }

  } else {
    // ════ WAPDA OFF ════
    // EV charging bilkul band — koi input power nahi
    recordLoadCommand(RELAY1, HIGH);
    Serial.println("EV Charging    : FORCED OFF (No WAPDA)");
    // NEW ADDITION: Custom Serial Message
    Serial.println("Status         : WAPDA OFF EV ready for inverter backup"); 

    // *** PRIORITY CHECK — YEH HAI ASLI FIX ***
    // Battery sirf tab inverter ko power degi jab V1 ON ho
    if (priorityFlag) {
      recordLoadCommand(RELAY2, LOW);
      Serial.println("Inverter Power : BATTERY BACKUP (Priority ON)");
    } else {
      recordLoadCommand(RELAY2, HIGH);
      Serial.println("Inverter Power : OFF (Priority NOT set)");
    }
  }

  Serial.println("================================\n");

  // 5. Update Blynk App Display
  updateBlynkDisplay();
}

// ─── Setup ─────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(RELAY1, INPUT);
  pinMode(RELAY2, INPUT);
  pinMode(RELAY3, INPUT);

  // Safe state: sab relays band
  recordLoadCommand(RELAY1, HIGH);
  recordLoadCommand(RELAY2, HIGH);
  recordLoadCommand(RELAY3, HIGH);

  Serial.println("System starting...");
  if (PORTFOLIO_ENABLE_NETWORK) { Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass); }

  timer.setInterval(1000L, systemLogic);
}

// ─── Loop ──────────────────────────────────────
void loop() {
  if (PORTFOLIO_ENABLE_NETWORK) { Blynk.run(); }
  timer.run();
}