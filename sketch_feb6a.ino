

#include <Keypad.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define WIFI_SSID "9f6c70"
#define WIFI_PASSWORD "266480209"

String firebaseCode = "";

const byte ROWS = 4;
const byte COLS = 4;
int servoPin = 2;
const int SERVO_STOP = 92;

#define LED_RED 22
#define LED_GREEN 23

#define BUZZER 32



char hexaKeys[ROWS][COLS] = {
  { '1', '2', '3', 'A' },
  { '4', '5', '6', 'B' },
  { '7', '8', '9', 'C' },
  { '.', '0', '#', 'D' },
};

byte colPins[ROWS] = { 19, 18, 5, 17 };
byte rowPins[COLS] = { 25, 26, 27, 14 };

Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

Servo myServo;

String input = "";
const String PIN = "1234";   

void setup() {
  Serial.begin(9600);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Unesi 4-znamenkasti PIN:");
  myServo.setPeriodHertz(50);
  myServo.attach(servoPin, 500, 2400);
  myServo.write(SERVO_STOP);   // odmah stani na startu
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(LED_RED, HIGH);
  digitalWrite(LED_GREEN, LOW);
  noTone(BUZZER);
}

void loop() {
 


  delay(100);
  char button = customKeypad.getKey();

  if (button) {

    // CLEAR
    if (button == 'C') {
      input = "";
      Serial.println("\n[Cleared]");
    }

    // CONFIRM
    else if (button == 'D') {
      Serial.println();  // novi red

      if (input.length() == 4 && input) {
        if (WiFi.status() == WL_CONNECTED) {
            HTTPClient http;
            String url = "https://iotprojekat-24b52-default-rtdb.europe-west1.firebasedatabase.app/accessCode.json";
            http.begin(url);
            int httpCode = http.GET();
            if (httpCode > 0) {
                firebaseCode = http.getString(); // sada imamo PIN
            } else {
                Serial.println("Greška u dohvaćanju Firebase koda!");
            }
            http.end();
        }
        if(input == firebaseCode){
        Serial.println("ACCESS GRANTED ✅");

      digitalWrite(LED_RED, LOW);
      digitalWrite(LED_GREEN, HIGH);

      tone(BUZZER, 1200);
      delay(100);
      noTone(BUZZER);
      delay(80);
      tone(BUZZER, 1200);
      delay(100);
      noTone(BUZZER);
        // OTVARANJE
      myServo.write(50);           // blaži smjer otvaranja (sporije, mirnije)
      delay(280);                // prilagodi po mehanici
      myServo.write(SERVO_STOP);  // STOP

      // CEKANJE 30s ili dok se ne pritisne #
      unsigned long startTime = millis();
      bool warningStarted = false;

      while (millis() - startTime < 30000) {
      unsigned long elapsed = millis() - startTime;
      unsigned long remaining = 30000 - elapsed;

      char k = customKeypad.getKey();
      if (k == '#') {
       Serial.println("Rano zatvaranje!");
        break;
      }

      // Ako smo u zadnjih 5 sekundi i upozorenje još nije krenulo
      if (remaining <= 5000 && !warningStarted) {
        warningStarted = true;

        // 5 kratkih blink+beep (svaka ~1s)
        for (int i = 0; i < 5; i++) {
          digitalWrite(LED_GREEN, LOW);
          tone(BUZZER, 2000);
          delay(150);

          digitalWrite(LED_GREEN, HIGH);
          noTone(BUZZER);
          delay(850);  // ukupno ~1s po ciklusu
          }
        }
      }

      // ZATVARANJE
      myServo.write(130);         // blaži smjer zatvaranja
      delay(345);
      myServo.write(SERVO_STOP);  // STOP
      digitalWrite(LED_GREEN, LOW);
      digitalWrite(LED_RED, HIGH);
       } 
       else {
        Serial.println("ACCESS DENIED ❌");
        digitalWrite(LED_GREEN, LOW);
       for (int i = 0; i < 3; i++) {   // 3 treptaja
      digitalWrite(LED_RED, HIGH);
      tone(BUZZER, 400);
      delay(150);

      digitalWrite(LED_RED, LOW);
      noTone(BUZZER);
      delay(150);
      }
      
  }

  // vrati stanje na "zaključano"
  digitalWrite(LED_RED, HIGH);
      }

      input = "";  // reset nakon provjere
      Serial.println("\nUnesi ponovo PIN:");
    }

    // UNOS BROJEVA
    else if (isDigit(button)) {
      if (input.length() < 4) {
        input += button;
        Serial.print("*");   // umjesto broja, maskira unos (kao pravi PIN)
      }
    }
  }
}