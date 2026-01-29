#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ===== Pins =====
#define SOIL_PIN   34
#define RAIN_PIN   25
#define RELAY_PIN  26
#define LED_PIN    27

#define SDA_PIN 21
#define SCL_PIN 22

// ===== WiFi =====
const char* ssid = " ";
const char* pass = " ";

// ===== Blynk =====
String BLYNK_TOKEN  = "tbtYu5suqQBmO48G8DqCxgQi-tAWkaGl";
String BLYNK_SERVER = "http://blynk.cloud/external/api/";

// ===== Calibration =====
const int SOIL_DRY = 3000;
const int SOIL_WET = 1200;

// ===== Thresholds =====
const int SOIL_THRESHOLD = 35;      // %
const float TEMP_THRESHOLD = 35.0; // °C

Adafruit_BMP280 bmp;

// Convert ADC → %
int percentFromAdc(int raw) {
  raw = constrain(raw, SOIL_WET, SOIL_DRY);
  return map(raw, SOIL_WET, SOIL_DRY, 100, 0);
}

// Send data to Blynk
void sendBlynk(String pin, String value) {
  HTTPClient http;
  http.begin(BLYNK_SERVER + "update?token=" + BLYNK_TOKEN + "&" + pin + "=" + value);
  http.GET();
  http.end();
}

// Read V4 (manual OFF)
bool readManualOff() {
  HTTPClient http;
  http.begin(BLYNK_SERVER + "get?token=" + BLYNK_TOKEN + "&V4");
  http.GET();
  String r = http.getString();
  http.end();

  return (r == "1");   // true = manual OFF
}

void setup() {
  Serial.begin(115200);

  pinMode(RAIN_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, HIGH);     // System ON
  digitalWrite(RELAY_PIN, HIGH);  // Pump OFF (ACTIVE-LOW)

  analogReadResolution(12);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);

  Wire.begin(SDA_PIN, SCL_PIN);
  bmp.begin(0x76);

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  Serial.println("SMART AGRO READY");
}

void loop() {

  int soilPct = percentFromAdc(analogRead(SOIL_PIN));
  bool rainDetected = (digitalRead(RAIN_PIN) == LOW);
  float temp = bmp.readTemperature();
  bool manualOff = readManualOff();   // V4

  bool pump = false;

  // ===== FINAL LOGIC =====
  if (!manualOff && !rainDetected && (soilPct < SOIL_THRESHOLD || temp > TEMP_THRESHOLD)) {
    pump = true;
  } else {
    pump = false;
  }

  // ACTIVE-LOW relay
  digitalWrite(RELAY_PIN, pump ? LOW : HIGH);

  // LED follows pump
  digitalWrite(LED_PIN, pump ? HIGH : LOW);

  // ===== Serial =====
  Serial.println("==== SMART AGRO ====");
  Serial.print("Soil %: "); Serial.println(soilPct);
  Serial.print("Temp : "); Serial.println(temp);
  Serial.print("Rain : "); Serial.println(rainDetected);
  Serial.print("ManualOff(V4): "); Serial.println(manualOff);
  Serial.print("Pump : "); Serial.println(pump);
  Serial.println("------------------");

  // ===== Blynk =====
  sendBlynk("V0", String(soilPct));
  sendBlynk("V1", String(temp));
  sendBlynk("V2", String(pump));
  sendBlynk("V3", String(rainDetected));

  delay(2000);
}
