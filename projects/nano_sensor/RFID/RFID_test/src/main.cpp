#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

// Пины для Arduino Nano
#define RST_PIN         9
#define SS_PIN          10

MFRC522 mfrc522(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(9600);
  while (!Serial);    // Ждем открытия монитора порта
  SPI.begin();
  
  Serial.println("--- Инициализация RFID ---");
  mfrc522.PCD_Init();

  // ПРОВЕРКА СВЯЗИ С ЧИПОМ
  Serial.print("Статус чипа: ");
  mfrc522.PCD_DumpVersionToSerial(); 
  
  Serial.println("Приложите карту к ридеру...");
}

void loop() {
  // Если новая карта поднесена
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    
    Serial.print("UID карты:");
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
      Serial.print(mfrc522.uid.uidByte[i], HEX);
    }
    Serial.println();

    // Завершаем работу с текущей картой
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
  }
}