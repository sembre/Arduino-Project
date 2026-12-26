/*
 * ========================================================================
 * BIDIRECTIONAL TWISTING COUNTER - ARDUINO UNO R3 EDITION
 * ========================================================================
 *
 * Project: Twisting_counter_maju_mundur_LCD12C_counter_UNO
 * Version: 2.0 UNO R3
 * Date: Oktober 2026
 * Author: AGUS F
 *
 * DESCRIPTION:
 * Versi Arduino Uno R3 dari Twisting Counter Ver.1.2 (Mega).
 * Motor berputar maju (Fase A) sebanyak target A, berhenti, ganti arah,
 * lalu berputar mundur (Fase B) sebanyak target B, kemudian berhenti.
 *
 * PERUBAHAN DARI VER.1.2:
 * • Pin keypad dipindah ke D6-D13 (Uno tidak punya A8-A15)
 * • Keypad terkunci total selama motor berputar
 * • Hitungan putaran hanya diproses saat motor berputar
 * • Motor dikendalikan 2 SSR: A1 = putar Fase A, A3 = putar Fase B
 * • Interlock: SSR A dan SSR B tidak pernah ON bersamaan
 * • Rem motor lewat SSR ketiga (A0): rem lepas dulu, baru motor ON;
 *   motor OFF = rem langsung mengunci (juga saat E-stop/listrik padam)
 * • Ganti arah A -> B: SSR A OFF, tunggu motor benar-benar diam, baru SSR B ON
 * • START ditolak selama motor masih berputar (sisa putaran)
 * • Emergency stop fail-safe (saklar NC), diproses sekali saat berubah
 * • Sensor putaran: modul LM393 (DO), pulsa per putaran bisa diatur
 * • ISR tanpa delay: debounce sensor berbasis micros()
 * • Pembacaan count atomik (aman dari interrupt)
 * • Tahan D 3 detik untuk reset counter (event HOLD keypad, kini berfungsi)
 * • Tombol START berbasis tepi: harus dilepas sebelum start berikutnya
 * • Counter produksi naik saat siklus SELESAI, bukan saat START
 * • Proteksi sensor: motor stop jika tidak ada pulsa selama 5 detik
 * • Input angka maksimal 4 digit tanpa overflow
 * • Target 0 = fase dilewati: A=0 -> hanya putar B, B=0 -> hanya putar A
 *   (siklus tetap dianggap selesai, counter naik, bisa START lagi)
 * • Target A/B yang dikunci (#) disimpan di EEPROM, dimuat lagi saat menyala
 * • Counter produksi disimpan di EEPROM (64 slot bergiliran agar awet)
 * • Boot counter di EEPROM: setelah BOOT_LIMIT kali menyala, START ditolak
 * • Serial Monitor 9600 baud: status lengkap, ketik '?' untuk daftar perintah
 *
 * WIRING ARDUINO UNO R3:
 * • D0, D1  : Serial (jangan dipakai)
 * • D2      : Tombol START (ke GND, pull-up internal)
 * • D3      : Modul LM393 pin DO (INT1). VCC -> 5V, GND -> GND, AO tidak dipakai
 * • D4      : TM1637 CLK
 * • D5      : TM1637 DIO
 * • D6-D9   : Keypad baris R1-R4
 * • D10-D13 : Keypad kolom C1-C4
 *             (konektor keypad 8 pin R1..R4 C1..C4 -> D6..D13 berurutan)
 * • A0      : SSR rem motor (HIGH = koil rem dialiri = rem LEPAS)
 *             Koil rem 220VAC -> pakai SSR AC (DA), sama seperti SSR A & B
 * • A1      : SSR Fase A (HIGH = motor putar arah A / maju)
 * • A2      : Emergency stop (lihat ESTOP_NC)
 * • A3      : SSR Fase B (HIGH = motor putar arah B / mundur)
 * • A4      : LCD I2C SDA
 * • A5      : LCD I2C SCL
 *
 * KEYPAD:
 * • A / B   : Pilih input target Fase A / Fase B (nilai lama dihapus)
 * • 0-9     : Ketik target putaran (0-9999, 0 = fase dilewati)
 * • #       : Kunci setting (wajib sebelum START)
 * • *       : Hapus semua setting & buka kunci
 * • C       : Tambah counter produksi manual
 * • D       : Tahan 3 detik untuk reset counter produksi
 *
 * SERIAL MONITOR (9600 baud, ketik huruf lalu Enter):
 * • S       : Status (state, target, counter, boot, sensor)
 * • E       : Isi EEPROM
 * • ?       : Bantuan
 *
 * LCD BARIS 1:  ">A:500   B:300"
 * • '>' = target yang sedang diinput
 */

