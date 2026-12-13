#include <SPI.h>
#include <Servo.h>
#include <Keypad.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>

const byte rowCount = 4;
const byte columnCount = 4;
const uint8_t rfidSelectPin = 53;
const uint8_t rfidResetPin = 9;
const uint8_t servoPin = A3;
const uint8_t buzzerPin = A4;
const uint8_t greenLedPin = A5;
const uint8_t maxCodeLength = 8;
const int boltOutAngle = 60;
const int boltInAngle = 150;

String myPIN = "1337";
String myCard = "04 A3 1B 22";

char keyMap[rowCount][columnCount] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[rowCount] = {4, 5, 6, 7};
byte columnPins[columnCount] = {8, A0, A1, A2};

Keypad keypad = Keypad(makeKeymap(keyMap), rowPins, columnPins, rowCount, columnCount);
MFRC522 reader(rfidSelectPin, rfidResetPin);
Servo bolt;
LiquidCrystal_I2C lcd(0x27, 16, 2);

String typedCode = "";

String readCardId() {
  String id = "";
  for (byte i = 0; i < reader.uid.size; i++) {
    if (i > 0) {
      id += ' ';
    }
    if (reader.uid.uidByte[i] < 0x10) {
      id += '0';
    }
    id += String(reader.uid.uidByte[i], HEX);
  }
  id.toUpperCase();
  return id;
}

void showReady() {
  typedCode = "";
  lcd.clear();
  lcd.print("Smart Lock");
  lcd.setCursor(0, 1);
  lcd.print("Card or code");
}

void showMasked() {
  lcd.clear();
  lcd.print("Enter code:");
  lcd.setCursor(0, 1);
  for (unsigned int i = 0; i < typedCode.length(); i++) {
    lcd.print('*');
  }
}

void grantAccess() {
  lcd.clear();
  lcd.print("Welcome!");
  digitalWrite(greenLedPin, HIGH);
  tone(buzzerPin, 2000, 200);
  bolt.write(boltInAngle);
  delay(5000);
  bolt.write(boltOutAngle);
  digitalWrite(greenLedPin, LOW);
  showReady();
}

void denyAccess() {
  lcd.clear();
  lcd.print("Access denied");
  tone(buzzerPin, 200, 1000);
  delay(1500);
  showReady();
}

bool cardDetected() {
  return reader.PICC_IsNewCardPresent() && reader.PICC_ReadCardSerial();
}

void handleCard() {
  String cardId = readCardId();
  reader.PICC_HaltA();
  reader.PCD_StopCrypto1();

  if (cardId == myCard) {
    grantAccess();
  } else {
    denyAccess();
  }
}

void handleKey(char key) {
  if (key == '#') {
    if (typedCode == myPIN) {
      grantAccess();
    } else {
      denyAccess();
    }
  } else if (key == '*') {
    showReady();
  } else if (key >= '0' && key <= '9' && typedCode.length() < maxCodeLength) {
    typedCode += key;
    showMasked();
  }
}

void setup() {
  pinMode(greenLedPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  SPI.begin();
  reader.PCD_Init();
  lcd.init();
  lcd.backlight();
  bolt.attach(servoPin);
  bolt.write(boltOutAngle);
  showReady();
}

void loop() {
  if (cardDetected()) {
    handleCard();
    return;
  }

  char key = keypad.getKey();
  if (key) {
    handleKey(key);
  }
}
