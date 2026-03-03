#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <WiFi.h>
#include <LiquidCrystal.h>

// ================= LCD =================
// RS, EN, D4, D5, D6, D7
LiquidCrystal lcd(25, 26, 27, 14, 32, 13);

// ================= nRF24L01 =================
#define CE_PIN  16
#define CSN_PIN 17
RF24 radio(CE_PIN, CSN_PIN);

const byte address[6] = "00001";

// ================= Wi-Fi =================
const char* ssid     = "Aram_2G";
const char* password = "aram2000";
WiFiServer server(80);

// ================= RF State =================
uint8_t receivedState = 0;
String receivedMsg = "No data yet";

void setup() {
  Serial.begin(115200);

  // LCD init
  lcd.begin(16, 2);
  lcd.print("Receiver Start");

  // nRF24 init
  SPI.begin(18, 19, 23, CSN_PIN);

   radio.begin();
  radio.openReadingPipe(0, address);
  radio.setPALevel(RF24_PA_MIN);
  radio.startListening();

  // Wi-Fi init
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  Serial.println(WiFi.localIP());

  lcd.clear();
  lcd.print("WiFi Ready");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());

  server.begin();
}

void loop() {

  // ---------- RF RECEIVE ----------
  if (radio.available()) {
    radio.read(&receivedState, sizeof(receivedState));

    receivedMsg = (receivedState == 1) ? "HIGH" : "LOW";

    Serial.print("RF State: ");
    Serial.println(receivedState);

    lcd.clear();
    lcd.print("Input State:");
    lcd.setCursor(0, 1);
    lcd.print(receivedMsg);
  }

//Web Server
  WiFiClient client = server.available();
if (client) {
  unsigned long t0 = millis();
  String req = "";

  while (client.connected() && millis() - t0 < 200) {
    while (client.available()) {
      char c = client.read();
      req += c;
      if (req.endsWith("\r\n\r\n")) goto GOT_REQ;
    }
    delay(1);
  }

GOT_REQ:
  bool isState = req.indexOf("GET /state ") >= 0;

  client.println("HTTP/1.1 200 OK");
  client.println(isState ? "Content-type:text/plain" : "Content-type:text/html");
  client.println("Connection: close");
  client.println();

  if (isState) {
    client.print(receivedMsg);              // "HIGH" / "LOW"
  } else {
    client.println("<!DOCTYPE html><html><head>");
    client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
    client.println("</head><body>");
    client.println("<h2>nRF24 Receiver</h2>");
    client.println("<p><b>Input State:</b> <span id='s'>...</span></p>");
    client.println("<script>");
    client.println("async function upd(){");
    client.println("  const r = await fetch('/state');");
    client.println("  document.getElementById('s').textContent = await r.text();");
    client.println("}");
    client.println("setInterval(upd, 200); upd();");
    client.println("</script>");
    client.println("</body></html>");
  }

  client.stop();
}
}