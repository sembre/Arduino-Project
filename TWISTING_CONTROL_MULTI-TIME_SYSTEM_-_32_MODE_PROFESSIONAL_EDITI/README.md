# Twisting Control Multi-Time System (32 Mode)

**Indonesia** · [English](README_EN.md) · [日本語](README_JP.md)

![Versi](https://img.shields.io/badge/versi-5.1-0b5d63)
![Board](https://img.shields.io/badge/board-Mega%202560%20%7C%20Uno-00979d)
![Lisensi](https://img.shields.io/badge/lisensi-GPL--3.0-blue)

Pengatur waktu relay untuk mesin twisting berbasis Arduino. Operator menyimpan sampai 32 waktu berbeda lewat keypad, lalu menjalankannya satu per satu dengan footswitch. Tersedia untuk **Arduino Mega 2560** dan **Arduino Uno**.

**Pengembang:** AGUS F (Engineering)

Versi cetak dengan kode lengkap: [Indonesia](Twisting%20Control%20Multi-Time%20System%20%2832%20Mode%29.pdf) · [English](Twisting%20Control%20Multi-Time%20System%20%2832%20Mode%29_EN.pdf) · [日本語](Twisting%20Control%20Multi-Time%20System%20%2832%20Mode%29_JP.pdf)

## Daftar isi

- [Fitur](#fitur)
- [Struktur folder](#struktur-folder)
- [Kebutuhan hardware](#kebutuhan-hardware)
- [Wiring](#wiring)
- [Instalasi](#instalasi)
- [Cara pakai](#cara-pakai)
- [Emergency stop](#emergency-stop)
- [Cara kerja](#cara-kerja)
- [Pengaman](#pengaman)
- [Serial Monitor](#serial-monitor)
- [Konfigurasi](#konfigurasi)
- [Penyimpanan EEPROM](#penyimpanan-eeprom)
- [Uji setelah upload](#uji-setelah-upload)
- [Pemecahan masalah](#pemecahan-masalah)
- [Batasan](#batasan)
- [Riwayat versi](#riwayat-versi)
- [Lisensi](#lisensi)

## Fitur

- 32 mode waktu: A1–A8, B1–B8, C1–C8, D1–D8
- Waktu 1–99.999 ms per mode, dijalankan sesuai input tanpa pembulatan
- Mode aktif berjalan berurutan: selesai satu mode, pilihan pindah ke mode berikutnya
- Emergency stop kontak NC: tombol ditekan **atau kabel putus** sama-sama menghentikan mesin
- Semua waktu tersimpan di EEPROM dan tidak hilang saat listrik mati
- LCD 20×4 untuk daftar mode, TM1637 untuk mode yang terpilih
- Watchdog, batas waktu relay, dan pemulihan LCD otomatis
- Log lengkap di Serial Monitor

## Struktur folder

```text
Arduino-Project/
├── TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI/
│   ├── TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI.ino   (Mega 2560)
│   ├── README*.md                                          dokumentasi Indonesia, Inggris, Jepang
│   ├── Twisting Control Multi-Time System (32 Mode)*.pdf   versi cetak dan kode lengkap
│   └── docs/                                               gambar untuk README
└── TWISTING_CONTROL_MULTI-TIME_UNO/
    ├── TWISTING_CONTROL_MULTI-TIME_UNO.ino   (Uno)
    ├── README.md
    └── Skematik_Wiring_Uno*.pdf                            skematik Indonesia, Inggris, Jepang
```

Kedua sketch bekerja sama persis. Bedanya hanya nomor pin dan batas boot.

## Kebutuhan hardware

![Komponen yang dipakai](docs/komponen.png)

| Ref | Komponen | Spesifikasi | Jumlah |
|---|---|---|---|
| U1 | Arduino Uno R3 atau Mega 2560 | Boleh clone dengan USB CH340 | 1 |
| K1 | Modul relay 1 channel | Coil 5V (`SRD-05VDC-SL-C`), jumper trigger di **L** (aktif LOW), optocoupler. Kontak sesuai arus beban | 1 |
| DS1 | Display TM1637 | 7-segment 4 digit, 5V | 1 |
| LCD1 | LCD 20×4 dengan backpack I2C | PCF8574, alamat `0x27` | 1 |
| KP1 | Keypad 4×4 tombol plastik | 16 tombol, PCB 10 lubang solder, 8 dipakai (4 baris + 4 kolom) | 1 |
| SW1 | Footswitch start | Kontak **NO**, momentary | 1 |
| SW2 | Tombol emergency stop | Kontak **NC**, tombol jamur latching juga boleh | 1 |
| S1 | E-stop pemutus daya (disarankan) | Latching NC, seri dengan daya beban | 1 |
| PS1 | Catu daya | Adaptor 9–12V DC minimal 1A, atau 5V lewat USB | 1 |

U1, K1, DS1, LCD1, KP1, dan SW1 adalah foto, lainnya ilustrasi model umum. Urutan pin modul bisa berbeda antar merek, jadi ikuti tulisan pada modul Anda.

## Wiring

![Skematik wiring Arduino Uno](docs/skematik-uno.png)

Skematik lengkap untuk dicetak: [Indonesia](../TWISTING_CONTROL_MULTI-TIME_UNO/Skematik_Wiring_Uno.pdf) · [English](../TWISTING_CONTROL_MULTI-TIME_UNO/Skematik_Wiring_Uno_EN.pdf) · [日本語](../TWISTING_CONTROL_MULTI-TIME_UNO/Skematik_Wiring_Uno_JP.pdf)

Gambar memakai pin Uno. Untuk Mega, rangkaiannya sama dan pinnya mengikuti tabel ini.

| Fungsi | Uno | Mega 2560 | Sambungan |
|---|---|---|---|
| Relay IN | D2 | D2 | LOW = ON, HIGH = OFF |
| Footswitch start | D3 | D53 | Kontak NO ke GND |
| Emergency stop | D6 | D51 | Kontak NC ke GND |
| TM1637 CLK | D4 | D4 | |
| TM1637 DIO | D5 | D5 | |
| Keypad baris R1–R4 | D7, D8, D9, D10 | D22, D24, D26, D28 | |
| Keypad kolom C1–C4 | D11, D12, A0, A1 | D30, D32, D34, D36 | |
| LCD SDA | A4 | D20 | I2C `0x27` |
| LCD SCL | A5 | D21 | |

Catatan pemasangan:

- Footswitch dan emergency stop tidak butuh resistor karena memakai pull-up internal. Satu kaki ke pin, kaki lainnya ke GND.
- Urutan pin keypad berbeda tiap model, jadi cari dengan multimeter mode kontinuitas sebelum menyolder. Tahan tombol `1`: dua lubang yang tersambung adalah R1 dan C1. Tahan `2`: lubang yang sama adalah R1, yang baru adalah C2. Lanjutkan dengan `3` dan `A` untuk C3 dan C4, lalu `4`, `7`, dan `*` untuk R2, R3, dan R4.
- Modul relay: DC+ ke 5V, DC− ke GND, IN ke pin relay.
- Kalau relay sering membuat LCD hang atau Arduino reset, beri modul relay catu 5V sendiri. GND-nya tetap disatukan dengan GND Arduino. Catu itu harus menyala dan mati bersama Arduino, karena relay aktif LOW bisa ON kalau hanya Arduino yang mati.

> [!WARNING]
> Jumper H/L di modul relay harus di **L** karena kode ini aktif LOW. Di foto K1 jumpernya masih di H. Kalau tetap di H, logikanya terbalik: relay ON saat mesin diam dan saat emergency stop.

> [!IMPORTANT]
> Pin emergency stop harus tersambung ke GND supaya sistem bisa jalan. Kalau tombolnya belum dipasang, pasang jumper sementara dari pin itu ke GND. Tanpa sambungan, layar langsung menampilkan `EMERGENCY STOP`.

## Instalasi

### 1. Ambil kode

```bash
git clone https://github.com/sembre/Arduino-Project.git
```

Nama folder harus sama dengan nama file `.ino` di dalamnya, jadi jangan diganti salah satunya saja.

### 2. Pasang library

Versi yang dipakai saat kompilasi:

| Library (nama di Library Manager) | Pembuat | Versi |
|---|---|---|
| LiquidCrystal I2C | Frank de Brabander | 1.1.2 |
| Keypad | Mark Stanley, Alexander Brevig | 3.1.1 |
| TM1637 | Avishay Orpaz | 1.2.0 |

`Wire`, `EEPROM`, dan `avr/wdt` sudah termasuk dalam paket board Arduino AVR (diuji dengan 1.8.7).

### 3. Upload dengan Arduino IDE

1. Buka file `.ino` sesuai board.
2. Pilih **Tools > Board**: *Arduino Mega or Mega 2560* atau *Arduino Uno*.
3. Pilih **Tools > Port** sesuai board Anda.
4. Tutup Serial Monitor, lalu klik **Upload**.

### Alternatif: arduino-cli

```bash
arduino-cli core install arduino:avr
arduino-cli lib install "LiquidCrystal I2C" Keypad TM1637

# Mega 2560 (ganti COM5 dengan port Anda)
arduino-cli compile --fqbn arduino:avr:mega TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI
arduino-cli upload -p COM5 --fqbn arduino:avr:mega TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI

# Uno (ganti COM4 dengan port Anda)
arduino-cli compile --fqbn arduino:avr:uno TWISTING_CONTROL_MULTI-TIME_UNO
arduino-cli upload -p COM4 --fqbn arduino:avr:uno TWISTING_CONTROL_MULTI-TIME_UNO
```

## Cara pakai

### Tampilan

```text
 7 Mode Page:1 of 2
A1 0.200s█B1 0.750s
A2 1.200s C1 0.500s
A4 4.000s C2 12.34s
```

- Baris pertama: jumlah mode aktif dan halaman. Satu halaman memuat 6 mode.
- Tanda `█` menunjukkan mode yang akan dijalankan. TM1637 menampilkan nama mode yang sama, misalnya `A1`.
- Kalau belum ada mode aktif, LCD menampilkan `Tekan # untuk set` dan TM1637 menampilkan `rdy`.

### Fungsi tombol

| Tombol | Saat siap | Saat setting | Saat mesin jalan |
|---|---|---|---|
| `A` | Mode sebelumnya | Pilih grup A | – |
| `B` | Mode berikutnya | Pilih grup B | – |
| `C` | Halaman sebelumnya | Pilih grup C | – |
| `D` | Halaman berikutnya | Pilih grup D | – |
| `0`–`9` | – | Nomor mode (1–8), lalu waktu | – |
| `#` | Masuk setting | Simpan | – |
| `*` | Hapus semua mode (tekan 2×) | Batal | **STOP** |
| Footswitch | Start | – | – |

### Mengatur waktu

Contoh menyimpan 750 ms (0,75 detik) ke mode B2:

1. Tekan `#`.
2. Tekan `B`, lalu `2`.
3. Ketik `750`. LCD menampilkan `750 ms (0.750s)`.
4. Tekan `#` untuk menyimpan.

Salah ketik? Tekan `*` untuk batal, lalu ulangi. Waktu maksimum 5 digit, yaitu 99.999 ms.

Untuk **menonaktifkan** satu mode, isi waktunya dengan `0`.

### Menjalankan mesin

1. Pilih mode awal dengan `A` atau `B`.
2. Injak footswitch. Relay ON selama waktu mode itu, lalu OFF sendiri.
3. Pilihan pindah ke mode aktif berikutnya. Injak lagi untuk menjalankannya.
4. Setelah mode aktif terakhir, urutan kembali ke mode aktif pertama.

Menahan pedal tidak mengulang siklus. Pedal harus dilepas dulu, baru diinjak lagi.

Tekan `*` untuk menghentikan mesin di tengah jalan. Mode yang dihentikan tetap terpilih dan mulai dari awal pada injakan berikutnya.

### Menghapus semua mode

Tekan `*` dua kali dalam 2 detik saat mesin diam. Tombol lain membatalkan. Semua waktu terhapus permanen dari EEPROM, sedangkan boot counter tidak ikut direset.

## Emergency stop

Tombol memakai kontak **NC** (normally closed) dari pin ke GND, jadi rangkaiannya selalu tersambung saat normal.

| Kondisi | Pin | Hasil |
|---|---|---|
| Tombol tidak ditekan | LOW | Normal |
| Tombol ditekan | HIGH | Relay OFF, semua fungsi terkunci |
| Kabel putus atau konektor lepas | HIGH | Relay OFF, semua fungsi terkunci |
| Tersambung kembali | LOW | Kembali ke menu, mesin **tidak** start sendiri |

- Relay dimatikan sekitar 20 ms setelah kontak terbuka. Gangguan listrik yang lebih pendek diabaikan.
- Kalau kontak sudah terbuka saat dinyalakan, sistem langsung masuk emergency.
- Setelah reset, footswitch harus diinjak lagi untuk memulai.

> [!WARNING]
> Emergency stop ini dibaca oleh program. Program tidak bisa memutus mesin kalau kontak relay lengket, dan tidak bisa mendeteksi kabel E-stop yang korslet ke GND. Untuk keselamatan operator, pasang juga E-stop yang memutus daya beban secara langsung (S1).

## Cara kerja

```mermaid
stateDiagram-v2
    [*] --> Siap: boot selesai
    [*] --> Terkunci: batas boot tercapai
    Siap --> Jalan: footswitch diinjak
    Jalan --> Siap: waktu habis
    Jalan --> Siap: tombol bintang
    Siap --> Setting: tombol pagar
    Setting --> Siap: simpan atau batal
    Siap --> Emergency: kontak terbuka
    Jalan --> Emergency: kontak terbuka
    Setting --> Emergency: kontak terbuka
    Emergency --> Siap: kontak tersambung
```

LCD tidak diperbarui selama relay ON. Inisialisasi LCD menahan program sekitar 1 detik, jadi pembaruannya ditunda sampai mode selesai agar waktu relay tetap tepat.

## Pengaman

| Pengaman | Cara kerja |
|---|---|
| Relay default OFF | Pin diset OFF sebelum dijadikan output, dan dipaksa OFF selama mesin tidak jalan |
| Emergency stop NC | Diperiksa paling awal di setiap putaran program, dan sekali lagi tepat sebelum relay ON |
| Batas waktu relay | Relay dimatikan kalau menyala lebih dari 120% waktu mode + 500 ms |
| Watchdog | Arduino reset sendiri kalau program macet lebih dari 2 detik |
| Pemulihan I2C | Kalau bus I2C macet lebih dari 25 ms, relay dimatikan dan LCD diinisialisasi ulang |
| Batas boot | Sistem terkunci pada boot ke-2.500 (Mega) atau ke-90.000 (Uno) |

Saat batas boot tercapai, LCD menampilkan `FINISH` / `program die`, relay tetap OFF, dan semua input diabaikan. Hubungi pengembang untuk membukanya.

## Serial Monitor

Kecepatan **115200 baud**. Contoh isi log:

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

Boot counter bertambah setiap kali board menyala atau reset. Membuka Serial Monitor biasanya juga me-reset board.

## Konfigurasi

Semua ada di bagian atas file `.ino`.

| Konstanta | Nilai | Fungsi |
|---|---|---|
| `lcd(0x27, 20, 4)` | `0x27` | Alamat I2C LCD. Sebagian modul memakai `0x3F` |
| `RELAY_ON_LEVEL` / `RELAY_OFF_LEVEL` | `LOW` / `HIGH` | Tukar nilainya kalau modul relay Anda aktif HIGH |
| `MAX_MODE_TIME_MS` | `99999` | Waktu maksimum per mode (ms) |
| `debounceDelay` | `40` | Penyaring getaran kontak footswitch (ms) |
| `emergencyStopTripDebounce` | `20` | Lama kontak terbuka sebelum STOP (ms) |
| `emergencyStopDebounce` | `80` | Lama kontak tersambung sebelum reset (ms) |
| `RELAY_TIMEOUT_PERCENT` | `120` | Batas waktu relay (% dari waktu mode) |
| `RELAY_SAFETY_MARGIN` | `500` | Tambahan batas waktu relay (ms) |
| `MAX_BOOTS` | `2500` (Mega), `90000` (Uno) | Batas jumlah boot |

## Penyimpanan EEPROM

| Isi | Ukuran |
|---|---|
| Penanda data valid (`0xA507`) | 2 byte |
| Waktu 32 mode (`uint32_t`, ms) | 128 byte |
| Boot counter | 4 byte |

Data dari versi 4.7 dipindahkan otomatis ke format ini saat pertama kali dinyalakan. Upload program baru tidak menghapus waktu yang sudah tersimpan.

## Uji setelah upload

Lepas dulu daya beban, lalu cek bunyi atau LED relay:

1. Nyalakan. LCD menampilkan `Versi 5.1 (32 mode)`, lalu daftar mode. Relay harus tetap OFF.
2. Simpan 10.000 ms ke satu mode, lalu injak footswitch. Relay ON.
3. Tekan emergency stop. Relay langsung OFF dan LCD menampilkan `EMERGENCY STOP`.
4. Injak footswitch. Relay harus tetap OFF.
5. Lepas tombol emergency stop. LCD kembali ke daftar mode dan relay tetap OFF.
6. Ulangi langkah 2, lalu cabut satu kabel emergency stop. Relay harus OFF juga.

Sambungkan daya beban hanya kalau keenam langkah berhasil.

## Pemecahan masalah

| Gejala | Periksa |
|---|---|
| `EMERGENCY STOP` muncul terus | Kontak E-stop terbuka, kabel putus, atau tombolnya memakai kontak NO. Pin harus tersambung ke GND |
| E-stop ditekan tetapi mesin tetap jalan | Kabel korslet ke GND atau jumper uji masih terpasang. Matikan daya mesin dulu |
| Footswitch tidak merespons | Tunggu LCD selesai diperbarui (lihat [Batasan](#batasan)), keluar dari menu setting, dan pastikan ada mode aktif |
| Tombol keypad terbaca salah | Sambungan baris dan kolom tertukar. Cari ulang pin keypad dengan multimeter (lihat [Wiring](#wiring)) |
| LCD menyala tetapi kosong | Putar trimpot kontras di backpack, atau ganti alamat ke `0x3F` |
| Relay ON saat mesin diam | Jumper modul di H, atau modulnya tipe aktif HIGH. Pindahkan jumper ke L, atau tukar `RELAY_ON_LEVEL` dan `RELAY_OFF_LEVEL` |
| Relay tidak pernah ON | Relay harus versi 5V (`SRD-05VDC`), dengan DC+ ke 5V dan DC− ke GND |
| Board sering reset | Catu 5V turun saat relay bekerja. Beri relay catu sendiri |
| `FINISH` / `program die` | Batas boot tercapai. Hubungi pengembang |
| Upload gagal | Tutup Serial Monitor, lalu cek pilihan board dan port |

Baris `Reset cause` di Serial Monitor membantu mencari penyebab reset: `BROWN-OUT` berarti tegangan turun, `WATCHDOG` berarti program macet. Di Uno baris ini bisa kosong karena sudah dihapus bootloader.

## Batasan

- Setelah mode selesai, LCD diperbarui selama sekitar 1,6 detik, atau 1,8 detik kalau pindah halaman. Injakan pedal yang singkat pada jeda itu tidak terbaca.
- Waktu 10 detik ke atas ditampilkan dengan 2 angka desimal (`12.34s` untuk 12.345 ms). Waktu relay tetap sesuai nilai penuh.
- Lamanya relay ON diatur Arduino. Mulai dan berhentinya beban masih dipengaruhi waktu gerak kontak relay dan motor.

## Riwayat versi

### 5.1

- Emergency stop memakai kontak NC, sehingga kabel putus juga menghentikan mesin
- Waktu relay sesuai input. Sebelumnya waktu di bawah 1 detik tetap berjalan sekitar 1 detik
- LCD menampilkan waktu dalam 3 angka desimal, misalnya `0.200s`
- Reset emergency stop dan pemulihan LCD tidak lagi memicu watchdog
- Data ke LCD dikirim lewat I2C 50 kHz agar lebih tahan gangguan. Sebelumnya selalu kembali ke 100 kHz
- Nomor versi tampil di LCD saat dinyalakan
- Versi khusus Arduino Uno

> [!IMPORTANT]
> **Naik dari 5.0 ke 5.1:** matikan daya mesin, lalu upload 5.1 dan pindahkan kabel emergency stop dari kontak NO ke NC dalam satu kali pengerjaan. Program 5.0 dengan kabel NC **tidak** menghentikan mesin saat tombol ditekan. Waktu yang tersimpan tidak perlu diatur ulang.

### 5.0

- Relay aktif LOW dibuat fail-safe
- Watchdog 2 detik, timeout dan pemulihan bus I2C
- LCD diinisialisasi ulang setelah relay berpindah
- Debounce footswitch diperkuat
- EEPROM 32-bit dengan pemindahan data otomatis dari versi 4.7

## Lisensi

Hak Cipta © 2026 AGUS F (Engineering)

Kode dan dokumentasi ini memakai [GNU General Public License v3.0](https://www.gnu.org/licenses/gpl-3.0.html) atau versi sesudahnya. Syarat lengkapnya ada di file [LICENSE](../LICENSE).

Program ini diberikan tanpa jaminan apa pun. Keselamatan mesin menjadi tanggung jawab pemasang dan pemakai.

Library dan foto komponen mengikuti lisensi pemiliknya masing-masing.

---

Dikembangkan oleh **AGUS F (Engineering)** · [github.com/sembre](https://github.com/sembre)
