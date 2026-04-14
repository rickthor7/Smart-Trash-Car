#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ==========================================
// 1. KONFIGURASI WIFI
// ==========================================
const char* ssid = "NAMA_WIFI_KAMU";       // Ganti dengan nama WiFi rumah/Hotspot HP
const char* password = "PASSWORD_WIFI_KAMU"; // Ganti dengan passwordnya
WebServer server(80);

// ==========================================
// 2. DEFINISI PIN (Sesuai Skema Wiring)
// ==========================================
#define PIN_SERVO 18
#define TRIG_PIN 5
#define ECHO_PIN 17
#define IR_KIRI 13
#define IR_KANAN 12

// Pin Driver Motor L298N
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 14

Servo servoTutup;
bool isDipanggil = false; // Status apakah robot sedang jalan

void setup() {
  Serial.begin(115200);

  // Setup Pin Mode
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IR_KIRI, INPUT);
  pinMode(IR_KANAN, INPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Setup Servo
  servoTutup.attach(PIN_SERVO);
  servoTutup.write(0); // Posisi awal tutup rapat (0 derajat)

  // Koneksi ke WiFi
  Serial.println("Menghubungkan ke WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung!");
  Serial.print("Buka IP ini di Browser HP: ");
  Serial.println(WiFi.localIP());

  // Routing Web Server Sederhana
  server.on("/", []() {
    String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
    html += "<style>body{text-align:center; font-family:Arial; margin-top:50px;} ";
    html += "button{padding:20px; font-size:20px; margin:10px; border-radius:10px; cursor:pointer;}</style></head><body>";
    html += "<h1>Smart Trash Can</h1>";
    html += "<button style=\"background-color:#4CAF50; color:white;\" onclick=\"location.href='/panggil'\">PANGGIL KE SINI</button><br>";
    html += "<button style=\"background-color:#f44336; color:white;\" onclick=\"location.href='/stop'\">STOP</button>";
    html += "</body></html>";
    server.send(200, "text/html", html);
  });

  // Jika tombol "Panggil" ditekan
  server.on("/panggil", []() {
    isDipanggil = true;
    server.sendHeader("Location", "/"); 
    server.send(303); // Redirect kembali ke halaman utama
  });

  // Jika tombol "Stop" ditekan
  server.on("/stop", []() {
    isDipanggil = false;
    berhenti();
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.begin();
}

void loop() {
  server.handleClient(); // Mendengarkan request dari Web/HP

  // ==========================================
  // FITUR 1: BUKA TUTUP OTOMATIS (Prioritas)
  // ==========================================
  long jarak = bacaUltrasonik();
  
  // Jika mendeteksi tangan dalam radius kurang dari 20 cm
  if (jarak > 0 && jarak < 20) {
    berhenti();           // Pastikan roda berhenti saat mau buang sampah
    servoTutup.write(90); // Servo menarik tutup 90 derajat
    delay(3000);          // Tunggu 3 detik biar kamu bisa masukin sampah
    servoTutup.write(0);  // Tutup kembali
  }

  // ==========================================
  // FITUR 2: LINE FOLLOWER (Panggil lewat WiFi)
  // ==========================================
  if (isDipanggil) {
    // Asumsi: Sensor IR membaca garis hitam = HIGH (1), putih = LOW (0)
    int sensorKiri = digitalRead(IR_KIRI);
    int sensorKanan = digitalRead(IR_KANAN);

    if (sensorKiri == LOW && sensorKanan == LOW) {
      maju(); // Jalan lurus
    } 
    else if (sensorKiri == HIGH && sensorKanan == LOW) {
      belokKiri(); // Koreksi ke kiri
    } 
    else if (sensorKiri == LOW && sensorKanan == HIGH) {
      belokKanan(); // Koreksi ke kanan
    } 
    else if (sensorKiri == HIGH && sensorKanan == HIGH) {
      // Ketemu persimpangan atau garis melintang (Titik Tujuan)
      berhenti();
      isDipanggil = false; // Mode jalan selesai
    }
  } else {
    berhenti(); // Pastikan diam jika tidak dipanggil
  }
}

// ==========================================
// FUNGSI BANTUAN
// ==========================================

long bacaUltrasonik() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  // Timeout 30ms agar loop tidak lag jika sensor tidak mendeteksi pantulan
  long durasi = pulseIn(ECHO_PIN, HIGH, 30000); 
  if(durasi == 0) return 999; 
  return durasi * 0.034 / 2; // Konversi ke Centimeter
}

void maju() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}
void belokKanan() { // Sesuaikan IN1/IN2 dengan kabel motormu
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}
void belokKiri() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}
void berhenti() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