#include <Keypad.h>            // 4x4 matrix keypad interface
#include <Wire.h>              // I2C communication untuk LCD
#include <LiquidCrystal_I2C.h> // I2C LCD display control
#include <TM1637Display.h>     // 7-segment display control
#include <EEPROM.h>            // Simpan setting & boot counter

// ================================================================
// KONFIGURASI MESIN (sesuaikan bila perlu)
// ================================================================

// true  = saklar emergency NC (normally closed) ke GND -> FAIL-SAFE (disarankan)
//         Normal: tertutup (LOW). Ditekan ATAU kabel putus: HIGH -> motor stop.
// false = saklar NO ke GND seperti Ver.1.2 (ditekan = LOW = stop).
//         TIDAK fail-safe: kabel putus = emergency tidak berfungsi.
const bool ESTOP_NC = true;

// SENSOR PUTARAN (modul LM393):
// PULSES_PER_REV = jumlah pulsa DO per 1 putaran poros.
//   1  = satu penanda/celah (contoh: 1 baut/magnet/lubang di poros)
//   20 = piringan encoder 20 celah (bawaan modul speed sensor LM393)
// SENSOR_EDGE = tepi pulsa yang dihitung (FALLING = DO turun HIGH -> LOW).
//   Bila hitungan tidak pas, coba RISING.
// SENSOR_DEBOUNCE_US: pulsa yang datang lebih cepat dari ini diabaikan.
//   Harus LEBIH BESAR dari lama celah melewati sensor (redam getaran LM393
//   saat celah keluar), tapi LEBIH KECIL dari jarak antar pulsa pada RPM maks:
//   jarak (us) = 60.000.000 / (RPM x PULSES_PER_REV)
//   Mesin ini: motor 1250 RPM, gearbox 1:5 -> poros output 250 RPM (240 ms/putaran)
//   30000 us: aman sampai 2000 RPM, celah boleh selebar 45 derajat di 250 RPM
//   Sensor di poros MOTOR (bukan output)? Isi PULSES_PER_REV = 5.
const uint8_t PULSES_PER_REV = 1;
const int SENSOR_EDGE = FALLING;
const unsigned long SENSOR_DEBOUNCE_US = 30000; // Jarak minimum antar pulsa
const unsigned long SENSOR_TIMEOUT_MS  = 5000;  // Tanpa pulsa selama ini -> stop (0 = nonaktif)

// SISA PUTARAN: motor dianggap DIAM bila tidak ada pulsa selama MOTOR_QUIET_MS.
//   1 celah: 500 ms = poros di bawah 120 RPM dianggap sudah diam (motor direm).
//   Naikkan bila motor masih berputar pelan saat arah dibalik.
const unsigned long MOTOR_QUIET_MS        = 500;
const unsigned long MOTOR_STOP_TIMEOUT_MS = 5000;  // Masih berputar setelah ini -> ERROR

const unsigned long REVERSE_PAUSE_MS  = 500;   // Jeda minimum kedua SSR OFF sebelum ganti arah
const unsigned long BRAKE_RELEASE_MS  = 100;   // Rem dilepas dulu selama ini sebelum motor ON
const unsigned long D_HOLD_MS         = 3000;  // Lama tahan D untuk reset counter
const unsigned long START_DEBOUNCE_MS = 50;    // Debounce tombol START
const unsigned long ESTOP_RELEASE_MS  = 300;   // E-stop harus lepas stabil selama ini
const unsigned long LCD_REFRESH_MS    = 150;   // Interval update LCD saat berputar

const uint16_t MAX_TURNS   = 9999;
const uint16_t MAX_COUNTER = 9999;

// BOOT COUNTER: setiap kali Arduino menyala, hitungan boot di EEPROM naik 1.
// Bila sudah mencapai BOOT_LIMIT, alat terkunci: START ditolak, motor tidak jalan.
const uint16_t BOOT_LIMIT = 2500;

// ================================================================
// EEPROM LAYOUT
// ================================================================

