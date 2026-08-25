# TA-Fahinsa
# EMS Fuzzy Logic Sugeno v2

## Energy Management System Berbasis ESP32 DevKitC

Project ini merupakan implementasi **Energy Management System (EMS)** berbasis **ESP32 DevKitC** dengan metode **Fuzzy Logic Sugeno** untuk membaca tegangan dan arus, menentukan kondisi kelistrikan, mengendalikan relay proteksi, serta menyediakan dashboard monitoring melalui **Wi-Fi Access Point yang dibuat langsung oleh ESP32**.

Sistem dirancang sebagai sistem **standalone/local**. ESP32 berfungsi sebagai controller, pengolah fuzzy, penyimpan konfigurasi, penyimpan histori sementara, Wi-Fi Access Point, dan web server.

Tidak diperlukan:

- Internet
- XAMPP
- Apache
- PHP
- MySQL
- Server komputer eksternal

Arsitektur utama:

```text
ZMPT101B ──┐
           ├──> ESP32 DevKitC ──> Fuzzy Sugeno ──> Relay
ACS712  ───┘          │
                      ├──> History Buffer
                      ├──> NVS Configuration
                      └──> Web Server
                              │
                         Wi-Fi Access Point
                              │
                    ┌─────────┴─────────┐
                    │                   │
                  Laptop              HP/Tablet
                    │                   │
                    └──── Browser ──────┘
                              │
                         Dashboard EMS
```

---

# 1. Fungsi Sistem

Sistem menjalankan fungsi berikut:

1. Membaca tegangan AC dari ZMPT101B melalui ADC ESP32.
2. Membaca arus AC dari ACS712 melalui ADC ESP32.
3. Mengolah sinyal ADC menjadi nilai RMS.
4. Menggunakan parameter kalibrasi untuk memperoleh nilai tegangan dan arus aktual.
5. Menghitung daya semu dari tegangan dan arus.
6. Mengakumulasi energi semu dalam satuan VAh.
7. Melakukan fuzzifikasi tegangan dan arus.
8. Menjalankan 9 rule Fuzzy Sugeno.
9. Melakukan defuzzifikasi menggunakan weighted average.
10. Menghasilkan nilai fuzzy 0–100.
11. Mengklasifikasikan kondisi menjadi `AMAN`, `WASPADA`, atau `BAHAYA`.
12. Mengendalikan relay berdasarkan hasil keputusan fuzzy.
13. Mendeteksi indikasi arus ketika relay OFF.
14. Menyimpan konfigurasi menggunakan NVS.
15. Menyimpan histori pengukuran pada buffer RAM/PSRAM jika tersedia.
16. Menyediakan dashboard web lokal.
17. Menyediakan halaman kalibrasi.
18. Menyediakan halaman pengaturan.
19. Menyediakan mode simulasi dan ramp untuk pengujian.
20. Menyediakan ekspor histori dalam format CSV.

---

# 2. Hardware dan GPIO

| Komponen | Fungsi | GPIO ESP32 |
|---|---|---:|
| ESP32 DevKitC | Controller utama | - |
| ZMPT101B | Sensor tegangan AC | GPIO 34 |
| ACS712 5A | Sensor arus AC | GPIO 35 |
| Relay | Proteksi/pemutusan beban | GPIO 26 |
| Tombol reset konfigurasi | Reset NVS | GPIO 0 |

GPIO 34 dan GPIO 35 digunakan sebagai input ADC. Relay menggunakan logika **active-low** secara default.

> **Catatan keselamatan:** ZMPT101B dan ACS712 terhubung dengan rangkaian listrik AC. Pengujian sisi AC harus dilakukan dengan prosedur keselamatan listrik yang sesuai.

---

# 3. Software yang Digunakan

## 3.1 Arduino IDE

Arduino IDE digunakan untuk membuka, mengompilasi, dan mengunggah program ke ESP32 DevKitC.

## 3.2 Web Browser

Browser digunakan untuk membuka dashboard yang disediakan langsung oleh ESP32 melalui Wi-Fi Access Point.

