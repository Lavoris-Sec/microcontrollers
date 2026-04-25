#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <RF24.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static const uint8_t OLED_WIDTH = 128;
static const uint8_t OLED_HEIGHT = 64;
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

RF24 radio(4, 5); // CE, CSN
const byte PIPE_ADDR[6] = "00001";

enum MessageType : uint8_t {
  MSG_SYSTEM_OK = 0,
  MSG_ALARM = 1,
  MSG_USER = 2,
  MSG_BEAM_RESTORED = 3
};

struct Packet {
  uint8_t type;
  uint16_t ldrValue;
  char userId[17];
};

String line1 = "BOOT...";
String line2 = "";
uint32_t lastRxMs = 0;

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Guard System");
  display.println("----------------");
  display.println(line1);
  display.println(line2);

  display.println();
  display.print("Last RX: ");
  if (lastRxMs == 0) {
    display.println("never");
  } else {
    display.print((millis() - lastRxMs) / 1000);
    display.println("s ago");
  }

  display.display();
}

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
    while (true) { delay(1000); }
  }

  display.clearDisplay();
  display.display();

  SPI.begin(18, 19, 23); // SCK, MISO, MOSI for ESP32

  if (!radio.begin()) {
    line1 = "NRF24 FAIL";
    line2 = "Check wiring";
    drawScreen();
    while (true) { delay(1000); }
  }

  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(108);
  radio.openReadingPipe(1, PIPE_ADDR);
  radio.startListening();

  line1 = "SYSTEM OK";
  line2 = "Waiting Node B...";
  drawScreen();
}

void loop() {
  if (radio.available()) {
    Packet p{};
    radio.read(&p, sizeof(p));
    lastRxMs = millis();

    switch (p.type) {
      case MSG_SYSTEM_OK:
        line1 = "SYSTEM OK";
        line2 = "LDR: " + String(p.ldrValue);
        break;

      case MSG_ALARM:
        line1 = "ALARM! BEAM LOST";
        line2 = "LDR: " + String(p.ldrValue);
        break;

      case MSG_BEAM_RESTORED:
        line1 = "BEAM RESTORED";
        line2 = "LDR: " + String(p.ldrValue);
        break;

      case MSG_USER:
        line1 = "USER SCANNED";
        line2 = "ID: " + String(p.userId);
        break;

      default:
        line1 = "UNKNOWN PACKET";
        line2 = "";
        break;
    }

    Serial.print("RX type=");
    Serial.print(p.type);
    Serial.print(" ldr=");
    Serial.print(p.ldrValue);
    Serial.print(" user=");
    Serial.println(p.userId);

    drawScreen();
  }
}