const int EE_MAGIC   = 0;      // 1 byte : penanda EEPROM sudah diinisialisasi
const int EE_BOOT    = 1;      // 2 byte : jumlah boot
const int EE_TARGETA = 3;      // 2 byte : target Fase A
const int EE_TARGETB = 5;      // 2 byte : target Fase B
const int EE_LOCKED  = 7;      // 1 byte : 1 = setting terkunci
const byte EE_MAGIC_VALUE = 0xA6;

// Counter produksi ditulis tiap siklus, jadi disebar ke 64 slot bergiliran
// (wear leveling): umur EEPROM ~100.000 tulis/sel x 64 = ~6,4 juta siklus.
// Tiap slot 4 byte: nomor urut (2 byte) + nilai counter (2 byte).
const int EE_COUNTER        = 16;  // 256 byte : alamat 16-271
const uint8_t COUNTER_SLOTS = 64;

// ================================================================
// HARDWARE PIN CONFIGURATION (ARDUINO UNO R3)
// ================================================================

const uint8_t PIN_START  = 2;   // Tombol START
const uint8_t PIN_SENSOR = 3;   // Modul LM393 DO (interrupt INT1)
const uint8_t PIN_TM_CLK = 4;   // TM1637 clock
const uint8_t PIN_TM_DIO = 5;   // TM1637 data
const uint8_t PIN_SSR_BRAKE = A0;  // SSR rem (HIGH = rem lepas)
const uint8_t PIN_SSR_A  = A1;  // SSR putar Fase A (maju)
const uint8_t PIN_ESTOP  = A2;  // Emergency stop
const uint8_t PIN_SSR_B  = A3;  // SSR putar Fase B (mundur)

// ================================================================
// DISPLAY & KEYPAD
// ================================================================

LiquidCrystal_I2C lcd(0x27, 16, 2);       // I2C LCD: address 0x27, 16x2
TM1637Display display(PIN_TM_CLK, PIN_TM_DIO);

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = {6, 7, 8, 9};        // R1-R4
byte colPins[COLS] = {10, 11, 12, 13};    // C1-C4

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ================================================================
// SYSTEM STATE
// ================================================================

// Prefix ST_ dipakai karena Keypad.h sudah memakai nama IDLE/HOLD/dst.
enum CycleState : uint8_t { ST_IDLE, ST_BRAKE_RELEASE, ST_PHASE_A, ST_REVERSING, ST_PHASE_B };
CycleState state = ST_IDLE;
CycleState pendingPhase = ST_PHASE_A;     // Fase yang dimulai setelah rem lepas

volatile uint32_t isrPulses = 0;          // Jumlah pulsa sensor (diubah oleh ISR)
volatile unsigned long lastPulseUs = 0;   // Waktu pulsa sensor terakhir, us (ISR)
volatile unsigned long lastPulseMs = 0;   // Waktu pulsa sensor terakhir, ms (ISR)

uint16_t targetA = 0;                     // Target putaran Fase A
uint16_t targetB = 0;                     // Target putaran Fase B
char inputMode = 0;                       // 0, 'A' atau 'B'
bool locked = false;                      // Setting terkunci (#)
uint16_t counter = 0;                     // Counter produksi (disimpan di EEPROM)
uint8_t counterSlot = 0;                  // Slot EEPROM counter terakhir
uint16_t counterSeq = 0;                  // Nomor urut slot terakhir
bool dHoldFired = false;                  // Reset via tahan D sudah terjadi
uint16_t bootCount = 0;                   // Jumlah boot (dari EEPROM)
bool deviceLocked = false;                // true = batas boot tercapai

unsigned long stateSince = 0;             // Waktu masuk state sekarang
unsigned long lastLcdMs = 0;              // Waktu update LCD terakhir
uint16_t lastShownCount = 0xFFFF;         // Untuk menghindari update LCD berulang

// ================================================================
// SETUP
// ================================================================

