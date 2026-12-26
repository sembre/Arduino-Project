# Twisting Control Multi-Time (Arduino Uno)

Versi Arduino Uno dari Twisting Control Multi-Time System 5.1. Cara pakai, pengaman, dan pemecahan masalah ada di **[dokumentasi lengkap](../TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI/README.md)**.

![Skematik wiring Arduino Uno](../TWISTING_CONTROL_MULTI-TIME_SYSTEM_-_32_MODE_PROFESSIONAL_EDITI/docs/skematik-uno.png)

| Fungsi | Pin Uno |
|---|---|
| Relay IN (aktif LOW, jumper modul di L) | D2 |
| Footswitch start (NO ke GND) | D3 |
| TM1637 CLK / DIO | D4 / D5 |
| Emergency stop (NC ke GND) | D6 |
| Keypad baris R1–R4 | D7, D8, D9, D10 |
| Keypad kolom C1–C4 | D11, D12, A0, A1 |
| LCD I2C SDA / SCL | A4 / A5 |

> [!IMPORTANT]
> D6 harus tersambung ke GND lewat kontak NC supaya sistem bisa jalan. Kalau tombolnya belum dipasang, pasang jumper sementara dari D6 ke GND.

Skematik untuk dicetak: [Indonesia](Skematik_Wiring_Uno.pdf) · [English](Skematik_Wiring_Uno_EN.pdf) · [日本語](Skematik_Wiring_Uno_JP.pdf)

**Pengembang:** AGUS F (Engineering)
