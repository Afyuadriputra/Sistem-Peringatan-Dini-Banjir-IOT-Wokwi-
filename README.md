# Sistem Peringatan Dini Banjir (IoT-ready) — Arduino Uno + HC-SR04 + LCD I2C + LED + Buzzer (Wokwi)

Proyek ini adalah **Sistem Peringatan Dini Banjir** sederhana yang mudah dipahami orang awam. Sistem membaca **jarak permukaan air ke sensor** menggunakan **HC-SR04**.  
**Semakin dekat air ke sensor → semakin bahaya**.

Output sistem:
- **LCD 20x4 I2C** menampilkan jarak air dan kondisi (AMAN / WASPADA / BAHAYA)
- **LED** indikator warna (Hijau / Kuning / Merah)
- **Buzzer** bunyi berbeda untuk **WASPADA** dan **BAHAYA**

> Catatan: Walaupun judulnya “IoT-ready”, versi ini masih offline (lokal). Namun logika dan statusnya sudah siap jika nanti ingin ditambah modul IoT (misalnya ESP32 + MQTT/HTTP).

---

## 1. Gambaran Cara Kerja (Untuk Orang Awam)

Sensor ultrasonic HC-SR04 bekerja seperti “sonar”:
1. Sensor mengirim gelombang suara ultrasonik.
2. Gelombang memantul dari permukaan air.
3. Sensor menghitung waktu pantulannya, lalu diubah menjadi **jarak (cm)**.

Interpretasi jarak:
- **Jarak besar** → air masih jauh dari sensor → **AMAN**
- **Jarak sedang** → air mulai mendekat → **WASPADA**
- **Jarak kecil** → air sudah dekat → **BAHAYA**

---

## 2. Komponen yang Digunakan

1. **Arduino Uno**
2. **HC-SR04** (Sensor Ultrasonic)
3. **LCD 20x4 I2C** (LCD2004 I2C)
4. **LED Hijau, Kuning, Merah**
5. **Resistor 220Ω** (masing-masing 1 untuk setiap LED)
6. **Buzzer**
7. **Breadboard** (untuk distribusi 5V dan GND)
8. Kabel jumper

---

## 3. Wiring / Rangkaian (Pin-to-Pin)

### 3.1 Distribusi Daya lewat Breadboard (Disarankan)
Agar rapi:
- **Arduino 5V → rail merah (+) breadboard**
- **Arduino GND → rail biru (–) breadboard**

Semua komponen ambil:
- **VCC** dari rail merah
- **GND** dari rail biru

> Penting: Semua komponen harus punya **common ground** (GND tersambung jadi satu).

---

### 3.2 Wiring HC-SR04
| HC-SR04 | Arduino |
|---|---|
| VCC | 5V (rail + breadboard) |
| GND | GND (rail - breadboard) |
| TRIG | D9 |
| ECHO | D8 |

---

### 3.3 Wiring LCD 20x4 I2C (LCD2004 I2C)
| LCD I2C | Arduino Uno |
|---|---|
| VCC | 5V (rail + breadboard) |
| GND | GND (rail - breadboard) |
| SDA | A4 |
| SCL | A5 |

> Arduino Uno: **A4 = SDA**, **A5 = SCL**

---

### 3.4 Wiring LED (dengan resistor 220Ω)
Gunakan resistor seri pada kaki **anoda** LED (kaki panjang) agar LED aman.

| LED | Arduino | Catatan |
|---|---|---|
| Hijau | D2 | D2 → resistor 220Ω → anoda LED, katoda LED → GND |
| Kuning | D3 | D3 → resistor 220Ω → anoda LED, katoda LED → GND |
| Merah | D4 | D4 → resistor 220Ω → anoda LED, katoda LED → GND |

---

### 3.5 Wiring Buzzer
| Buzzer | Arduino |
|---|---|
| (+) | D5 |
| (–) | GND (rail - breadboard) |

> Di Wokwi, buzzer sering bertipe “passive”, jadi kita memakai `tone()` agar pasti bunyi.

---

## 4. Output yang Ditampilkan di LCD (Mudah Dipahami)

LCD menampilkan:
- **Baris 1:** `Jarak air: xx.x cm`
- **Baris 2:** `Kondisi : AMAN/WASPADA/BAHAYA`
- **Baris 3:** `Air jauh = AMAN`
- **Baris 4:** `Air dekat=BAHAYA`