Browser tidak membutuhkan internet setelah terhubung ke AP ESP32.

---

# 4. Library yang Dibutuhkan

Library eksternal yang perlu tersedia di Arduino IDE:

| Library | Fungsi | Status |
|---|---|---|
| **ESPAsyncWebServer** | Web server dan endpoint HTTP pada ESP32 | Wajib |
| **AsyncTCP** | Dependensi komunikasi TCP untuk ESPAsyncWebServer pada ESP32 | Wajib |

Library berikut merupakan bagian dari core ESP32/Arduino sehingga tidak perlu dipasang sebagai library terpisah:

| Library/API | Fungsi |
|---|---|
| `Arduino.h` | Fungsi dasar Arduino/ESP32 |
| `WiFi.h` | Wi-Fi Access Point |
| `LittleFS.h` | Penyimpanan file dashboard pada flash |
| `Preferences.h` | Penyimpanan konfigurasi NVS |
| `freertos/*` | Task dan semaphore FreeRTOS |
| `esp_task_wdt.h` | Task Watchdog Timer |
| `math.h`/fungsi matematika Arduino | Perhitungan RMS dan fuzzy |

Project **tidak menggunakan library khusus untuk ZMPT101B atau ACS712**. Kedua sensor dibaca langsung menggunakan ADC ESP32 dan diproses oleh program.

### Instalasi library eksternal

Di Arduino IDE buka:

```text
Sketch
→ Include Library
→ Manage Libraries...
```

Cari dan install:

```text
ESPAsyncWebServer
AsyncTCP
```

Jika Arduino IDE meminta dependency, pastikan dependency untuk ESP32 juga tersedia.

---

# 5. Pengaturan Arduino IDE / Tools

Project ini menggunakan **ESP32 DevKitC**, bukan ESP32-S3.

Setelah ESP32 board package terpasang, gunakan pengaturan berikut sebagai konfigurasi project:

| Menu Tools | Setting |
|---|---|
| Board | **ESP32 Dev Module** |
| Upload Speed | **460800** |
| CPU Frequency | **240MHz (WiFi/BT)** |
| Flash Frequency | **80MHz** |
| Flash Mode | **QIO** |
| Flash Size | **4MB (32Mb)** |
| Partition Scheme | **Default 4MB with spiffs** |
| Core Debug Level | **None** |
| PSRAM | **Disabled / tidak digunakan** |
| Port | COM port ESP32 DevKitC |
| Programmer | **Esptool** jika pilihan tersedia |

> Nama menu dapat sedikit berbeda tergantung versi ESP32 board package yang terpasang. Yang paling penting untuk project ini adalah menggunakan board **ESP32 Dev Module**, flash **4 MB**, dan **tidak mengaktifkan konfigurasi PSRAM**.

### Mengapa PSRAM tidak digunakan?

Hardware project ini adalah **ESP32 DevKitC**, bukan ESP32-S3 N16R8. Program memang mempunyai pemeriksaan `psramFound()` sebagai fallback agar dapat memakai buffer histori yang lebih besar pada hardware yang memiliki PSRAM, tetapi project ini tidak membutuhkan PSRAM untuk menjalankan fungsi utamanya.

Pada ESP32 DevKitC tanpa PSRAM, program otomatis menggunakan heap internal untuk buffer histori.

---

# 6. Cara Upload Program

1. Install Arduino IDE.
2. Install board package ESP32 melalui Board Manager.
3. Pilih board:

```text
Tools
→ Board
→ esp32
→ ESP32 Dev Module
```

4. Sambungkan ESP32 DevKitC melalui USB.
5. Pilih COM port ESP32.
6. Pastikan pengaturan Tools sesuai bagian sebelumnya.
7. Buka file:

```text
EMS_Fuzzy_Sugeno_v2.ino
```

