#include <SoftwareSerial.h>
#include <Servo.h>

/* -------------------------
      SIM800L DEFINITIONS
   ------------------------- */
#define rxPin 2
#define txPin 3
SoftwareSerial sim800L(rxPin, txPin);

#define BUTTON_PIN 7
#define BUZZER_PIN 8

bool smsSent = false;

/* -------------------------
      ULTRASONIC TRASH BIN
   ------------------------- */
#define TRIG 9
#define ECHO 10
#define SERVO_PIN 11

Servo lidServo;

/* ============================================================
                      SETUP
   ============================================================ */
void setup() {
  Serial.begin(9600);
  sim800L.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT_PULLUP);

  lidServo.attach(SERVO_PIN);
  lidServo.write(0);  // closed

  initSIM800L();
}

/* ============================================================
                      MAIN LOOP
   ============================================================ */
void loop() {
  readSIM800L();
  handleEmergencyButton();
  checkTrashBinSensor();
}

/* ============================================================
              SIM800L INITIALIZATION + RESPONSE
   ============================================================ */
void initSIM800L() {
  Serial.println("Initializing SIM800L...");

  sim800L.println("AT");                waitForResponse();
  sim800L.println("ATE1");              waitForResponse();
  sim800L.println("AT+CMGF=1");         waitForResponse();
  sim800L.println("AT+CNMI=1,2,0,0,0"); waitForResponse();

  Serial.println("SIM800L Ready.");
}

void readSIM800L() {
  while (sim800L.available()) {
    Serial.println(sim800L.readString());
  }
}

void waitForResponse() {
  delay(500);
  while (sim800L.available()) {
    Serial.println(sim800L.readString());
  }
}

/* ============================================================
                      EMERGENCY BUTTON
   ============================================================ */
void handleEmergencyButton() {
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (!smsSent) {
      buzzerAlert();
      sendSMS();
      smsSent = true;
    }
  } else {
    smsSent = false;
  }
}

/* ============================================================
                      SIREN ALERT
   ============================================================ */
void buzzerAlert() {
  unsigned long start = millis();
  unsigned long duration = 4000; // 4-second siren

  while (millis() - start < duration) {
    tone(BUZZER_PIN, 1800);
    delay(400);
    tone(BUZZER_PIN, 2200);
    delay(400);
  }

  noTone(BUZZER_PIN);
}

/* ============================================================
                      SEND SMS (clean function)
   ============================================================ */
void sendSMS() {
  Serial.println("Sending SMS...");

  sim800L.print("AT+CMGS=\"+639999999999\"\r");
  waitForResponse();
  
  sim800L.print("EMERGENCY ALERT: Help needed at QCU.");
  sim800L.write(0x1A); // CTRL+Z
  waitForResponse();

  Serial.println("SMS Sent!");
}

/* ============================================================
                TRASH BIN ULTRASONIC FUNCTIONS
   ============================================================ */
void checkTrashBinSensor() {
  long distance = getDistance();

  if (distance > 0 && distance < 8) { //activates at 10cm
    openTrashBin();
  }
}

long getDistance() {
  long sum = 0;
  const int samples = 5;

  for (int i = 0; i < samples; i++) {
    digitalWrite(TRIG, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);

    long duration = pulseIn(ECHO, HIGH, 20000); // timeout
    long dist = duration * 0.034 / 2;

    if (dist > 0 && dist < 400) {
      sum += dist;
    } else {
      sum += 400; // invalid → push far value
    }

    delay(10);
  }
  return sum / samples;
}

void openTrashBin() {
  lidServo.write(140);
  delay(2000);
  lidServo.write(0);
  delay(300);
}