void setup() {
  // Output ke kondisi aman DULU: SSR motor OFF, rem mengunci
  digitalWrite(PIN_SSR_A, LOW);
  digitalWrite(PIN_SSR_B, LOW);
  digitalWrite(PIN_SSR_BRAKE, LOW);
  pinMode(PIN_SSR_A, OUTPUT);
  pinMode(PIN_SSR_B, OUTPUT);
  pinMode(PIN_SSR_BRAKE, OUTPUT);

  pinMode(PIN_START, INPUT_PULLUP);
  pinMode(PIN_SENSOR, INPUT_PULLUP);
  pinMode(PIN_ESTOP, INPUT_PULLUP);

  Serial.begin(9600);
  Serial.println(F("=== TWISTING COUNTER v2.0 UNO R3 ==="));

  loadEeprom();

  lcd.init();
  // Lonjakan listrik saat SSR/koil rem 220VAC diputus bisa membuat bus I2C macet
  // dan Arduino hang selamanya di lcd.print(). Timeout 25 ms + reset bus otomatis.
  Wire.setWireTimeout(25000, true);
  lcd.backlight();

  display.setBrightness(7);
  display.showNumberDec(counter);

  keypad.setHoldTime(D_HOLD_MS);
  keypad.addEventListener(onKeyEvent);

  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR), onSensorPulse, SENSOR_EDGE);

  printRow(0, F("Motor Controller"));
  printRow(1, F("Ver.2.0 UNO R3"));
  delay(2000);
  printRow(0, F("Created & Design"));
  printRow(1, F("by AGUS F"));
  delay(1500);

  drawSettings();
  if (deviceLocked) {
    showMsg(F("ALAT TERKUNCI"));
    Serial.println(F("ALAT TERKUNCI: batas boot tercapai, START ditolak"));
  } else if (locked) {
    showMsg(F("Setting dimuat"));
  } else {
    showMsg(F("Tekan A / B"));
  }
  Serial.println(F("Sistem siap - ketik ? untuk bantuan"));
  printStatus();
}

// ================================================================
// MAIN LOOP
// ================================================================

void loop() {
  handleSerial();                         // Serial Monitor tetap aktif saat E-stop

  // Tombol START selalu dibaca agar tekanan saat E-stop tidak "tertunda"
  bool startPressed = startButtonPressed();

  if (updateEstop()) {
    return;                               // E-stop aktif: tidak ada proses lain
  }

  if (startPressed) {
    onStartPressed();
  }

  runCycle();
  keypad.getKey();                        // Memicu onKeyEvent()
}

// ================================================================
// INTERRUPT SERVICE ROUTINE - TURN COUNTING
// ================================================================

void onSensorPulse() {
  // Level setelah tepi harus sesuai; bila tidak, itu glitch/noise singkat
  if (digitalRead(PIN_SENSOR) != (SENSOR_EDGE == FALLING ? LOW : HIGH)) {
    return;
  }
  unsigned long now = micros();
  if (now - lastPulseUs >= SENSOR_DEBOUNCE_US) {
    lastPulseUs = now;
    lastPulseMs = millis();
    isrPulses++;
  }
}

// Lama (ms) sejak pulsa sensor terakhir
unsigned long msSinceLastPulse(unsigned long now) {
  noInterrupts();
  unsigned long last = lastPulseMs;
  interrupts();
  return now - last;
}

// true bila poros sudah tidak berputar (tidak ada pulsa selama MOTOR_QUIET_MS)
bool motorStopped(unsigned long now) {
  return msSinceLastPulse(now) >= MOTOR_QUIET_MS;
}

// Jumlah putaran penuh sejak resetCount()
uint16_t readCount() {
  noInterrupts();
  uint32_t pulses = isrPulses;
  interrupts();
  return pulses / PULSES_PER_REV;
}

void resetCount() {
  noInterrupts();
  isrPulses = 0;
  interrupts();
}

// ================================================================
// SAFETY: EMERGENCY STOP
// ================================================================

bool estopRaw() {
  bool high = digitalRead(PIN_ESTOP) == HIGH;
  return ESTOP_NC ? high : !high;
}

// Return true selama E-stop aktif (termasuk masa tunggu setelah dilepas)
bool updateEstop() {
  static bool active = false;
  static bool releasing = false;
  static unsigned long releaseSince = 0;

  if (estopRaw()) {
    motorOff();                           // Paksa kedua SSR OFF setiap loop
    releasing = false;
    if (!active) {
      active = true;
      if (state != ST_IDLE) {
        abortCycle(F("!!EMERGENCY STOP"));
      } else {
        showMsg(F("!!EMERGENCY STOP"));
        Serial.println(F("EMERGENCY STOP aktif"));
      }
    }
    return true;
  }

  if (!active) {
    return false;
  }

  if (!releasing) {
    releasing = true;
    releaseSince = millis();
  }
  if (millis() - releaseSince < ESTOP_RELEASE_MS) {
    return true;
  }

  active = false;
  releasing = false;
  showMsg(F("E-Stop dilepas"));
  Serial.println(F("EMERGENCY STOP dilepas"));
  return false;
}