8. Pastikan seluruh file project berada dalam satu folder.
9. Compile dengan **Verify/Compile**.
10. Upload dengan **Upload**.
11. Jika ESP32 meminta bootloader saat upload, tekan tombol **BOOT** pada board sesuai kebutuhan kemudian lepaskan setelah proses upload dimulai.
12. Buka Serial Monitor.
13. Gunakan baud rate:

```text
115200
```

---

# 7. LittleFS

Project menggunakan LittleFS untuk menyediakan file halaman web:

```text
/style.css
/dashboard.html
/kalibrasi.html
/setting.html
/uji.html
```

Namun project ini memiliki mekanisme **pembuatan file default otomatis** saat LittleFS berhasil di-mount.

Program menjalankan:

```cpp
LittleFS.begin(true);
```

kemudian membuat file dashboard apabila file tersebut belum tersedia.

Dengan mekanisme ini, project tidak bergantung pada proses upload filesystem terpisah untuk membuat halaman default.

---

# 8. Cara Kerja Sistem

## Tahap 1 — Inisialisasi

Saat ESP32 menyala, sistem:

1. Mengaktifkan Serial Monitor.
2. Mengatur GPIO relay.
3. Membaca tombol reset konfigurasi.
4. Mengatur ADC 12-bit.
5. Mengatur attenuasi ADC 11 dB.
6. Membuat mutex untuk data bersama.
7. Menyiapkan buffer histori.
8. Membaca konfigurasi dari NVS.
9. Mengaktifkan LittleFS.
10. Melakukan pengukuran offset sensor.
11. Membuat Wi-Fi Access Point.
12. Menjalankan web server.
13. Mengaktifkan Watchdog.
14. Menjalankan task sensor/fuzzy dan network.

## Tahap 2 — Wi-Fi Access Point

ESP32 membuat jaringan Wi-Fi sendiri.

Default:

```text
SSID     : EMS-FuzzySugeno-UNY
Password : emsfuzzy123
```

Alamat IP Access Point diperoleh dari:

```cpp
WiFi.softAPIP()
```

Umumnya jaringan SoftAP ESP32 menggunakan alamat lokal seperti:

```text
192.168.4.1
```

Gunakan alamat yang ditampilkan pada Serial Monitor sebagai alamat utama.

## Tahap 3 — Pembacaan Sensor

ZMPT101B dan ACS712 menghasilkan sinyal analog yang dibaca melalui ADC.

Program mengambil beberapa sampel ADC dalam `SAMPLE_WINDOW`.

Nilai default:

```text
SAMPLE_WINDOW = 800 sampel
```

Nilai ADC dikonversi menjadi milivolt berdasarkan referensi ADC yang digunakan program, kemudian dihitung RMS.

## Tahap 4 — Kalibrasi

Hasil RMS sensor belum langsung dianggap sebagai nilai aktual. Nilai tersebut dikonversi menggunakan parameter kalibrasi.

Tegangan:

```text
Vaktual = CAL_V_SLOPE × Vadc_rms + CAL_V_OFFSET
```

Arus:

```text
Iaktual = (Iadc_rms / sensitivitas_ACS712)
          × CAL_I_SLOPE + CAL_I_OFFSET
```

## Tahap 5 — Perhitungan Daya dan Energi

Daya semu dihitung dari:

```text
S = V × I
```

Energi semu diakumulasi berdasarkan waktu operasi:

```text
E = S × t
```

Hasil ditampilkan pada dashboard dan disimpan pada histori selama buffer tersedia.

## Tahap 6 — Fuzzy Sugeno

Nilai tegangan dan arus menjadi input Fuzzy Logic.

Tegangan memiliki tiga membership:

```text
Rendah
Normal
Tinggi
```

Arus memiliki tiga membership:

```text
Kecil
Sedang
Besar
```

Kombinasi menghasilkan 9 rule.

## Tahap 7 — Inferensi

Firing strength setiap rule dihitung menggunakan operator `MIN`:

```text
α = MIN(μTegangan, μArus)
```

## Tahap 8 — Defuzzifikasi

Nilai keluaran Sugeno dihitung menggunakan weighted average:

```text
Z = Σ(αᵢ × zᵢ) / Σαᵢ
```

