#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <DHT.h>

// ================= WIFI =================
#define WIFI_SSID "Kebakaran"
#define WIFI_PASSWORD "12345678"

// ================= FIREBASE =================
#define API_KEY "AIzaSyCD2XNPOzdQSZAmmmmIiv2yKGH7VDbKDaw"
#define DATABASE_URL "https://monitoring-kebakaran-9c89b-default-rtdb.firebaseio.com/"

// ================= PIN CONFIG =================
#define FLAME1 26
#define FLAME2 27
#define FLAME3 14
#define FLAME4 19
#define FLAME5 18

#define RELAY_PIN 23
#define BUZZER_PIN 25

#define DHT_PIN 33
#define DHT_TYPE DHT22

#define MQ135_PIN 32

// ================= OBJECT =================
DHT dht(DHT_PIN, DHT_TYPE);

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;

void setup() {
  Serial.begin(115200);

  // Flame sensor
  pinMode(FLAME1, INPUT);
  pinMode(FLAME2, INPUT);
  pinMode(FLAME3, INPUT);
  pinMode(FLAME4, INPUT);
  pinMode(FLAME5, INPUT);

  // Output
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  // ================= WIFI CONNECT =================
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi Connected");

  // ================= FIREBASE CONFIG =================
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase SignUp OK");
    signupOK = true;
  } else {
    Serial.printf("SignUp Error: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {

  // ================= BACA FLAME =================
  int flame1 = digitalRead(FLAME1);
  int flame2 = digitalRead(FLAME2);
  int flame3 = digitalRead(FLAME3);
  int flame4 = digitalRead(FLAME4);
  int flame5 = digitalRead(FLAME5);

  // Jika sensor kamu aktif LOW, ganti HIGH -> LOW
  bool fireDetected = (flame1 == HIGH || flame2 == HIGH ||
                       flame3 == HIGH || flame4 == HIGH ||
                       flame5 == HIGH);

  // ================= KONTROL RELAY & BUZZER =================
  if (fireDetected) {
    digitalWrite(RELAY_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // ================= BACA DHT =================
  float suhu = dht.readTemperature();
  float kelembaban = dht.readHumidity();

  // ================= BACA MQ135 =================
  int mq135Value = analogRead(MQ135_PIN);

  // ================= SERIAL =================
  Serial.println("===== DATA SENSOR =====");
  Serial.print("Fire: ");
  Serial.println(fireDetected ? "TERDETEKSI" : "AMAN");
  Serial.print("Suhu: "); Serial.println(suhu);
  Serial.print("Kelembaban: "); Serial.println(kelembaban);
  Serial.print("MQ135: "); Serial.println(mq135Value);

  // ================= KIRIM KE FIREBASE =================
  if (Firebase.ready() && signupOK) {

    Firebase.RTDB.setBool(&fbdo, "Monitoring/Fire", fireDetected);
    Firebase.RTDB.setFloat(&fbdo, "Monitoring/Suhu", suhu);
    Firebase.RTDB.setFloat(&fbdo, "Monitoring/Kelembaban", kelembaban);
    Firebase.RTDB.setInt(&fbdo, "Monitoring/MQ135", mq135Value);

    Firebase.RTDB.setInt(&fbdo, "Monitoring/Flame1", flame1);
    Firebase.RTDB.setInt(&fbdo, "Monitoring/Flame2", flame2);
    Firebase.RTDB.setInt(&fbdo, "Monitoring/Flame3", flame3);
    Firebase.RTDB.setInt(&fbdo, "Monitoring/Flame4", flame4);
    Firebase.RTDB.setInt(&fbdo, "Monitoring/Flame5", flame5);
  }

  Serial.println("========================\n");

  delay(2000);
}
