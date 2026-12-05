#define BLYNK_TEMPLATE_ID "TMPL39nbcfRWo"
#define BLYNK_TEMPLATE_NAME "SMART DUSTBIN"
#define BLYNK_AUTH_TOKEN "_LTovG6h7aj2m43O66qOoS9Kv__lViP0"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// WiFi details
char ssid[] = "iQOO Z11x 5G";
char pass[] = "11111111";

// PIN CONNECTIONS
#define TRIG D1
#define ECHO D2

#define IR_SENSOR D5
#define SERVO_PIN D6

#define GREEN_LED D7
#define YELLOW_LED D0

// Red LED + Buzzer share one pin
#define RED_BUZZER D8

#define OBJECT_DETECTED LOW

// Objects
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo dustbinServo;
BlynkTimer timer;

// Dustbin settings
const float binHeight = 16.50;

// Servo settings
int closedAngle = 0;
int openAngle = 195;

bool lidOpen = false;
bool alreadyDetected = false;

unsigned long openTime = 0;
const unsigned long openDuration = 6000;

// Fill level
int previousLevel = 0;

// -------------------------------------
// ULTRASONIC SENSOR + BLYNK
// -------------------------------------

void updateDustbin() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  unsigned long duration =
      pulseIn(ECHO, HIGH, 30000);

  // Sensor error
  if (duration == 0) {

    lcd.setCursor(0, 0);
    lcd.print("Sensor Error    ");

    lcd.setCursor(0, 1);
    lcd.print("Check Wiring    ");

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(RED_BUZZER, LOW);

    if (Blynk.connected()) {
      Blynk.virtualWrite(V1, "Sensor Error");
    }

    Serial.println("No echo received");
    return;
  }

  // Distance calculation
  float distance = duration * 0.0343 / 2;

  // Fill percentage
  float percentage =
      ((binHeight - distance) / binHeight) * 100;

  percentage = constrain(percentage, 0, 100);

  // Correction for full bin
  if (percentage >= 94) {
    percentage = 100;
  }

  String status;
  int currentLevel;

  // -------------------------------------
  // LED + BUZZER CONTROL
  // -------------------------------------

  // EMPTY
  if (percentage < 50) {

    status = "Empty";
    currentLevel = 0;

    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(RED_BUZZER, LOW);
  }

  // HALF FULL
  else if (percentage < 80) {

    status = "Half Full";
    currentLevel = 1;

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, HIGH);
    digitalWrite(RED_BUZZER, LOW);
  }

  // NEARLY FULL
  else if (percentage < 100) {

    status = "Nearly Full";
    currentLevel = 2;

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, LOW);

    // Red LED and buzzer together
    digitalWrite(RED_BUZZER, HIGH);
  }

  // FULL
  else {

    status = "Full";
    currentLevel = 3;

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, LOW);

    // Red LED and buzzer together
    digitalWrite(RED_BUZZER, HIGH);
  }

  // -------------------------------------
  // LCD DISPLAY
  // -------------------------------------

  lcd.setCursor(0, 0);
  lcd.print("Fill Level:     ");

  lcd.setCursor(0, 1);
  lcd.print(percentage, 0);
  lcd.print("% Full         ");

  // -------------------------------------
  // SEND DATA TO BLYNK
  // -------------------------------------

  if (Blynk.connected()) {

    // V0 = Fill percentage
    Blynk.virtualWrite(V0, percentage);

    // V1 = Status
    Blynk.virtualWrite(V1, status);

    // V2 = Distance
    Blynk.virtualWrite(V2, distance);

    // Notifications when level increases
    if (currentLevel > previousLevel) {

      if (currentLevel == 1) {

        Blynk.logEvent(
          "dustbin_half",
          "Dustbin reached 50%"
        );
      }

      else if (currentLevel == 2) {

        Blynk.logEvent(
          "dustbin_warning",
          "Dustbin reached 80%"
        );
      }

      else if (currentLevel == 3) {

        Blynk.logEvent(
          "dustbin_full",
          "Dustbin is FULL!"
        );
      }
    }
  }

  previousLevel = currentLevel;

  // -------------------------------------
  // SERIAL MONITOR
  // -------------------------------------

  Serial.print("Distance: ");
  Serial.print(distance);

  Serial.print(" cm | Fill: ");
  Serial.print(percentage);

  Serial.print("% | Status: ");
  Serial.println(status);
}

// -------------------------------------
// IR SENSOR + SERVO
// -------------------------------------

void checkIRSensor() {

  int sensorValue = digitalRead(IR_SENSOR);

  // Object detected
  if (sensorValue == OBJECT_DETECTED &&
      alreadyDetected == false) {

    dustbinServo.write(openAngle);

    lidOpen = true;
    alreadyDetected = true;

    openTime = millis();

    Serial.println("LID OPENED");
  }

  // Close lid after 2 seconds
  if (lidOpen &&
      millis() - openTime >= openDuration) {

    dustbinServo.write(closedAngle);

    lidOpen = false;

    Serial.println("LID CLOSED");
  }

  // Allow next detection
  if (sensorValue != OBJECT_DETECTED) {

    alreadyDetected = false;
  }
}

// -------------------------------------
// SETUP
// -------------------------------------

void setup() {

  Serial.begin(9600);

  // Sensor pins
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(IR_SENSOR, INPUT);

  // LED pins
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_BUZZER, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_BUZZER, LOW);

  // Servo
  dustbinServo.attach(SERVO_PIN);
  dustbinServo.write(closedAngle);

  // LCD
  Wire.begin(D3, D4);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SMART DUSTBIN");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(2000);
  lcd.clear();

  // WiFi connection
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");

  lcd.clear();
  lcd.print("WiFi Connected");

  // Blynk connection
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(10000);

  if (Blynk.connected()) {

    Serial.println("BLYNK CONNECTED!");

    lcd.setCursor(0, 1);
    lcd.print("Blynk Connected");
  }

  else {

    Serial.println("BLYNK NOT CONNECTED");

    lcd.setCursor(0, 1);
    lcd.print("Blynk Offline");
  }

  delay(2000);
  lcd.clear();

  // Read dustbin every 1 second
  timer.setInterval(1000L, updateDustbin);

  Serial.println("SMART DUSTBIN STARTED");
}

// -------------------------------------
// LOOP
// -------------------------------------

void loop() {

  Blynk.run();

  timer.run();

  checkIRSensor();
}