// ================================================================
// START BUTTON
// ================================================================

// Return true sekali saat tombol baru ditekan (tepi HIGH -> LOW)
bool startButtonPressed() {
  static uint8_t stable = HIGH;
  static uint8_t lastRaw = HIGH;
  static unsigned long changedAt = 0;

  uint8_t raw = digitalRead(PIN_START);
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = millis();
    return false;
  }
  if (raw == stable || millis() - changedAt < START_DEBOUNCE_MS) {
    return false;
  }
  stable = raw;
  return stable == LOW;
}

void onStartPressed() {
  if (state != ST_IDLE) {
    return;
  }
  if (deviceLocked) {
    showMsg(F("ALAT TERKUNCI"));
    Serial.print(F("Start ditolak: batas boot tercapai ("));
    Serial.print(bootCount);
    Serial.print('/');
    Serial.print(BOOT_LIMIT);
    Serial.println(')');
    return;
  }
  if (!locked || (targetA == 0 && targetB == 0)) {
    showMsg(F("Lock dulu (#)"));
    Serial.println(F("Start ditolak: setting belum dikunci"));
    return;
  }
  if (!motorStopped(millis())) {
    showMsg(F("Tunggu motor..."));
    Serial.println(F("Start ditolak: motor masih berputar"));
    return;
  }
  Serial.print(F("START - Target A: "));
  Serial.print(targetA);
  Serial.print(F(", B: "));
  Serial.println(targetB);
  startPhase(targetA > 0 ? ST_PHASE_A : ST_PHASE_B);   // A = 0 -> langsung Fase B
}

// ================================================================
// MOTOR CYCLE CONTROL
// ================================================================

// Matikan kedua SSR motor dan kunci rem
void motorOff() {
  digitalWrite(PIN_SSR_A, LOW);
  digitalWrite(PIN_SSR_B, LOW);
  digitalWrite(PIN_SSR_BRAKE, LOW);
}

// Nyalakan SSR satu fase. SSR fase lain dimatikan DULU (interlock).
void motorOn(CycleState phase) {
  if (phase == ST_PHASE_A) {
    digitalWrite(PIN_SSR_B, LOW);
    digitalWrite(PIN_SSR_A, HIGH);
  } else {
    digitalWrite(PIN_SSR_A, LOW);
    digitalWrite(PIN_SSR_B, HIGH);
  }
}

void startPhase(CycleState phase) {
  if (estopRaw()) {
    abortCycle(F("!!EMERGENCY STOP"));   // Jangan diam tanpa pesan di LCD
    return;
  }

  // Lepas rem dulu; motor dinyalakan di runCycle setelah BRAKE_RELEASE_MS
  digitalWrite(PIN_SSR_A, LOW);
  digitalWrite(PIN_SSR_B, LOW);
  digitalWrite(PIN_SSR_BRAKE, HIGH);
  pendingPhase = phase;
  stateSince = millis();
  state = ST_BRAKE_RELEASE;
}