Dengan ini, orang awam tidak perlu memahami “tinggi air”, cukup lihat **jarak air**.

---

## 5. Logika Status (Threshold)

Status ditentukan dari **jarak air ke sensor** (cm):

- **BAHAYA** jika `jarak <= JARAK_BAHAYA_MAX`
- **WASPADA** jika `jarak <= JARAK_WASPADA_MAX`
- **AMAN** jika `jarak > JARAK_WASPADA_MAX`

Contoh nilai default (bisa kamu ubah):
- `JARAK_BAHAYA_MAX = 8 cm`
- `JARAK_WASPADA_MAX = 15 cm`

> Semakin kecil jaraknya berarti air semakin naik (mendekati sensor).

---

## 6. Pola Bunyi Buzzer (WASPADA vs BAHAYA)

Agar beda dan mudah dikenali:

### WASPADA
- Frekuensi: **800 Hz**
- Pola: **beep pelan & jarang**
  - ON 200 ms, OFF 800 ms

### BAHAYA
- Frekuensi: **1200 Hz**
- Pola: **beep cepat & tegas**
  - ON 150 ms, OFF 150 ms

> Implementasi buzzer memakai `millis()` (non-blocking) agar pembacaan sensor & update LCD tetap lancar.

---

## 7. Cara Menjalankan di Wokwi

1. Buka Wokwi dan buat project **Arduino Uno**
2. Tambahkan komponen:
   - Arduino Uno
   - HC-SR04
   - LCD2004 I2C
   - 3 LED + 3 resistor 220Ω
   - Buzzer
   - Breadboard
3. Wiring sesuai tabel di atas
4. Copy-paste kode `sketch.ino`
5. Klik **Start Simulation**
6. Uji dengan mengubah jarak HC-SR04 (di Wokwi biasanya bisa diset pada properti sensor)

---

## 8. Kode Program (sketch.ino)

> Copy-paste seluruh kode berikut ke `sketch.ino`.

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/* ============================================================
   [KONFIGURASI LCD I2C]
   - Umumnya 0x27 di Wokwi (kadang 0x3F)
   ============================================================ */
LiquidCrystal_I2C lcd(0x27, 20, 4);

/* ============================================================
   [PIN MAPPING]
   ============================================================ */
#define TRIG_PIN    9
#define ECHO_PIN    8

#define LED_HIJAU   2
#define LED_KUNING  3
#define LED_MERAH   4
#define BUZZER      5

/* ============================================================
   [PARAMETER SISTEM - THRESHOLD JARAK]
   - Semakin kecil jarak -> air semakin dekat -> semakin bahaya
   ============================================================ */
const float JARAK_BAHAYA_MAX  = 8.0;   // <= 8 cm  -> BAHAYA
const float JARAK_WASPADA_MAX = 15.0;  // <= 15 cm -> WASPADA
// > 15 cm -> AMAN

/* ============================================================
   [PARAMETER SISTEM - BUZZER]
   ============================================================ */
const int BUZZER_FREQ_WASPADA = 800;   // Hz
const int BUZZER_FREQ_BAHAYA  = 1200;  // Hz

const unsigned long BEEP_ON_WASPADA  = 200;
const unsigned long BEEP_OFF_WASPADA = 800;

const unsigned long BEEP_ON_BAHAYA   = 150;
const unsigned long BEEP_OFF_BAHAYA  = 150;

/* ============================================================
   [PARAMETER SISTEM - LOOP]
   ============================================================ */
const unsigned long LOOP_DELAY_MS = 300;  // refresh sensor/LCD (ms)

/* ============================================================
   [TIPE STATUS]
   ============================================================ */
enum StatusLevel { AMAN, WASPADA, BAHAYA, ERROR_BACA };

/* ============================================================
   [FUNGSI 1] bacaJarakCM()
   - Mengukur jarak (cm) dari HC-SR04 ke permukaan air
   - Return: jarak cm, atau -1 jika gagal/timeout
   ============================================================ */
float bacaJarakCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30ms
  if (durasi == 0) return -1;                  // gagal baca

  return (durasi * 0.0343f) / 2.0f;
}

/* ============================================================
   [FUNGSI 2] tentukanStatusDariJarak()
   - Menentukan status berdasarkan JARAK air ke sensor
   - jarak kecil = air dekat = bahaya
   ============================================================ */