Nilai konsekuen rule:

```text
0   = Aman
50  = Waspada
100 = Bahaya
```

## Tahap 9 — Decision Engine

Hasil fuzzy diterjemahkan menjadi kondisi:

| Nilai Z | Kondisi |
|---:|---|
| `< 40` | AMAN |
| `40 sampai < 80` | WASPADA |
| `≥ 80` | BAHAYA |

## Tahap 10 — Proteksi Relay

Relay mengikuti keputusan sistem:

```text
Z < 80  → Relay ON
Z ≥ 80  → Relay OFF
```

Relay menggunakan konfigurasi active-low secara default.

## Tahap 11 — Monitoring Web

ESP32 menjalankan web server sendiri.

Browser mengakses:

```text
http://IP-ESP32/
```

Dashboard mengambil data langsung dari endpoint ESP32 seperti:

```text
/api/data
/api/config
/api/history
/api/export.csv
```

Tidak ada database server eksternal dalam arsitektur ini.

---

# 9. Kalibrasi Sensor

Kalibrasi merupakan bagian penting karena nilai ADC ESP32 dan karakteristik modul sensor tidak otomatis sama dengan nilai alat ukur referensi.

## 9.1 Kalibrasi Offset Saat Boot

Saat startup, program menjalankan `calibrateOffsets()`.

Program membaca:

```text
N = 2000 sampel
```

dengan interval:

```text
delayMicroseconds(100)
```

Hasil rata-rata digunakan sebagai:

```text
voltageOffsetADC_mV
currentOffsetADC_mV
```

### Kondisi saat kalibrasi offset

Sebelum menyalakan sistem:

1. Pastikan kondisi sensor sesuai prosedur pengujian.
2. Pastikan tidak ada beban yang menyebabkan arus pada ACS712 untuk proses offset arus.
3. Biarkan pembacaan stabil.
4. Nyalakan/reset ESP32.
5. Jangan mengubah kondisi sensor selama proses offset berlangsung.

---

# 10. Kalibrasi Tegangan

Buka:

```text
Wi-Fi ESP32
→ Browser
→ http://IP-ESP32/kalibrasi
```

Halaman kalibrasi menampilkan:

- Vadc RMS
- Iadc RMS
- Tegangan hasil perhitungan
- Arus hasil perhitungan

Parameter tegangan:

```text
CAL_V_SLOPE
CAL_V_OFFSET
```

Gunakan alat ukur tegangan referensi sebagai pembanding.

Secara sederhana, apabila hasil sensor berbeda dari alat ukur referensi, sesuaikan `CAL_V_SLOPE` dan/atau `CAL_V_OFFSET` sampai hasil pembacaan mendekati nilai referensi.

### Contoh konsep kalibrasi

Jika:

```text
Tegangan referensi = 220 V
Tegangan sistem     = 215 V
```

maka parameter kalibrasi perlu disesuaikan sehingga hasil sistem mendekati 220 V.

Setelah nilai diperoleh:

```text
Simpan Kalibrasi
```

Parameter disimpan ke NVS sehingga tetap tersedia setelah restart.

---

# 11. Kalibrasi Arus

Parameter yang tersedia:

```text
Sensitivitas ACS712
CAL_I_SLOPE
CAL_I_OFFSET
```

Default sensitivitas ACS712 5 A:

```text
185 mV/A
```

Gunakan alat ukur arus referensi.

Langkah umum:

1. Pastikan offset arus sudah dilakukan.
2. Jalankan beban dengan arus yang diketahui.
3. Bandingkan pembacaan EMS dengan alat ukur referensi.
4. Sesuaikan `CAL_I_SLOPE` untuk koreksi skala.
5. Sesuaikan `CAL_I_OFFSET` bila terdapat selisih offset.
6. Simpan kalibrasi.
7. Matikan/nyalakan kembali sistem dan verifikasi hasilnya.

