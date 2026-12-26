#include <Keypad.h> 
#include <LiquidCrystal.h>
#include <limits.h>
#include <EEPROM.h>
#define LCD_Backlight 4

// Alamat EEPROM untuk menyimpan setting putaran A dan B
const int EE_ADDR_MAGIC = 0;   // 1 byte penanda data valid
const int EE_ADDR_A     = 1;   // int (2 byte)
const int EE_ADDR_B     = 3;   // int (2 byte)
const byte EE_MAGIC     = 0xA5;

// Pin konfigurasi
const int motorPin = A1;
const int startButtonPin = 2;
const int irSensorPin = 3;
const int outputPin = A3;
const int switchPin = A2;

volatile int count = 0;

// ===== Filter anti-noise (listrik liar) untuk sensor IR =====
// Sinyal harus stabil LOW selama IR_STABLE_US agar dihitung, lalu harus
// kembali stabil HIGH dulu sebelum hitungan berikutnya diterima (hysteresis).
// Spike/noise pendek dari motor/relay akan diabaikan.
const byte          IR_SAMPLES        = 5;      // jumlah sampel pengecekan
const unsigned int  IR_SAMPLE_GAP_US  = 100;    // jeda antar sampel (5 x 100us = 0.5ms)
// Jarak minimum antar hitungan. 20ms = maks 50 putaran/detik (3000 RPM).
// Naikkan bila putaran lambat & masih ada hitungan ganda.
const unsigned long IR_MIN_INTERVAL_US = 20000UL;
volatile bool       irArmed           = true;   // siap hitung (sinyal sudah HIGH lagi)
volatile unsigned long lastCountMicros = 0;
int targetTurnsA = 0;
int targetTurnsB = 0;
bool motorRunning = false;
bool keypadLocked = false;
bool inputModeA = false;
bool inputModeB = false;

enum Phase { PHASE_IDLE, PHASE_A, PHASE_B, DONE };
Phase currentPhase = PHASE_IDLE;

bool processCompleted = false;

LiquidCrystal lcd(14, 15, 16, 17, 18, 19);

// Keypad setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {12, 11, 10, 9};
byte colPins[COLS] = {8, 7, 6, 5};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  pinMode(motorPin, OUTPUT); digitalWrite(motorPin, LOW);
  pinMode(startButtonPin, INPUT_PULLUP);
  pinMode(irSensorPin, INPUT_PULLUP);
  pinMode(outputPin, OUTPUT);
  pinMode(switchPin, INPUT_PULLUP);

  analogWrite(LCD_Backlight, 100);
  lcd.begin(16, 2);
  Serial.begin(9600);

  lcd.setCursor(0,0); lcd.print("Motor Controller");
  lcd.setCursor(0,1); lcd.print("Starting......");
  delay(2000);

  lcd.clear(); lcd.setCursor(0,0); lcd.print("Koding Februari");
  lcd.setCursor(0,1); lcd.print("2025 Ver.1");
  delay(2000);

  lcd.clear(); lcd.setCursor(0,0); lcd.print("Created by AGUSF");
  delay(2000);

  lcd.clear(); lcd.setCursor(0,0); lcd.print("Mesin Siap");
  lcd.setCursor(0,1); lcd.print("Masukan Putaran");
  delay(2000);

  lcd.clear(); lcd.setCursor(0,0); lcd.print("Set A:   B:  ");

  // Muat setting A dan B terakhir dari EEPROM
  if (loadTargetsFromEEPROM()) {
    keypadLocked = true;   // langsung siap Start tanpa input ulang
    lcd.setCursor(6, 0); lcd.print(targetTurnsA);
    lcd.setCursor(12, 0); lcd.print(targetTurnsB);
    lcd.setCursor(0, 1); lcd.print("Loaded & Locked ");
  }

  irArmed = (digitalRead(irSensorPin) == HIGH);
  attachInterrupt(digitalPinToInterrupt(irSensorPin), countTurns, CHANGE);
}

// Cek apakah pin stabil di level tertentu selama beberapa sampel
bool irStableAt(int level) {
  for (byte i = 0; i < IR_SAMPLES; i++) {
    if (digitalRead(irSensorPin) != level) return false;
    delayMicroseconds(IR_SAMPLE_GAP_US);
  }
  return true;
}

void countTurns() {
  if (irStableAt(LOW)) {
    unsigned long now = micros();
    if (irArmed && (now - lastCountMicros >= IR_MIN_INTERVAL_US)) {
      count++;
      lastCountMicros = now;
    }
    irArmed = false;               // tunggu sinyal HIGH lagi
  } else if (irStableAt(HIGH)) {
    irArmed = true;                // sinyal sudah benar-benar kembali HIGH
  }
  // selain itu: noise/spike pendek -> diabaikan
}

// Baca/reset counter secara atomic (int 2 byte bisa terpotong oleh interrupt)
int getCount() {
  noInterrupts(); int c = count; interrupts();
  return c;
}

