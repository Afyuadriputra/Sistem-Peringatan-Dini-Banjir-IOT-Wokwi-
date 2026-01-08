#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/* ============================================================
   [KONFIGURASI LCD I2C]
   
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
const float JARAK_BAHAYA_MAX  = 8.0;   
const float JARAK_WASPADA_MAX = 15.0; 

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

  long durasi = pulseIn(ECHO_PIN, HIGH, 30000); 
  if (durasi == 0) return -1;                  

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