> Nilai kalibrasi akhir harus ditentukan berdasarkan hasil pengukuran aktual dengan alat ukur referensi. README ini tidak menetapkan angka kalibrasi akhir karena nilainya bergantung pada sensor, modul, rangkaian, dan hasil pengujian hardware yang digunakan.

---

# 12. Penyimpanan Konfigurasi NVS

Konfigurasi disimpan menggunakan `Preferences` dengan namespace:

```text
emscfg
```

Data yang disimpan meliputi:

- SSID AP
- Password AP
- Kalibrasi tegangan
- Sensitivitas ACS712
- Kalibrasi arus
- Logika relay
- Interval pembacaan
- Interval logging
- Parameter membership fuzzy
- Threshold fuzzy

Dengan demikian perubahan konfigurasi tidak hilang ketika ESP32 restart.

---

# 13. Reset Konfigurasi

GPIO reset konfigurasi:

```text
GPIO 0
```

GPIO menggunakan:

```cpp
INPUT_PULLUP
```

Jika tombol reset ditekan ketika startup, program menghapus konfigurasi NVS dan kembali menggunakan nilai default.

---

# 14. Dashboard Web Lokal

Dashboard dapat diakses melalui browser setelah perangkat terhubung ke Wi-Fi ESP32.

Menu utama:

```text
Dashboard
Kalibrasi
Setting
Uji Sistem
Ekspor CSV
```

Dashboard menampilkan:

- Tegangan
- Arus
- Daya semu
- Energi semu
- Output fuzzy
- Status fuzzy
- Status relay
- Indikasi leakage
- Grafik histori tegangan
- Grafik histori arus
- Status sistem

---

# 15. Histori Data

Histori disimpan pada buffer sirkular di memori.

Program mencoba menggunakan PSRAM jika tersedia:

```text
PSRAM tersedia → kapasitas 5000 entry
PSRAM tidak tersedia → kapasitas 300 entry
```

Karena hardware utama project adalah ESP32 DevKitC tanpa PSRAM, sistem normalnya menggunakan **heap internal dengan kapasitas fallback**.

Histori dapat diakses melalui:

```text
/api/history
```

dan diekspor melalui:

```text
/api/export.csv
```

Histori ini merupakan penyimpanan sementara pada memori ESP32, bukan database permanen.

---

# 16. Mode Simulasi dan Pengujian

Halaman:

```text
/uji
```

menyediakan simulasi input agar algoritma fuzzy dapat diuji tanpa harus mengubah kondisi listrik secara langsung.

Fitur:

- SIM ON/OFF
- Set tegangan manual
- Set arus manual
- Ramp tegangan
- Ramp arus
- Stop ramp

Contoh pengujian:

```text
Tegangan = 225 V
Arus     = 1.5 A
```

Kemudian amati:

```text
Membership
→ Rule aktif
→ Output fuzzy
→ Status
→ Relay
```

Mode simulasi digunakan untuk pengujian algoritma dan presentasi. Untuk pengujian sensor nyata, mode simulasi harus dimatikan.

---

# 17. FreeRTOS

Program membagi pekerjaan menjadi dua task utama:

```text
Core 1
└── sensorFuzzyTask
    ├── pembacaan sensor
    ├── perhitungan RMS
    ├── fuzzy
    ├── decision
    └── relay

Core 0
└── networkTask
    └── proses jaringan/web
```

Data bersama dilindungi menggunakan semaphore/mutex.

---

# 18. Watchdog

Program menggunakan Task Watchdog dengan timeout:

```text
5 detik
```

Tujuannya untuk membantu mendeteksi task yang mengalami kondisi tidak normal.

---

# 19. Struktur File Project

```text
EMS_Fuzzy_Sugeno_v2/
├── EMS_Fuzzy_Sugeno_v2.ino
├── Globals.h
├── Globals.cpp
├── Sensors.h
├── Sensors.cpp
├── FuzzyLogic.h
├── FuzzyLogic.cpp
├── NvsStorage.h
├── NvsStorage.cpp
├── HistoryBuffer.h
├── HistoryBuffer.cpp
├── SerialCommands.h
├── SerialCommands.cpp
├── WebPages.h
├── WebPages.cpp
├── WebServer.h
├── WebServer.cpp
├── RtosTasks.h
├── RtosTasks.cpp
└── README.md
```