StatusLevel tentukanStatusDariJarak(float jarakCM) {
  if (jarakCM < 0) return ERROR_BACA;

  if (jarakCM <= JARAK_BAHAYA_MAX)  return BAHAYA;
  if (jarakCM <= JARAK_WASPADA_MAX) return WASPADA;
  return AMAN;
}

/* ============================================================
   [FUNGSI 3] applyOutput()
   - Mengatur LED dan buzzer sesuai status
   - Buzzer pakai tone() agar bunyi di Wokwi (passive buzzer)
   - Menggunakan millis() agar tidak mengganggu loop (non-blocking)
   ============================================================ */
void applyOutput(StatusLevel status) {
  static unsigned long lastMillis = 0;
  static bool buzzerOn = false;

  unsigned long now = millis();

  // Reset LED (default off)
  digitalWrite(LED_HIJAU, LOW);
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_MERAH, LOW);

  // Helper: matikan buzzer kalau perlu
  auto stopBuzzer = [&]() {
    noTone(BUZZER);
    buzzerOn = false;
  };

  switch (status) {
    case AMAN:
      digitalWrite(LED_HIJAU, HIGH);
      stopBuzzer();
      break;

    case WASPADA:
      digitalWrite(LED_KUNING, HIGH);

      if (now - lastMillis >= (buzzerOn ? BEEP_ON_WASPADA : BEEP_OFF_WASPADA)) {
        lastMillis = now;
        buzzerOn = !buzzerOn;
        if (buzzerOn) tone(BUZZER, BUZZER_FREQ_WASPADA);
        else noTone(BUZZER);
      }
      break;

    case BAHAYA:
      digitalWrite(LED_MERAH, HIGH);

      if (now - lastMillis >= (buzzerOn ? BEEP_ON_BAHAYA : BEEP_OFF_BAHAYA)) {
        lastMillis = now;
        buzzerOn = !buzzerOn;
        if (buzzerOn) tone(BUZZER, BUZZER_FREQ_BAHAYA);
        else noTone(BUZZER);
      }
      break;

    case ERROR_BACA:
      // Fail-safe: tampilkan AMAN + buzzer off (bisa kamu ubah kalau mau)
      digitalWrite(LED_HIJAU, HIGH);
      stopBuzzer();
      break;
  }
}

/* ============================================================
   [FUNGSI 4] tampilkanLCD()
   - Output LCD untuk orang awam:
     Baris 0: Jarak air
     Baris 1: Kondisi (AMAN/WASPADA/BAHAYA)
     Baris 2: Penjelasan singkat
     Baris 3: Penjelasan singkat
   ============================================================ */
void tampilkanLCD(float jarakCM, StatusLevel status) {
  // Baris 0: jarak air
  lcd.setCursor(0, 0);
  lcd.print("Jarak air:       ");
  lcd.setCursor(10, 0);
  if (jarakCM < 0) {
    lcd.print("ERR ");
  } else {
    lcd.print(jarakCM, 1);
    lcd.print("cm");
  }

  // Baris 1: kondisi
  lcd.setCursor(0, 1);
  lcd.print("Kondisi :        ");
  lcd.setCursor(10, 1);
  switch (status) {
    case AMAN:       lcd.print("AMAN   "); break;
    case WASPADA:    lcd.print("WASPADA"); break;
    case BAHAYA:     lcd.print("BAHAYA "); break;
    case ERROR_BACA: lcd.print("ERROR  "); break;
  }

  // Baris 2 & 3: petunjuk yang mudah dipahami
  lcd.setCursor(0, 2);
  lcd.print("Air jauh = AMAN  ");
  lcd.setCursor(0, 3);
  lcd.print("Air dekat=BAHAYA ");
}

/* ============================================================
   [FUNGSI 5] initHardware()
   - Inisialisasi pin, LCD, tampilan awal
   ============================================================ */
void initHardware() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LED_HIJAU, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Flood Early Warn");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(800);
  lcd.clear();
}

/* ============================================================
   [SETUP]
   ============================================================ */
void setup() {
  initHardware();
}

/* ============================================================
   [LOOP UTAMA]
   - baca jarak -> tentukan status -> output -> tampil LCD
   ============================================================ */
void loop() {
  float jarak = bacaJarakCM();
  StatusLevel status = tentukanStatusDariJarak(jarak);

  applyOutput(status);
  tampilkanLCD(jarak, status);

  delay(LOOP_DELAY_MS);
}


