#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SS_PIN 10
#define RST_PIN 9
#define BUZZER_PIN 8
#define SERVO_PIN 6
#define LED_MERAH 4
#define LED_KUNING 5

MFRC522 mfrc522(SS_PIN, RST_PIN);
Servo myServo;
LiquidCrystal_I2C lcd(0x27, 16, 2); // Kalau LCD blank, ganti jadi 0x3F

String kartuTerdaftar = "A1 B2 C3 D4";
bool pintuTerkunci = true;

void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  // Awal: Terkunci, Merah nyala
  digitalWrite(LED_MERAH, HIGH);
  digitalWrite(LED_KUNING, LOW);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Smart Lock Siap");
  lcd.setCursor(0, 1); lcd.print("Tempel Kartu...");
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  String uidKartu = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    uidKartu += String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
    uidKartu += String(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) uidKartu += " ";
  }
  uidKartu.toUpperCase();
  Serial.print("UID: "); Serial.println(uidKartu);

  if (uidKartu == kartuTerdaftar) {
    if (pintuTerkunci) bukaPintu();
    else kunciPintu();
  } else {
    Serial.println("AKSES DITOLAK!");
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("AKSES DITOLAK!");
    lcd.setCursor(0, 1); lcd.print("Kartu Salah!");
    // Merah kedip 3x = Ditolak
    for(int i=0; i<3; i++){
      digitalWrite(LED_MERAH, HIGH); delay(200);
      digitalWrite(LED_MERAH, LOW); delay(200);
    }
    digitalWrite(LED_MERAH, HIGH); // Balik ke terkunci
    bunyiGagal();
    delay(1000);
    tampilkanSiap();
  }
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  delay(500);
}

void tampilkanSiap() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Smart Lock Siap");
  lcd.setCursor(0, 1); lcd.print("Tempel Kartu...");
}

void bukaPintu() {
  myServo.write(90); pintuTerkunci = false;
  digitalWrite(LED_MERAH, LOW);
  digitalWrite(LED_KUNING, HIGH); // Kuning nyala = Terbuka
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("DIIZINKAN :)");
  lcd.setCursor(0, 1); lcd.print("Pintu Terbuka");
  digitalWrite(BUZZER_PIN, HIGH); delay(500); digitalWrite(BUZZER_PIN, LOW);
  delay(2000);
  tampilkanSiap();
}

void kunciPintu() {
  myServo.write(0); pintuTerkunci = true;
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_MERAH, HIGH); // Merah nyala lagi = Terkunci
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Pintu Terkunci");
  lcd.setCursor(0, 1); lcd.print("Sampai Jumpa!");
  for(int i=0; i<2; i++){ digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW); delay(200); }
  delay(2000);
  tampilkanSiap();
}

void bunyiGagal() {
  for(int i=0; i<3; i++){ digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW); delay(200); }
}