---

# 20. Troubleshooting

## ESP32 tidak muncul di Port

- Pastikan kabel USB mendukung data.
- Periksa driver USB-to-Serial sesuai board.
- Tutup Serial Monitor lain yang sedang menggunakan COM port.
- Cabut dan pasang kembali ESP32.

## Upload gagal

- Pastikan Board = `ESP32 Dev Module`.
- Pastikan COM port benar.
- Coba Upload Speed `460800`.
- Tekan tombol BOOT saat proses upload mulai jika diperlukan.

## Program berhasil upload tetapi dashboard tidak terbuka

Periksa Serial Monitor 115200 baud.

Cari baris:

```text
Dashboard: http://...
```

Hubungkan HP/laptop ke SSID ESP32, kemudian buka alamat IP tersebut di browser.

## Sensor menunjukkan nilai tidak sesuai

Periksa:

1. Wiring sensor.
2. Tegangan supply sensor.
3. Offset sensor.
4. Parameter kalibrasi.
5. Sensitivitas ACS712.
6. Alat ukur referensi.

## Relay bekerja terbalik

Buka halaman Setting dan periksa:

```text
Relay Active-Low
```

Default program:

```text
LOW = ON
HIGH = OFF
```

---

# 21. Alur Penggunaan Sistem

```text
1. Sambungkan ESP32 DevKitC
          ↓
2. Upload program
          ↓
3. Buka Serial Monitor 115200
          ↓
4. ESP32 membuat Wi-Fi AP
          ↓
5. Hubungkan HP/Laptop ke Wi-Fi ESP32
          ↓
6. Buka IP ESP32 pada browser
          ↓
7. Kalibrasi sensor
          ↓
8. Verifikasi tegangan dan arus
          ↓
9. Aktifkan sistem monitoring
          ↓
10. Sensor membaca V dan I
          ↓
11. RMS + kalibrasi
          ↓
12. Fuzzy Sugeno
          ↓
13. Decision Engine
          ↓
14. Relay ON/OFF
          ↓
15. Data ditampilkan pada Dashboard
          ↓
16. Histori dapat diekspor CSV
```

---

# 22. Ringkasan Konfigurasi Final

### Hardware

```text
Controller : ESP32 DevKitC
Voltage    : ZMPT101B → GPIO 34
Current    : ACS712 5A → GPIO 35
Relay      : GPIO 26
Reset      : GPIO 0
```

### Fuzzy

```text
Input 1 : Tegangan
Input 2 : Arus
Metode  : Sugeno orde nol
Rule    : 9 rule
Output  : 0 / 50 / 100
```

### Decision

```text
0   – <40  : AMAN
40  – <80  : WASPADA
80  – 100  : BAHAYA
```

### Relay

```text
Z < 80     : ON
Z >= 80    : OFF
```

### Network

```text
Mode       : Wi-Fi Access Point
Web Server : ESP32
Dashboard  : Browser
Internet   : Tidak diperlukan
XAMPP      : Tidak digunakan
MySQL      : Tidak digunakan
```

### Penyimpanan

```text
Konfigurasi : NVS / Preferences
Web files   : LittleFS
History     : RAM/PSRAM buffer
Export      : CSV
```

---

# 23. Catatan Implementasi

README ini mengikuti implementasi source code project **EMS_Fuzzy_Sugeno_v2**. Web monitoring pada project ini dijalankan langsung oleh ESP32 melalui `ESPAsyncWebServer` dan Wi-Fi Access Point. Sistem tidak membutuhkan server eksternal untuk menjalankan dashboard.

Parameter kalibrasi akhir harus ditentukan berdasarkan hasil pengujian hardware aktual. Nilai default pada program digunakan sebagai nilai awal dan dapat disimpan kembali melalui NVS setelah proses kalibrasi.