void runCycle() {
  if (state == ST_IDLE) {
    return;
  }

  unsigned long now = millis();

  // Rem sudah dilepas: nyalakan motor dan mulai hitung
  if (state == ST_BRAKE_RELEASE) {
    if (now - stateSince >= BRAKE_RELEASE_MS) {
      resetCount();
      lastShownCount = 0xFFFF;
      stateSince = now;
      state = pendingPhase;
      motorOn(pendingPhase);
      Serial.println(state == ST_PHASE_A ? F("Fase A (SSR A1) mulai") : F("Fase B (SSR A3) mulai"));
    }
    return;
  }

  // Kedua SSR OFF, rem mengunci: tunggu jeda minimum DAN poros benar-benar diam
  // sebelum arah dibalik, agar sisa putaran Fase A tidak terhitung di Fase B
  if (state == ST_REVERSING) {
    unsigned long waited = now - stateSince;
    if (waited < REVERSE_PAUSE_MS) {
      return;
    }
    if (motorStopped(now)) {
      startPhase(ST_PHASE_B);
    } else if (waited >= MOTOR_STOP_TIMEOUT_MS) {
      abortCycle(F("ERR:Mtr tdk stop"));   // Motor tak berhenti: cek SSR A
    }
    return;
  }

  uint16_t c = readCount();
  uint16_t target = (state == ST_PHASE_A) ? targetA : targetB;

  if (c >= target) {
    motorOff();
    if (state == ST_PHASE_A && targetB > 0) {
      state = ST_REVERSING;
      stateSince = now;
      showMsg(F("Ganti arah > B"));
      Serial.print(F("Fase A selesai: "));
      Serial.println(c);
    } else {
      finishCycle(c);
    }
    return;
  }

  // Timeout dihitung dari pulsa terakhir, tapi minimal sejak fase dimulai
  if (SENSOR_TIMEOUT_MS > 0 && now - stateSince >= SENSOR_TIMEOUT_MS &&
      msSinceLastPulse(now) >= SENSOR_TIMEOUT_MS) {
    abortCycle(F("ERR: Sensor"));
    return;
  }

  if (c != lastShownCount && now - lastLcdMs >= LCD_REFRESH_MS) {
    lastShownCount = c;
    lastLcdMs = now;
    char buf[17];
    snprintf(buf, sizeof(buf), "Fase %c %4u/%u",
             state == ST_PHASE_A ? 'A' : 'B', (unsigned)c, (unsigned)target);
    showMsg(buf);
  }
}

void finishCycle(uint16_t finalCount) {
  motorOff();

  if (counter < MAX_COUNTER) {
    counter++;
    saveCounter();
  }
  display.showNumberDec(counter);

  char buf[17];
  snprintf(buf, sizeof(buf), "Selesai  #%u", (unsigned)counter);
  showMsg(buf);

  Serial.print(state == ST_PHASE_A ? F("Fase A selesai: ") : F("Fase B selesai: "));
  Serial.println(finalCount);
  Serial.print(F("SIKLUS SELESAI - Produksi: "));
  Serial.println(counter);
  state = ST_IDLE;
}

void abortCycle(const __FlashStringHelper *reason) {
  motorOff();
  state = ST_IDLE;
  showMsg(reason);
  Serial.print(F("SIKLUS DIBATALKAN: "));
  Serial.println(reason);
}

// ================================================================
// KEYPAD
// ================================================================

void onKeyEvent(KeypadEvent key) {
  if (state != ST_IDLE) {
    return;                               // Keypad terkunci total saat motor berputar
  }

  switch (keypad.getState()) {
    case PRESSED:
      handleKey(key);
      break;
    case HOLD:
      if (key == 'D') {
        dHoldFired = true;
        resetCounter();
      }
      break;
    case RELEASED:
      if (key == 'D' && !dHoldFired) {
        showMsg(F("Reset dibatalkan"));
      }
      break;
    default:
      break;
  }
}

void handleKey(char key) {
  Serial.print(F("Key: "));
  Serial.println(key);

  if (key >= '0' && key <= '9') {
    enterDigit(key - '0');
    return;
  }

  switch (key) {
    case 'A':
    case 'B':
      selectInput(key);
      break;
    case '#':
      lockSettings();
      break;
    case '*':
      clearSettings();
      break;
    case 'C':
      if (counter < MAX_COUNTER) {
        counter++;
        saveCounter();
      }
      display.showNumberDec(counter);
      Serial.print(F("Counter manual: "));
      Serial.println(counter);
      break;
    case 'D':
      dHoldFired = false;
      showMsg(F("Tahan D 3 detik"));
      break;
  }
}

void selectInput(char phase) {
  if (locked) {
    showMsg(F("Terkunci, tekan*"));
    return;
  }
  inputMode = phase;
  if (phase == 'A') {
    targetA = 0;
    showMsg(F("Input A: angka"));
  } else {
    targetB = 0;
    showMsg(F("Input B: angka"));
  }
  drawSettings();
}

void enterDigit(uint8_t digit) {
  if (locked) {
    showMsg(F("Terkunci, tekan*"));
    return;
  }
  if (inputMode == 0) {
    showMsg(F("Pilih A / B dulu"));
    return;
  }
  uint16_t &target = (inputMode == 'A') ? targetA : targetB;
  if (target <= MAX_TURNS / 10) {         // Maksimal 4 digit, tanpa overflow
    target = target * 10 + digit;
  }
  drawSettings();
}