void resetCount() {
  noInterrupts(); count = 0; interrupts();
}

// Pin dianggap ditekan hanya jika stabil LOW selama stableMs
bool stableLow(int pin, unsigned int stableMs) {
  unsigned long t0 = millis();
  while (millis() - t0 < stableMs) {
    if (digitalRead(pin) != LOW) return false;
  }
  return true;
}

bool debounceButton(int pin) {
  static unsigned long lastPress = 0;
  if (digitalRead(pin) == LOW && millis() - lastPress > 200 && stableLow(pin, 30)) {
    lastPress = millis();
    return true;
  }
  return false;
}

void loop() {
  // Switch stop: harus stabil LOW 10ms agar spike tidak menghentikan motor
  if (digitalRead(switchPin) == LOW && stableLow(switchPin, 10)) {
    stopMotor();
    return;
  }

  // Tombol start ditekan
  if (debounceButton(startButtonPin) && !motorRunning && keypadLocked) {
    currentPhase = PHASE_A;
    resetCount();
    startMotor();
    processCompleted = false;
  }

  // Proses counting saat motor aktif
  if (motorRunning) {
    int c = getCount();
    lcd.setCursor(0, 1);
    lcd.print("Turns: ");
    lcd.print(c);
    lcd.print("    ");

    if (currentPhase == PHASE_A && c >= targetTurnsA) {
      stopMotor();
      delay(300);
      resetCount();
      currentPhase = PHASE_B;
      startMotor();
    } else if (currentPhase == PHASE_B && c >= targetTurnsB) {
      stopMotor();
      currentPhase = DONE;
      processCompleted = true;
    }
  }

  char key = keypad.getKey();
  if (key != NO_KEY) {
    if (key == 'A') {
      inputModeA = true; inputModeB = false;
      targetTurnsA = 0;
      lcd.setCursor(0, 1); lcd.print("Input A Mode: ON ");
    } else if (key == 'B') {
      inputModeB = true; inputModeA = false;
      targetTurnsB = 0;
      lcd.setCursor(0, 1); lcd.print("Input B Mode: ON ");
    }

    if (inputModeA && isDigit(key)) {
      targetTurnsA = targetTurnsA * 10 + (key - '0');
      lcd.setCursor(6, 0); lcd.print(targetTurnsA);
    } else if (inputModeB && isDigit(key)) {
      targetTurnsB = targetTurnsB * 10 + (key - '0');
      lcd.setCursor(12, 0); lcd.print(targetTurnsB);
    }

    if (key == '#') {
      if (targetTurnsA > 0 && targetTurnsB > 0) {
        keypadLocked = true;
        inputModeA = false;
        inputModeB = false;
        saveTargetsToEEPROM();
        lcd.setCursor(0, 1); lcd.print("Locked & Saved    ");
      } else {
        lcd.setCursor(0, 1); lcd.print("Set turns first   ");
      }
    }

    if (key == '*') {
      targetTurnsA = 0; targetTurnsB = 0;
      keypadLocked = false;
      inputModeA = false; inputModeB = false;
      currentPhase = PHASE_IDLE;
      processCompleted = false;
      lcd.setCursor(6, 0); lcd.print("0    ");
      lcd.setCursor(12, 0); lcd.print("0    ");
      lcd.setCursor(0, 1); lcd.print("Set A:    B:      ");
    }
  }
}

// Simpan A dan B ke EEPROM. EEPROM.put hanya menulis byte yang berubah,
// jadi tidak memboroskan umur EEPROM bila nilainya sama.
void saveTargetsToEEPROM() {
  EEPROM.put(EE_ADDR_A, targetTurnsA);
  EEPROM.put(EE_ADDR_B, targetTurnsB);
  EEPROM.update(EE_ADDR_MAGIC, EE_MAGIC);
}

// Baca A dan B dari EEPROM. Kembali true bila data valid.
bool loadTargetsFromEEPROM() {
  if (EEPROM.read(EE_ADDR_MAGIC) != EE_MAGIC) return false;
  int a, b;
  EEPROM.get(EE_ADDR_A, a);
  EEPROM.get(EE_ADDR_B, b);
  if (a <= 0 || b <= 0) return false;
  targetTurnsA = a;
  targetTurnsB = b;
  return true;
}

void startMotor() {
  digitalWrite(motorPin, HIGH);

  if (currentPhase == PHASE_A) {
    digitalWrite(outputPin, HIGH); // ON hanya di Mode A
  } else {
    digitalWrite(outputPin, LOW);  // OFF di Mode B
  }

  motorRunning = true;
  lcd.setCursor(0, 1);
  lcd.print("Turns: 0            ");
  resetCount();
}


void stopMotor() {
  digitalWrite(motorPin, LOW);
  digitalWrite(outputPin, LOW);
  motorRunning = false;
  lcd.setCursor(0, 1); lcd.print("Motor Stopped ");
}
