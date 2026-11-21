/*
 * Thanks to 2025 FAB Controls Ltd.
 * for the help in this example
 * ...
 */

#include <Arduino.h>
#include <STM32LoRaWAN.h>
#include <TinyGPSPlus.h>
#include "secrets.h"

// LoRaWAN Modem
LoRaModem modem;

// Set appEui and appKey in secrets.h
String appEui = SECRET_APP_EUI;
String appKey = SECRET_APP_KEY;

// Obtain time stamp for build date
#define BUILD_DATE TIME_STAMP

// Eval Board LED Setup
const int ledPin1 = PA7;
const int ledPin2 = PA4;

// P1 Connector Digital Outputs / Inputs
const int PIN1 = PA1;
const int PIN2 = PA5;
const int PIN3 = PA6;
const int PIN5 = PA8;
const int PIN7 = PB6;

// Downlink command definitions
const uint8_t CMD_LED1_ON_LED2_OFF = 0xaa;
const uint8_t CMD_LED2_ON_LED1_OFF = 0xbb;
const uint8_t CMD_LEDS_ON          = 0xcc;
const uint8_t CMD_LEDS_OFF         = 0xdd;
const uint8_t CMD_REBOOT           = 0xee;

// GPS setup (PA10=RX, PA9=TX)
TinyGPSPlus gps;
HardwareSerial GPS_Serial(PA10, PA9); // RX=PA10 (connect GPS TX), TX=PA9 (optional)

// ===================== RANGE OPTIMISED SETTINGS =====================
#define APP_TX_DUTYCYCLE 120000UL   // 2 minutes
#define GPS_COLLECT_MS   10000UL    // 10 seconds
// ====================================================================

// ===================== DEFAULT LOCATION (EDIT ME) ====================
// Used when there is no valid GPS position.
// Keep in normal decimal degrees (same as TinyGPSPlus outputs).
static double DEFAULT_LAT = 51.507351;   // Example: London
static double DEFAULT_LON = -0.127758;   // Example: London
// ====================================================================

// =====================================================
// Configure radio parameters for maximum range (EU868)
void configure_for_max_range()
{
  // Lock to longest range data rate for EU868 (DR0 = SF12/125kHz)
  modem.dataRate(0);

  // Disable ADR so the network can't push you to faster DR / less range
  modem.setADR(false);

  // NOTE: Do NOT set a fixed port here anymore.
  // We select port per packet (default -> Port 1, valid GPS -> Port 2).

  // TX Power (as requested - left at 22 dBm in your original)
  modem.powerdB(22);
}

// =====================================================
// Handle LED commands from downlink
void leds(const uint8_t *control, size_t len)
{
  if (len == 0) return;

  switch (control[0])
  {
    case CMD_LED1_ON_LED2_OFF:
      Serial.println("Led 1 on, 2 Off");
      digitalWrite(ledPin1, HIGH);
      digitalWrite(ledPin2, LOW);
      break;

    case CMD_LED2_ON_LED1_OFF:
      Serial.println("Led 2 on, 1 Off");
      digitalWrite(ledPin1, LOW);
      digitalWrite(ledPin2, HIGH);
      break;

    case CMD_LEDS_ON:
      Serial.println("Led 1 on, 2 On");
      digitalWrite(ledPin1, HIGH);
      digitalWrite(ledPin2, HIGH);
      break;

    case CMD_LEDS_OFF:
      Serial.println("All LEDs Off");
      digitalWrite(ledPin1, LOW);
      digitalWrite(ledPin2, LOW);
      break;

    case CMD_REBOOT:
      Serial.println("Rebooting...");
      HAL_NVIC_SystemReset();
      break;
  }
}

// =====================================================
// Receive LoRaWAN packets
void rx_packet()
{
  int packetSize = modem.available();
  if (packetSize > 0)
  {
    uint8_t rcv[64];
    size_t len = modem.read(rcv, sizeof(rcv));

    Serial.print("Received: ");
    for (size_t j = 0; j < len; j++)
    {
      Serial.print(rcv[j], HEX);
      Serial.print(" ");
    }
    Serial.println();

    Serial.print("Downlink Port: "); Serial.println(modem.getDownlinkPort());
    Serial.print("Downlink RSSI: "); Serial.println(modem.getDownlinkRssi());
    Serial.print("Downlink SNR: ");  Serial.println(modem.getDownlinkSnr());

    leds(rcv, len);
  }
}