void lockSettings() {
  if (targetA == 0 && targetB == 0) {      // Salah satu boleh 0 (fase dilewati)
    showMsg(F("Set A / B dulu!"));
    return;
  }
  locked = true;
  inputMode = 0;
  saveSettings();
  drawSettings();
  showMsg(F("Locked - START"));
  Serial.print(F("Setting dikunci - A: "));
  Serial.print(targetA);
  Serial.print(F(", B: "));
  Serial.println(targetB);
}

void clearSettings() {
  targetA = 0;
  targetB = 0;
  locked = false;
  inputMode = 0;
  saveSettings();
  drawSettings();
  showMsg(F("Setting dihapus"));
  Serial.println(F("Setting dihapus - tidak terkunci"));
}

void resetCounter() {
  counter = 0;
  saveCounter();
  display.showNumberDec(counter);
  showMsg(F("Counter = 0"));
  Serial.println(F("Counter produksi direset"));
}

// ================================================================
// EEPROM: SETTING & BOOT COUNTER
// ================================================================

void loadEeprom() {
  // Inisialisasi EEPROM saat pertama kali dipakai
  if (EEPROM.read(EE_MAGIC) != EE_MAGIC_VALUE) {
    EEPROM.put(EE_BOOT, (uint16_t)0);
    EEPROM.put(EE_TARGETA, (uint16_t)0);
    EEPROM.put(EE_TARGETB, (uint16_t)0);
    EEPROM.write(EE_LOCKED, 0);
    clearCounterSlots();
    EEPROM.write(EE_MAGIC, EE_MAGIC_VALUE);
    Serial.println(F("EEPROM diinisialisasi"));
  }

  EEPROM.get(EE_BOOT, bootCount);
  // Berhenti menambah setelah batas agar EEPROM tidak aus
  if (bootCount < BOOT_LIMIT) {
    bootCount++;
    EEPROM.put(EE_BOOT, bootCount);
  }
  deviceLocked = bootCount >= BOOT_LIMIT;

  uint16_t a, b;
  EEPROM.get(EE_TARGETA, a);
  EEPROM.get(EE_TARGETB, b);
  if (a > MAX_TURNS || b > MAX_TURNS) {   // Data rusak: abaikan
    a = 0;
    b = 0;
  }
  targetA = a;
  targetB = b;
  locked = EEPROM.read(EE_LOCKED) == 1 && (a > 0 || b > 0);

  loadCounter();
}

int counterSlotAddr(uint8_t slot) {
  return EE_COUNTER + slot * 4;
}

void clearCounterSlots() {
  for (uint8_t i = 0; i < COUNTER_SLOTS; i++) {
    EEPROM.put(counterSlotAddr(i), (uint16_t)0);       // Nomor urut
    EEPROM.put(counterSlotAddr(i) + 2, (uint16_t)0);   // Nilai
  }
}

// Slot terbaru = slot yang nomor urut slot berikutnya tidak menyambung (+1)
void loadCounter() {
  counterSlot = 0;
  for (uint8_t i = 0; i < COUNTER_SLOTS; i++) {
    uint16_t seq, nextSeq;
    EEPROM.get(counterSlotAddr(i), seq);
    EEPROM.get(counterSlotAddr((i + 1) % COUNTER_SLOTS), nextSeq);
    if (nextSeq != (uint16_t)(seq + 1)) {
      counterSlot = i;
      break;
    }
  }
  EEPROM.get(counterSlotAddr(counterSlot), counterSeq);
  EEPROM.get(counterSlotAddr(counterSlot) + 2, counter);
  if (counter > MAX_COUNTER) {             // Slot kosong/rusak
    counter = 0;
  }
}

// Tulis ke slot berikutnya: nilai dulu, nomor urut terakhir. Bila listrik
// padam di tengah penulisan, slot lama tetap dianggap yang terbaru.
void saveCounter() {
  counterSlot = (counterSlot + 1) % COUNTER_SLOTS;
  counterSeq++;
  EEPROM.put(counterSlotAddr(counterSlot) + 2, counter);
  EEPROM.put(counterSlotAddr(counterSlot), counterSeq);
}

// EEPROM.put hanya menulis byte yang berubah (hemat umur EEPROM)
void saveSettings() {
  EEPROM.put(EE_TARGETA, targetA);
  EEPROM.put(EE_TARGETB, targetB);
  EEPROM.write(EE_LOCKED, locked ? 1 : 0);
  Serial.println(F("Setting disimpan ke EEPROM"));
}

