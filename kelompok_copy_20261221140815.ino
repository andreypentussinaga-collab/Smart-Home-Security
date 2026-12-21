#define BLYNK_TEMPLATE_ID "TMPL69h2PkwRg"
#define BLYNK_TEMPLATE_NAME "SmartSecurity"
#define BLYNK_AUTH_TOKEN "xzFdbmtQ7rk6xHMj9FHv_9UkzNceoFGo"

// Aktifkan log Blynk agar status koneksi terlihat di Serial Monitor
#define BLYNK_PRINT Serial

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <PubSubClient.h>

// ==================== KONFIGURASI WiFi ====================
char ssid[] = "Andre";
char pass[] = "12345678";

// ==================== KONFIGURASI MQTT JSON ====================
const char* mqtt_server     = "broker.emqx.io";
const int   mqtt_port       = 1883;
const char* mqtt_client_id  = "SmartSecurity_ESP32_01";
const char* mqtt_topic_json = "smartsecurity/data";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Alamat I2C umum: 0x27 (jika kosong, coba ganti ke 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==================== PIN SERVO & AKTUATOR ====================
// Servo Sensor Api (gerak 0-180 mencari api, lalu berhenti saat ketemu api) -> GPIO 19
Servo servoSensor;
const int pinServoSensor = 19;

// Servo Selang (mengikuti sudut servo sensor saat api ditemukan) -> GPIO 18
Servo servoSelang;
const int pinServoSelang = 18;

// Pompa Air Mini di GPIO 33 - Modul relay ACTIVE-LOW
const int pinPompa   = 33;
const int pompaAktif = LOW;  // ubah ke HIGH jika modul relay Anda ACTIVE-HIGH
const int pompaMati  = HIGH; // ubah ke LOW jika modul relay Anda ACTIVE-HIGH

// Pin Sensor (MQ-2 memakai pin AO, keduanya di ADC1: GPIO 34 & 35)
const int pinAsapAO = 34;
const int pinApi    = 35;

// Ambang batas sensor asap analog (ADC 0-4095; sesuaikan dengan kalibrasi sensor MQ-2 Anda)
const int batasAsap = 100;

// Pin Buzzer
const int buzzerAsap = 25;
const int buzzerApi  = 26;

// Pin LED
const int ledMerah = 14; // hidup hanya saat ada bahaya
const int ledHijau = 27; // hidup saat tidak ada bahaya (aman)

// Ambang batas api (ADC 0-4095; nilai < batasApi = api terdeteksi)
const int batasApi = 2000;

// Pengaturan gerak servo
const int sudutMinServo              = 0;
const int sudutMaxServo              = 180;
const int sudutStandbyServo          = 90;
const int langkahDerajatServo        = 5;
const unsigned long jedaLangkahServo = 20UL;

int posisiServoSensor = 90;
int posisiServoSelang = 90;
int arahServoSensor   = 1; // 1 = naik ke 180, -1 = turun ke 0
int sudutApiDitemukan = 90;
unsigned long waktuGerakServo = 0;

// Pelacakan LCD
bool statusAsapLCDTerakhir = false;
bool statusApiLCDTerakhir  = false;
bool lcdSudahDiinisialisasi  = false;

// Pelacakan Blynk & data telemetri
BlynkTimer timer;
unsigned long waktuCekWiFiMQTT   = 0;
unsigned long waktuCekBlynk      = 0;
unsigned long waktuPublishMQTTJSON = 0;
bool wifiSudahTercatat           = false;

int nilaiAsapTerakhir         = 0;
int nilaiApiTerakhir          = 0;
bool sedangBahayaTerakhir     = false;
bool pompaAktifStatusTerakhir = false;

void kirimMQTTJson(bool cetakSerial = true) {
  if (!mqttClient.connected()) return;

  char payloadJson[200];
  snprintf(
    payloadJson,
    sizeof(payloadJson),
    "{\"asap\":%d,\"api\":%d,\"status\":\"%s\",\"pompa\":%d,\"servo_sensor\":%d,\"servo_selang\":%d}",
    nilaiAsapTerakhir,
    nilaiApiTerakhir,
    sedangBahayaTerakhir ? "BAHAYA" : "AMAN",
    pompaAktifStatusTerakhir ? 1 : 0,
    posisiServoSensor,
    posisiServoSelang
  );

  bool ok = mqttClient.publish(mqtt_topic_json, payloadJson);
  if (cetakSerial) {
    Serial.print("[MQTT TX] ");
    Serial.print(mqtt_topic_json);
    Serial.print(ok ? " OK -> " : " GAGAL -> ");
    Serial.println(payloadJson);
  }
}

void kirimKeBlynk() {
  if (!Blynk.connected()) return;

  Blynk.virtualWrite(V0, nilaiAsapTerakhir);                         // Nilai Asap MQ-2 (0-4095)
  Blynk.virtualWrite(V1, nilaiApiTerakhir);                          // Nilai Api (0-4095)
  Blynk.virtualWrite(V2, sedangBahayaTerakhir ? "BAHAYA" : "AMAN"); // Status Bahaya
  Blynk.virtualWrite(V3, pompaAktifStatusTerakhir ? 1 : 0);         // Status Pompa (0/1)
  Blynk.virtualWrite(V4, posisiServoSensor);                        // Posisi Servo Sensor (0-180)
  Blynk.virtualWrite(V5, posisiServoSelang);                        // Posisi Servo Selang (0-180)
}

void kelolaKoneksiNonBlocking(unsigned long sekarang) {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiSudahTercatat) {
      wifiSudahTercatat = true;
      Serial.print("[WiFi] Terhubung ke ");
      Serial.print(ssid);
      Serial.print(" | IP: ");
      Serial.println(WiFi.localIP());
    }

    if (Blynk.connected()) {
      Blynk.run();
    } else if (sekarang - waktuCekBlynk >= 5000UL) {
      waktuCekBlynk = sekarang;
      Serial.println("[Blynk] Mencoba konek...");
      Blynk.connect(1500);
    }

    if (mqttClient.connected()) {
      mqttClient.loop();
    } else if (sekarang - waktuCekWiFiMQTT >= 5000UL) {
      waktuCekWiFiMQTT = sekarang;
      Serial.print("[MQTT] Menghubungkan ke ");
      Serial.print(mqtt_server);
      Serial.print(":");
      Serial.print(mqtt_port);
      Serial.print(" ... ");
      if (mqttClient.connect(mqtt_client_id)) {
        Serial.println("TERHUBUNG!");
        kirimMQTTJson(true);
      } else {
        Serial.print("GAGAL, rc=");
        Serial.println(mqttClient.state());
      }
    }
  } else {
    wifiSudahTercatat = false;
    if (sekarang - waktuCekWiFiMQTT >= 5000UL) {
      waktuCekWiFiMQTT = sekarang;
      Serial.print("[WiFi] Menghubungkan ke ");
      Serial.println(ssid);
      WiFi.begin(ssid, pass);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(pinAsapAO, INPUT);
  pinMode(pinPompa, OUTPUT);
  pinMode(buzzerAsap, OUTPUT);
  pinMode(buzzerApi, OUTPUT);
  pinMode(ledMerah, OUTPUT);
  pinMode(ledHijau, OUTPUT);

  // Awal mati agar tidak langsung hidup
  digitalWrite(pinPompa, pompaMati);
  digitalWrite(buzzerAsap, LOW);
  digitalWrite(buzzerApi, LOW);
  digitalWrite(ledMerah, LOW);
  digitalWrite(ledHijau, HIGH); // awal aman -> led hijau hidup

  // Inisialisasi Servo Sensor (GPIO 19) & Servo Selang (GPIO 18)
  servoSensor.attach(pinServoSensor, 500, 2400);
  servoSelang.attach(pinServoSelang, 500, 2400);
  servoSensor.write(posisiServoSensor);
  servoSelang.write(sudutStandbyServo);

  // Inisialisasi LCD I2C
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Sistem Aktif    ");
  lcd.setCursor(0, 1);
  lcd.print("Siap Monitoring ");

  // Mulai Wi-Fi, MQTT & konfigurasi Blynk secara non-blocking
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  mqttClient.setServer(mqtt_server, mqtt_port);
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(2000);

  // Kirim data ke Blynk setiap 1,5 detik
  timer.setInterval(1500L, kirimKeBlynk);
}

void loop() {
  unsigned long sekarang = millis();

  kelolaKoneksiNonBlocking(sekarang);
  timer.run();

  int nilaiAsap = analogRead(pinAsapAO);
  int nilaiApi  = analogRead(pinApi);

  bool asapTerdeteksi = (nilaiAsap > batasAsap);
  bool apiTerdeteksi  = (nilaiApi < batasApi);
  bool sedangBahaya   = (asapTerdeteksi || apiTerdeteksi);

  bool pompaAktifStatus = false;

  if (!apiTerdeteksi) {
    // Belum ada api: Servo Sensor (GPIO 19) gerak terus 0-180 derajat mencari api
    if (sekarang - waktuGerakServo >= jedaLangkahServo) {
      waktuGerakServo = sekarang;
      posisiServoSensor += arahServoSensor * langkahDerajatServo;

      if (posisiServoSensor >= sudutMaxServo) {
        posisiServoSensor = sudutMaxServo;
        arahServoSensor   = -1;
      } else if (posisiServoSensor <= sudutMinServo) {
        posisiServoSensor = sudutMinServo;
        arahServoSensor   = 1;
      }
      servoSensor.write(posisiServoSensor);
    }

    // Servo Selang (GPIO 18) kembali ke posisi standby & pompa mati
    if (posisiServoSelang != sudutStandbyServo) {
      if (sekarang - waktuGerakServo >= jedaLangkahServo) {
        waktuGerakServo = sekarang;
        if (posisiServoSelang < sudutStandbyServo) {
          posisiServoSelang += langkahDerajatServo;
          if (posisiServoSelang > sudutStandbyServo) posisiServoSelang = sudutStandbyServo;
        } else {
          posisiServoSelang -= langkahDerajatServo;
          if (posisiServoSelang < sudutStandbyServo) posisiServoSelang = sudutStandbyServo;
        }
        servoSelang.write(posisiServoSelang);
      }
    }
    pompaAktifStatus = false;
  } else {
    // Api ditemukan: Servo Sensor (GPIO 19) berhenti di sudut saat api terdeteksi
    sudutApiDitemukan = posisiServoSensor;
    servoSensor.write(sudutApiDitemukan);

    // Servo Selang (GPIO 18) mengikuti arah servo sensor
    if (posisiServoSelang != sudutApiDitemukan) {
      if (sekarang - waktuGerakServo >= jedaLangkahServo) {
        waktuGerakServo = sekarang;
        if (posisiServoSelang < sudutApiDitemukan) {
          posisiServoSelang += langkahDerajatServo;
          if (posisiServoSelang > sudutApiDitemukan) posisiServoSelang = sudutApiDitemukan;
        } else {
          posisiServoSelang -= langkahDerajatServo;
          if (posisiServoSelang < sudutApiDitemukan) posisiServoSelang = sudutApiDitemukan;
        }
        servoSelang.write(posisiServoSelang);
      }
      pompaAktifStatus = false; // tunggu selang tiba di sudut api dulu baru menyiram
    } else {
      servoSelang.write(sudutApiDitemukan);
      pompaAktifStatus = true;
    }
  }

  nilaiAsapTerakhir         = nilaiAsap;
  nilaiApiTerakhir          = nilaiApi;
  sedangBahayaTerakhir     = sedangBahaya;
  pompaAktifStatusTerakhir = pompaAktifStatus;

  // Kontrol Pompa & Buzzer
  digitalWrite(pinPompa,   pompaAktifStatus ? pompaAktif : pompaMati);
  digitalWrite(buzzerAsap, asapTerdeteksi   ? HIGH : LOW);
  digitalWrite(buzzerApi,  apiTerdeteksi    ? HIGH : LOW);

  // Kontrol LED: Merah (14) hanya saat bahaya; Hijau (27) saat tidak ada bahaya
  if (sedangBahaya) {
    digitalWrite(ledMerah, HIGH);
    digitalWrite(ledHijau, LOW);
  } else {
    digitalWrite(ledMerah, LOW);
    digitalWrite(ledHijau, HIGH);
  }

  // Update LCD 16x2 saat awal atau status berubah
  if (!lcdSudahDiinisialisasi || asapTerdeteksi != statusAsapLCDTerakhir) {
    lcd.setCursor(0, 0);
    lcd.print(asapTerdeteksi ? "ASAP: BAHAYA!   " : "ASAP: AMAN      ");
    statusAsapLCDTerakhir = asapTerdeteksi;
  }

  if (!lcdSudahDiinisialisasi || apiTerdeteksi != statusApiLCDTerakhir) {
    lcd.setCursor(0, 1);
    lcd.print(apiTerdeteksi ? "API : BAHAYA!   " : "API : AMAN      ");
    statusApiLCDTerakhir = apiTerdeteksi;
  }
  lcdSudahDiinisialisasi = true;

  if (sekarang - waktuPublishMQTTJSON >= 1500UL) {
    waktuPublishMQTTJSON = sekarang;
    kirimMQTTJson(true);
  }

  // Log Serial Monitor untuk cek cepat
  Serial.print("Asap: ");
  Serial.print(nilaiAsap);
  Serial.print(asapTerdeteksi ? " [ADA ASAP]" : " [AMAN]");  Serial.print(" | Api: ");
  Serial.print(nilaiApi);
  Serial.print(apiTerdeteksi ? " [ADA API]" : " [AMAN]");
  Serial.print(" | ServoSns(19): ");
  Serial.print(posisiServoSensor);
  Serial.print(" | ServoSlng(18): ");
  Serial.print(posisiServoSelang);
  Serial.print(" | Pompa(33): ");
  Serial.println(pompaAktifStatus ? "ON" : "OFF");

  delay(5);
}
