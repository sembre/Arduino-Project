# Twisting Control Multi-Time System (32 Mode)

[Indonesia](README.md) · **English** · [日本語](README_JP.md)

![Version](https://img.shields.io/badge/version-5.1-0b5d63)
![Board](https://img.shields.io/badge/board-Mega%202560%20%7C%20Uno-00979d)
![License](https://img.shields.io/badge/license-GPL--3.0-blue)

An Arduino-based relay timer for twisting machines. The operator enters up to 32 different times on the keypad, then runs them one by one with a footswitch. Available for the **Arduino Mega 2560** and the **Arduino Uno**.

**Developer:** AGUS F (Engineering)

Printable version with the full code: [Indonesia](Twisting%20Control%20Multi-Time%20System%20%2832%20Mode%29.pdf) · [English](Twisting%20Control%20Multi-Time%20System%20%2832%20Mode%29_EN.pdf) · [日本語](Twisting%20Control%20Multi-Time%20System%20%2832%20Mode%29_JP.pdf)

## Contents

- [Features](#features)
- [Folder structure](#folder-structure)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Installation](#installation)
- [Operation](#operation)
- [Emergency stop](#emergency-stop)
- [How it works](#how-it-works)
- [Safeguards](#safeguards)
- [Serial Monitor](#serial-monitor)
- [Configuration](#configuration)
- [EEPROM storage](#eeprom-storage)
- [Test after upload](#test-after-upload)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)
- [Version history](#version-history)
- [License](#license)

## Features

- 32 time modes: A1–A8, B1–B8, C1–C8, D1–D8
- 1–99,999 ms per mode, run exactly as entered with no rounding
- Active modes run in sequence: when one finishes, the selection moves to the next
- NC emergency stop: pressing the button **or a broken wire** stops the machine
- All times are stored in EEPROM and survive a power cut
- 20×4 LCD for the mode list, TM1637 for the selected mode
- Watchdog, relay time limit, and automatic LCD recovery
- Full log on the Serial Monitor

## Folder structure

```text
Arduino-Project/
├── TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI/
│   ├── TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI.ino   (Mega 2560)
│   ├── README*.md                                          documentation in Indonesian, English, Japanese
│   ├── Twisting Control Multi-Time System (32 Mode)*.pdf   printable version with the full code
│   └── docs/                                               images for the README
└── TWISTING_CONTROL_MULTI-TIME_UNO/
    ├── TWISTING_CONTROL_MULTI-TIME_UNO.ino   (Uno)
    ├── README.md
    └── Skematik_Wiring_Uno*.pdf                            schematic in Indonesian, English, Japanese
```

Both sketches behave exactly the same. Only the pin numbers and the boot limit differ.

## Hardware

![Components used](docs/komponen_EN.png)

| Ref | Part | Specification | Qty |
|---|---|---|---|
| U1 | Arduino Uno R3 or Mega 2560 | A clone with CH340 USB is fine | 1 |
| K1 | 1-channel relay module | 5V coil (`SRD-05VDC-SL-C`), trigger jumper on **L** (active LOW), optocoupler. Contacts rated for the load current | 1 |
| DS1 | TM1637 display | 4-digit 7-segment, 5V | 1 |
| LCD1 | 20×4 LCD with I2C backpack | PCF8574, address `0x27` | 1 |
| KP1 | 4×4 plastic-button keypad | 16 keys, PCB with 10 solder holes, 8 used (4 rows + 4 columns) | 1 |
| SW1 | Start footswitch | **NO** contact, momentary | 1 |
| SW2 | Emergency stop button | **NC** contact, a latching mushroom button is also fine | 1 |
| S1 | Power-cutting E-stop (recommended) | Latching NC, in series with the load power | 1 |
| PS1 | Power supply | 9–12V DC adapter, at least 1A, or 5V over USB | 1 |

U1, K1, DS1, LCD1, KP1 and SW1 are photos; the rest are illustrations of common models. Pin order can vary between brands, so follow the labels printed on your module.

## Wiring

![Arduino Uno wiring schematic](docs/skematik-uno_EN.png)

Full schematic for printing: [Indonesia](../TWISTING_CONTROL_MULTI-TIME_UNO/Skematik_Wiring_Uno.pdf) · [English](../TWISTING_CONTROL_MULTI-TIME_UNO/Skematik_Wiring_Uno_EN.pdf) · [日本語](../TWISTING_CONTROL_MULTI-TIME_UNO/Skematik_Wiring_Uno_JP.pdf)

The drawing uses the Uno pins. The Mega circuit is the same, with the pins from this table.

| Function | Uno | Mega 2560 | Connection |
|---|---|---|---|
| Relay IN | D2 | D2 | LOW = ON, HIGH = OFF |
| Start footswitch | D3 | D53 | NO contact to GND |
| Emergency stop | D6 | D51 | NC contact to GND |
| TM1637 CLK | D4 | D4 | |
| TM1637 DIO | D5 | D5 | |
| Keypad rows R1–R4 | D7, D8, D9, D10 | D22, D24, D26, D28 | |
| Keypad columns C1–C4 | D11, D12, A0, A1 | D30, D32, D34, D36 | |
| LCD SDA | A4 | D20 | I2C `0x27` |
| LCD SCL | A5 | D21 | |

Installation notes:

- The footswitch and emergency stop need no resistors because they use the internal pull-ups. One leg goes to the pin, the other to GND.
- Keypad pin order differs between models, so find it with a multimeter in continuity mode before soldering. Hold key `1`: the two holes that connect are R1 and C1. Hold `2`: the hole in common is R1, the new one is C2. Continue with `3` and `A` for C3 and C4, then `4`, `7`, and `*` for R2, R3, and R4.
- Relay module: DC+ to 5V, DC− to GND, IN to the relay pin.
- If the relay often hangs the LCD or resets the Arduino, give the relay module its own 5V supply. Keep its GND joined to the Arduino GND. That supply must switch on and off together with the Arduino, because an active LOW relay can turn ON if only the Arduino loses power.

> [!WARNING]
> The H/L jumper on the relay module must be on **L** because this code is active LOW. In the K1 photo the jumper is still on H. If it stays on H, the logic is inverted: the relay is ON while the machine is idle and during an emergency stop.

> [!IMPORTANT]
> The emergency stop pin must be connected to GND for the system to run. If the button is not fitted yet, put a temporary jumper from that pin to GND. Without it, the display immediately shows `EMERGENCY STOP`.

## Installation

### 1. Get the code

```bash
git clone https://github.com/sembre/Arduino-Project.git
```

The folder name must match the name of the `.ino` file inside it, so never rename just one of them.

### 2. Install the libraries

Versions used for compiling:

| Library (name in Library Manager) | Author | Version |
|---|---|---|
| LiquidCrystal I2C | Frank de Brabander | 1.1.2 |
| Keypad | Mark Stanley, Alexander Brevig | 3.1.1 |
| TM1637 | Avishay Orpaz | 1.2.0 |

`Wire`, `EEPROM`, and `avr/wdt` are already included in the Arduino AVR board package (tested with 1.8.7).

### 3. Upload with the Arduino IDE

1. Open the `.ino` file for your board.
2. Choose **Tools > Board**: *Arduino Mega or Mega 2560* or *Arduino Uno*.
3. Choose your board under **Tools > Port**.
4. Close the Serial Monitor, then click **Upload**.

### Alternative: arduino-cli

```bash
arduino-cli core install arduino:avr
arduino-cli lib install "LiquidCrystal I2C" Keypad TM1637

# Mega 2560 (replace COM5 with your port)
arduino-cli compile --fqbn arduino:avr:mega TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI
arduino-cli upload -p COM5 --fqbn arduino:avr:mega TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI

# Uno (replace COM4 with your port)
arduino-cli compile --fqbn arduino:avr:uno TWISTING_CONTROL_MULTI-TIME_UNO
arduino-cli upload -p COM4 --fqbn arduino:avr:uno TWISTING_CONTROL_MULTI-TIME_UNO
```

## Operation

### Display

```text
 7 Mode Page:1 of 2
A1 0.200s█B1 0.750s
A2 1.200s C1 0.500s
A4 4.000s C2 12.34s
```

- First line: the number of active modes and the page. One page holds 6 modes.
- The `█` mark shows the mode that will run. The TM1637 shows the same mode name, for example `A1`.
- If no mode is active yet, the LCD shows `Tekan # untuk set` and the TM1637 shows `rdy`.

### Keys

| Key | Ready | Setting | Machine running |
|---|---|---|---|
| `A` | Previous mode | Select group A | – |
| `B` | Next mode | Select group B | – |
| `C` | Previous page | Select group C | – |
| `D` | Next page | Select group D | – |
| `0`–`9` | – | Mode number (1–8), then the time | – |
| `#` | Enter setting | Save | – |
| `*` | Delete all modes (press 2×) | Cancel | **STOP** |
| Footswitch | Start | – | – |

### Setting a time

Example: storing 750 ms (0.75 seconds) in mode B2:

1. Press `#`.
2. Press `B`, then `2`.
3. Type `750`. The LCD shows `750 ms (0.750s)`.
4. Press `#` to save.

Typed it wrong? Press `*` to cancel, then start again. The maximum time is 5 digits, or 99,999 ms.

To **disable** a mode, set its time to `0`.

### Running the machine

1. Select the first mode with `A` or `B`.
2. Press the footswitch. The relay is ON for that mode's time, then turns OFF by itself.
3. The selection moves to the next active mode. Press again to run it.
4. After the last active mode, the sequence returns to the first active mode.

Holding the pedal does not repeat the cycle. Release it first, then press again.

Press `*` to stop the machine partway. The stopped mode stays selected and starts from the beginning on the next pedal press.

### Deleting all modes

Press `*` twice within 2 seconds while the machine is idle. Any other key cancels. All times are permanently erased from EEPROM, but the boot counter is not reset.

### LCD messages

The LCD messages are in Indonesian. These are the main ones (a slash marks a new line):

| On the LCD | Meaning |
|---|---|
| `Tidak ada` / `mode aktif` / `Tekan # untuk set` | No active mode. Press `#` to set one |
| `Pilih Mode A1-D8` / `Pencet A,B,C atau D` / `lalu tekan 1-8` | Choose mode A1–D8: press A, B, C or D, then 1–8 |
| `Pilih Grup A-D dulu` | Choose a group A–D first |
| `Grup: A` / `Kemudian Tekan` / `1,2,3,4,5,6,7,8` | Group A is selected. Now press 1–8 |
| `Input dalam ms` / `Simpan: tekan #` | Enter the time in ms. Press `#` to save |
| `Waktu: 0.750s` / `Tersimpan Permanen` | The time has been saved (0.750 s in this example) |
| `Gagal Disimpan!` / `Silakan Ulangi lagi` | Not saved. Please try again |
| `RESET SEMUA MODE?` / `Tekan * sekali lagi` / `maksimal 2 detik` / `Tombol lain: BATAL` | Delete all modes? Press `*` once more within 2 seconds. Any other key cancels |
| `Reset Permanen` / `Mode Dikosongkan` | All modes have been deleted |
| `SEMUA FUNGSI DIKUNCI` / `Sambungkan kembali` / `E-Stop untuk RESET` | All functions are locked. Close the E-stop contact again to reset |
| `SISTEM DIRESET` / `Kembali ke Menu` | System reset, back to the menu |
| `Data Dimuat` / `dari EEPROM` | Stored times loaded from EEPROM |
| `Data Kosong` / `Mulai Baru` | No stored data, starting fresh |

## Emergency stop

The button uses an **NC** (normally closed) contact from the pin to GND, so the circuit is always closed in normal operation.

| Condition | Pin | Result |
|---|---|---|
| Button not pressed | LOW | Normal |
| Button pressed | HIGH | Relay OFF, all functions locked |
| Broken wire or loose connector | HIGH | Relay OFF, all functions locked |
| Contact closed again | LOW | Back to the menu, the machine does **not** start by itself |

- The relay turns off about 20 ms after the contact opens. Shorter electrical disturbances are ignored.
- If the contact is already open at power-up, the system goes straight into emergency.
- After a reset, the footswitch must be pressed again to start.

> [!WARNING]
> This emergency stop is read by the program. The program cannot stop the machine if the relay contacts weld, and it cannot detect an E-stop wire shorted to GND. For operator safety, also fit an E-stop that cuts the load power directly (S1).

## How it works

```mermaid
stateDiagram-v2
    [*] --> Ready: boot finished
    [*] --> Locked: boot limit reached
    Ready --> Running: footswitch pressed
    Running --> Ready: time is up
    Running --> Ready: star key
    Ready --> Setting: hash key
    Setting --> Ready: save or cancel
    Ready --> Emergency: contact opens
    Running --> Emergency: contact opens
    Setting --> Emergency: contact opens
    Emergency --> Ready: contact closes
```

The LCD is not updated while the relay is ON. Initializing the LCD blocks the program for about 1 second, so the update waits until the mode finishes and the relay time stays exact.

## Safeguards

| Safeguard | How it works |
|---|---|
| Relay OFF by default | The pin is set OFF before it becomes an output, and is forced OFF whenever the machine is not running |
| NC emergency stop | Checked first in every program loop, and once more right before the relay turns ON |
| Relay time limit | The relay is turned off if it stays on longer than 120% of the mode time + 500 ms |
| Watchdog | The Arduino resets itself if the program hangs for more than 2 seconds |
| I2C recovery | If the I2C bus hangs for more than 25 ms, the relay is turned off and the LCD is initialized again |
| Boot limit | The system locks at boot number 2,500 (Mega) or 90,000 (Uno) |

When the boot limit is reached, the LCD shows `FINISH` / `program die`, the relay stays OFF, and all inputs are ignored. Contact the developer to unlock it.

## Serial Monitor

Speed: **115200 baud**. Example log:

```text
========================================
 TWISTING CONTROL SYSTEM v5.1 FAIL-SAFE
========================================
Reset cause: POWER-ON
Boot Counter: 42
Max Boots Allowed: 90000
Sistem siap.
--- Daftar Mode Aktif (Waktu > 0) ---
A1 : 200 ms (0.200 s)
A2 : 1200 ms (1.200 s)
--------------------------------------
...
Siap menerima perintah.
[RELAY] ON
[START] Mode A1 -> 200 ms (0.200 s)
Next mode after finish: A2
[RELAY] OFF
[FINISH] Mode A1 selesai.
[RELAY] ON
[START] Mode A2 -> 1200 ms (1.200 s)
Next mode after finish: A1
[RELAY] OFF
!!! EMERGENCY STOP AKTIF !!! Semua fungsi dikunci.
[RESET] Sistem state di-reset (bukan reset EEPROM).
Emergency STOP di-reset. Sistem normal.
```

Part of the log is in Indonesian: `Sistem siap` = system ready, `Daftar Mode Aktif` = list of active modes, `Siap menerima perintah` = ready for commands, `selesai` = finished, `Semua fungsi dikunci` = all functions locked, `bukan reset EEPROM` = the EEPROM is not erased, `Sistem normal` = system normal.

The boot counter goes up every time the board powers on or resets. Opening the Serial Monitor usually resets the board too.

## Configuration

Everything is near the top of the `.ino` file.

| Constant | Value | Purpose |
|---|---|---|
| `lcd(0x27, 20, 4)` | `0x27` | I2C address of the LCD. Some modules use `0x3F` |
| `RELAY_ON_LEVEL` / `RELAY_OFF_LEVEL` | `LOW` / `HIGH` | Swap the values if your relay module is active HIGH |
| `MAX_MODE_TIME_MS` | `99999` | Maximum time per mode (ms) |
| `debounceDelay` | `40` | Footswitch contact debounce (ms) |
| `emergencyStopTripDebounce` | `20` | How long the contact is open before STOP (ms) |
| `emergencyStopDebounce` | `80` | How long the contact is closed before reset (ms) |
| `RELAY_TIMEOUT_PERCENT` | `120` | Relay time limit (% of the mode time) |
| `RELAY_SAFETY_MARGIN` | `500` | Extra margin on the relay time limit (ms) |
| `MAX_BOOTS` | `2500` (Mega), `90000` (Uno) | Boot count limit |

## EEPROM storage

| Content | Size |
|---|---|
| Valid-data marker (`0xA507`) | 2 bytes |
| Times of the 32 modes (`uint32_t`, ms) | 128 bytes |
| Boot counter | 4 bytes |

Data from version 4.7 is moved to this format automatically at the first power-up. Uploading a new program does not erase the stored times.

## Test after upload

Disconnect the load power first, then check the relay click or LED:

1. Power on. The LCD shows `Versi 5.1 (32 mode)`, then the mode list. The relay must stay OFF.
2. Store 10,000 ms in one mode, then press the footswitch. The relay turns ON.
3. Press the emergency stop. The relay turns OFF at once and the LCD shows `EMERGENCY STOP`.
4. Press the footswitch. The relay must stay OFF.
5. Release the emergency stop button. The LCD returns to the mode list and the relay stays OFF.
6. Repeat step 2, then pull out one emergency stop wire. The relay must turn OFF as well.

Connect the load power only if all six steps pass.

## Troubleshooting

| Symptom | Check |
|---|---|
| `EMERGENCY STOP` stays on the display | The E-stop contact is open, a wire is broken, or the button uses an NO contact. The pin must be connected to GND |
| Machine keeps running with the E-stop pressed | A wire is shorted to GND or the test jumper is still fitted. Switch off the machine power first |
| Footswitch does not respond | Wait until the LCD has finished updating (see [Limitations](#limitations)), leave the setting menu, and make sure a mode is active |
| Keypad keys are read wrongly | The row and column connections are swapped. Find the keypad pins again with a multimeter (see [Wiring](#wiring)) |
| LCD lit but blank | Turn the contrast trimmer on the backpack, or change the address to `0x3F` |
| Relay ON while the machine is idle | The module jumper is on H, or the module is an active HIGH type. Move the jumper to L, or swap `RELAY_ON_LEVEL` and `RELAY_OFF_LEVEL` |
| Relay never turns ON | The relay must be the 5V version (`SRD-05VDC`), with DC+ to 5V and DC− to GND |
| Board resets often | The 5V supply drops when the relay switches. Give the relay its own supply |
| `FINISH` / `program die` | The boot limit has been reached. Contact the developer |
| Upload fails | Close the Serial Monitor, then check the selected board and port |

The `Reset cause` line in the Serial Monitor helps to find the cause of a reset: `BROWN-OUT` means the voltage dropped, `WATCHDOG` means the program hung. On the Uno this line may be empty because the bootloader has already cleared it.

## Limitations

- After a mode finishes, the LCD takes about 1.6 seconds to update, or 1.8 seconds if the page changes. A short pedal press during that time is not detected.
- Times of 10 seconds or more are shown with 2 decimals (`12.34s` for 12,345 ms). The relay still runs for the full value.
- The Arduino controls how long the relay is ON. When the load starts and stops still depends on how fast the relay contacts and the motor move.

## Version history

### 5.1

- The emergency stop uses an NC contact, so a broken wire also stops the machine
- The relay time matches the input. Before, times under 1 second still ran for about 1 second
- The LCD shows times with 3 decimals, for example `0.200s`
- Emergency stop reset and LCD recovery no longer trigger the watchdog
- Data goes to the LCD over I2C at 50 kHz, which tolerates noise better. Before, it always fell back to 100 kHz
- The version number is shown on the LCD at power-up
- Separate version for the Arduino Uno

> [!IMPORTANT]
> **Upgrading from 5.0 to 5.1:** switch off the machine power, then upload 5.1 and move the emergency stop wire from the NO to the NC contact in one go. Version 5.0 with NC wiring does **not** stop the machine when the button is pressed. The stored times do not need to be set again.

### 5.0

- Active LOW relay made fail-safe
- 2-second watchdog, I2C bus timeout and recovery
- LCD initialized again after the relay switches
- Stronger footswitch debounce
- 32-bit EEPROM with automatic data migration from version 4.7

## License

Copyright © 2026 AGUS F (Engineering)

This code and documentation are licensed under the [GNU General Public License v3.0](https://www.gnu.org/licenses/gpl-3.0.html) or any later version. The full terms are in the [LICENSE](../LICENSE) file.

This program comes with no warranty of any kind. Machine safety is the responsibility of the installer and the user.

The libraries and component photos remain under their respective owners' licenses.

---

Developed by **AGUS F (Engineering)** · [github.com/sembre](https://github.com/sembre)