// =====================================================
// Send GPS location (range optimised)
// - If no valid GPS fix: send DEFAULT_LAT/DEFAULT_LON on Port 1
// - If valid GPS fix: send real GPS on Port 2
void send_gps_packet()
{
  configure_for_max_range();

  // Collect GPS data
  const unsigned long start = millis();
  while (millis() - start < GPS_COLLECT_MS) {
    while (GPS_Serial.available() > 0) {
      gps.encode(GPS_Serial.read());
    }
  }

  const bool hasFix =
    gps.location.isValid() &&
    gps.location.isUpdated() &&
    gps.satellites.isValid() &&
    gps.hdop.isValid();

  Serial.print("[GPS] Sats: ");
  if (gps.satellites.isValid()) Serial.println(gps.satellites.value());
  else Serial.println("N/A");

  double lat, lon;
  uint8_t txPort;

  if (hasFix) {
    lat = gps.location.lat();
    lon = gps.location.lng();
    txPort = 2;  // VALID GPS -> Port 2

    Serial.println("--- GPS FIX ---");
    Serial.print("Latitude : "); Serial.println(lat, 6);
    Serial.print("Longitude: "); Serial.println(lon, 6);
    Serial.print("HDOP     : "); Serial.println(gps.hdop.hdop());
  } else {
    // Fallback to default location
    lat = DEFAULT_LAT;
    lon = DEFAULT_LON;
    txPort = 1;  // DEFAULT GPS -> Port 1

    Serial.println("⚠️ No valid GPS fix. Sending DEFAULT location instead.");
    Serial.print("Default Lat: "); Serial.println(lat, 6);
    Serial.print("Default Lon: "); Serial.println(lon, 6);
  }

  // Set port for this uplink
  modem.setPort(txPort);
  Serial.print("LoRaWAN: Uplink Port = "); Serial.println(txPort);

  // Encode lat/lon into 8 bytes (scaled by 1e6)
  const int32_t lat_int = (int32_t)lround(lat * 1e6);
  const int32_t lon_int = (int32_t)lround(lon * 1e6);

  uint8_t payload[8];
  payload[0] = (lat_int >> 24) & 0xFF;
  payload[1] = (lat_int >> 16) & 0xFF;
  payload[2] = (lat_int >> 8)  & 0xFF;
  payload[3] = (lat_int)       & 0xFF;
  payload[4] = (lon_int >> 24) & 0xFF;
  payload[5] = (lon_int >> 16) & 0xFF;
  payload[6] = (lon_int >> 8)  & 0xFF;
  payload[7] = (lon_int)       & 0xFF;

  modem.beginPacket();
  modem.write((char*)payload, sizeof(payload));

  const int sent = modem.endPacket();
  if (sent == (int)sizeof(payload)) {
    Serial.println("LoRaWAN: Sent GPS packet ✅");
  } else {
    Serial.print("LoRaWAN: Failed to send ❌ (sent=");
    Serial.print(sent);
    Serial.println(")");
  }

  rx_packet();
}

// =====================================================
// Debug Header
void debug_header(String status)
{
  Serial.println("=====================================");
  Serial.println("© FAB Controls Ltd - 2025");
  Serial.println("Wurth Elektronix Oceanus Evaluation Kit");
  Serial.print("LoRaWAN Status: "); Serial.println(status);

  time_t rawtime = BUILD_DATE;
  struct tm *timeinfo = localtime(&rawtime);
  char buffer[80];
  strftime(buffer, sizeof(buffer), "%d %B %Y ", timeinfo);
  Serial.print("Build Date: ");
  Serial.println(buffer);

  Serial.print("Device EUI: ");
  Serial.println(modem.deviceEUI());
  Serial.println("=====================================\n");
}

// =====================================================
// Setup
void setup()
{
  Serial.begin(115200);
  delay(20);

  GPS_Serial.begin(9600);

  pinMode(ledPin1, OUTPUT);
  pinMode(ledPin2, OUTPUT);
  pinMode(PIN1, OUTPUT);
  pinMode(PIN2, OUTPUT);
  pinMode(PIN3, OUTPUT);
  pinMode(PIN5, OUTPUT);
  pinMode(PIN7, OUTPUT);

  if (!modem.begin(EU868)) {
    Serial.println("Failed to start LoRaWAN modem");
    while (1);
  }

  if (modem.joinOTAA(appEui, appKey)) {
    debug_header("Network Joined");
    configure_for_max_range();
  } else {
    debug_header("Join Failed");
    while (1);
  }
}

// =====================================================
// Main Loop
void loop()
{
  send_gps_packet();
  delay(APP_TX_DUTYCYCLE);
}