// ================================================================
// SERIAL MONITOR
// ================================================================

void handleSerial() {
  while (Serial.available()) {
    char c = toupper(Serial.read());
    switch (c) {
      case 'S':
        printStatus();
        break;
      case 'E':
        printEeprom();
        break;
      case '?':
      case 'H':
        Serial.println(F("--- PERINTAH ---"));
        Serial.println(F("S : Status"));
        Serial.println(F("E : Isi EEPROM"));
        Serial.println(F("? : Bantuan"));
        break;
      default:
        break;                            // Enter / karakter lain diabaikan
    }
  }
}

void printStatus() {
  static const char *const stateNames[] = {
    "IDLE", "LEPAS REM", "FASE A", "GANTI ARAH", "FASE B"
  };

  Serial.println(F("--- STATUS ---"));
  Serial.print(F("State     : "));
  Serial.println(stateNames[state]);
  Serial.print(F("Target A  : "));
  Serial.print(targetA);
  Serial.println(targetA == 0 ? F(" (dilewati)") : F(""));
  Serial.print(F("Target B  : "));
  Serial.print(targetB);
  Serial.println(targetB == 0 ? F(" (dilewati)") : F(""));
  Serial.print(F("Setting   : "));
  Serial.println(locked ? F("TERKUNCI") : F("belum dikunci"));
  Serial.print(F("Putaran   : "));
  Serial.println(readCount());
  Serial.print(F("Produksi  : "));
  Serial.println(counter);
  Serial.print(F("Boot      : "));
  Serial.print(bootCount);
  Serial.print('/');
  Serial.print(BOOT_LIMIT);
  Serial.println(deviceLocked ? F(" -> ALAT TERKUNCI") : F(""));
  Serial.print(F("E-stop    : "));
  Serial.println(estopRaw() ? F("AKTIF") : F("normal"));
  Serial.print(F("Motor     : "));
  Serial.println(motorStopped(millis()) ? F("diam") : F("berputar"));
  Serial.print(F("SSR A/B/R : "));
  Serial.print(digitalRead(PIN_SSR_A));
  Serial.print('/');
  Serial.print(digitalRead(PIN_SSR_B));
  Serial.print('/');
  Serial.println(digitalRead(PIN_SSR_BRAKE));
}

void printEeprom() {
  uint16_t boot, a, b;
  EEPROM.get(EE_BOOT, boot);
  EEPROM.get(EE_TARGETA, a);
  EEPROM.get(EE_TARGETB, b);
  Serial.println(F("--- EEPROM ---"));
  Serial.print(F("Magic     : 0x"));
  Serial.println(EEPROM.read(EE_MAGIC), HEX);
  Serial.print(F("Boot      : "));
  Serial.println(boot);
  Serial.print(F("Target A  : "));
  Serial.println(a);
  Serial.print(F("Target B  : "));
  Serial.println(b);
  Serial.print(F("Terkunci  : "));
  Serial.println(EEPROM.read(EE_LOCKED));
  uint16_t c;
  EEPROM.get(counterSlotAddr(counterSlot) + 2, c);
  Serial.print(F("Produksi  : "));
  Serial.print(c);
  Serial.print(F(" (slot "));
  Serial.print(counterSlot);
  Serial.print(F(", urut "));
  Serial.print(counterSeq);
  Serial.println(')');
}

// ================================================================
// LCD HELPERS
// ================================================================

void padRow(uint8_t written) {
  while (written++ < 16) {
    lcd.print(' ');
  }
}

void printRow(uint8_t row, const char *text) {
  lcd.setCursor(0, row);
  padRow(lcd.print(text));
}

void printRow(uint8_t row, const __FlashStringHelper *text) {
  lcd.setCursor(0, row);
  padRow(lcd.print(text));
}

void showMsg(const char *text) {
  printRow(1, text);
}

void showMsg(const __FlashStringHelper *text) {
  printRow(1, text);
}

// Baris 1: ">A:500   B:300" (sisa kolom diisi spasi)
void drawSettings() {
  char buf[17];
  snprintf(buf, sizeof(buf), "%cA:%-4u %cB:%-4u",
           inputMode == 'A' ? '>' : ' ', (unsigned)targetA,
           inputMode == 'B' ? '>' : ' ', (unsigned)targetB);
  printRow(0, buf);
}
