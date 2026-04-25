#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10, 1000000); // CE, CSN, slow SPI for stability on Nano
const byte PIPE_ADDR[6] = "00001";

static const uint8_t LDR_PIN = A0;

enum MessageType : uint8_t {
  MSG_SYSTEM_OK = 0,
  MSG_ALARM = 1,
  MSG_USER = 2, // reserved, not used in this build
  MSG_BEAM_RESTORED = 3
};

struct Packet {
  uint8_t type;
  uint16_t ldrValue;
  char userId[17];
};

bool alarmActive = false;
uint16_t baseline = 0;
uint16_t threshold = 0;
uint16_t hysteresis = 25;
uint32_t breakStartMs = 0;
uint32_t restoreStartMs = 0;
uint32_t lastOkSentMs = 0;

static const uint16_t BREAK_DEBOUNCE_MS = 200;
static const uint16_t RESTORE_DEBOUNCE_MS = 300;
static const uint16_t OK_PERIOD_MS = 3000;

void sendPacket(uint8_t type, uint16_t ldr) {
  Packet p = {};
  p.type = type;
  p.ldrValue = ldr;
  p.userId[0] = '\0';

  radio.stopListening();
  bool ok = radio.write(&p, sizeof(p));
  radio.startListening();

  Serial.print("TX type=");
  Serial.print(type);
  Serial.print(" ldr=");
  Serial.print(ldr);
  Serial.print(" result=");
  Serial.println(ok ? "OK" : "FAIL");
}

uint16_t readLdrFiltered() {
  uint32_t sum = 0;
  const uint8_t samples = 8;
  for (uint8_t i = 0; i < samples; i++) {
    sum += analogRead(LDR_PIN);
    delay(2);
  }
  return (uint16_t)(sum / samples);
}

void calibrateLdr() {
  Serial.println("Calibrating LDR (keep laser ON)...");
  uint32_t sum = 0;
  const uint16_t samples = 200;
  for (uint16_t i = 0; i < samples; i++) {
    sum += analogRead(LDR_PIN);
    delay(5);
  }

  baseline = (uint16_t)(sum / samples);
  threshold = (uint16_t)(baseline * 0.70f);
  uint16_t calc = baseline / 20;
  hysteresis = (calc > 20) ? calc : 20;

  Serial.print("baseline=");
  Serial.print(baseline);
  Serial.print(" threshold=");
  Serial.print(threshold);
  Serial.print(" hysteresis=");
  Serial.println(hysteresis);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  pinMode(LDR_PIN, INPUT);

  SPI.begin();
  delay(100);

  Serial.println("Guard node start...");
  bool ok = radio.begin();
  Serial.print("radio.begin() = ");
  Serial.println(ok ? "OK" : "FAIL");

  if (!ok) {
    Serial.println("NRF24 init failed");
    while (1) delay(1000);
  }

  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MIN);
  radio.setChannel(108);
  radio.openWritingPipe(PIPE_ADDR);
  radio.startListening();

  calibrateLdr();
  sendPacket(MSG_SYSTEM_OK, readLdrFiltered());
  lastOkSentMs = millis();
}

void loop() {
  uint32_t now = millis();
  uint16_t ldr = readLdrFiltered();

  if (!alarmActive) {
    if (ldr < threshold) {
      if (breakStartMs == 0) breakStartMs = now;
      if (now - breakStartMs >= BREAK_DEBOUNCE_MS) {
        alarmActive = true;
        breakStartMs = 0;
        sendPacket(MSG_ALARM, ldr);
      }
    } else {
      breakStartMs = 0;
    }
  } else {
    if (ldr > (uint16_t)(threshold + hysteresis)) {
      if (restoreStartMs == 0) restoreStartMs = now;
      if (now - restoreStartMs >= RESTORE_DEBOUNCE_MS) {
        alarmActive = false;
        restoreStartMs = 0;
        sendPacket(MSG_BEAM_RESTORED, ldr);
      }
    } else {
      restoreStartMs = 0;
    }
  }

  if (!alarmActive && (now - lastOkSentMs >= OK_PERIOD_MS)) {
    sendPacket(MSG_SYSTEM_OK, ldr);
    lastOkSentMs = now;
  }

  delay(20);
}
