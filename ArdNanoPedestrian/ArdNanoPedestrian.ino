// Pedestrian Crossing System - Nano Layout
// Car lights reordered: Red → Yellow → Green

// ===== Car Lights =====
const int carRed = 2;     // D2
const int carYellow = 3;  // D3
const int carGreen = 4;   // D4

// ===== Pedestrian Lights (End A) =====
const int pedRedA = 5;    
const int pedGreenA = 6;  

// ===== Pedestrian Lights (End B) =====
const int pedRedB = 7;    
const int pedGreenB = 8;  

// ===== Buttons =====
const int buttonA = 9;    
const int buttonB = 10;   

// ===== Buzzer =====
const int buzzer = A0; 

// ===== Ultrasonic Sensors =====
// End A
const int trigA = A1;     
const int echoA = A2;     
// End B
const int trigB = A3;     
const int echoB = A4;     
   

// ===== Settings =====
const unsigned long crossTime = 10000; // 10s crossing time
const unsigned long debounceDelay = 200;
const int detectDistance = 5; // cm threshold
const unsigned long yellowTime = 2000; // 2s yellow before red
const unsigned long cooldownPeriod = 10000; // 15s delay before pedestrians can activate again

// ===== Variables =====
bool requestCross = false;
unsigned long lastDebounce = 0;
unsigned long lastCrossingEnd = 0;  // <-- ADD THIS to track when last crossing ended
bool cooldownActive = false;        // <-- ADD THIS to track cooldown state

void setup() {
  // Car lights
  pinMode(carRed, OUTPUT);
  pinMode(carYellow, OUTPUT);
  pinMode(carGreen, OUTPUT);

  // Pedestrian lights
  pinMode(pedRedA, OUTPUT);
  pinMode(pedGreenA, OUTPUT);
  pinMode(pedRedB, OUTPUT);
  pinMode(pedGreenB, OUTPUT);

  // Buttons
  pinMode(buttonA, INPUT_PULLUP);
  pinMode(buttonB, INPUT_PULLUP);

  // Ultrasonic sensors
  pinMode(trigA, OUTPUT);
  pinMode(echoA, INPUT_PULLUP);
  pinMode(trigB, OUTPUT);
  pinMode(echoB, INPUT_PULLUP); 

  // Buzzer
  pinMode(buzzer, OUTPUT);

  // Initial state
  digitalWrite(carRed, LOW);
  digitalWrite(carYellow, LOW);
  digitalWrite(carGreen, HIGH);

  digitalWrite(pedRedA, HIGH);
  digitalWrite(pedGreenA, LOW);
  digitalWrite(pedRedB, HIGH);
  digitalWrite(pedGreenB, LOW);

  digitalWrite(buzzer, LOW);
}

void loop() {
  bool pressedA = digitalRead(buttonA) == LOW;
  bool pressedB = digitalRead(buttonB) == LOW;

  bool detectedA = getDistance(trigA, echoA) < detectDistance;
  bool detectedB = getDistance(trigB, echoB) < detectDistance;

  // Check if cooldown period has passed since last crossing
  if (cooldownActive && (millis() - lastCrossingEnd > cooldownPeriod)) {
    cooldownActive = false;  // Cooldown period over
  }

  // Only allow new crossing requests if not in cooldown period
  if ((pressedA || pressedB || detectedA || detectedB) && !requestCross && !cooldownActive) {
    if (millis() - lastDebounce > debounceDelay) {
      requestCross = true;
      lastDebounce = millis();
    }
  }

  if (requestCross) {
    startCrossing();
    requestCross = false;
  }
}

long getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 20000L);
  long distance = duration * 0.034 / 2;

  return distance == 0 ? 999 : distance;
}

void startCrossing() {
  // Step 1: Car yellow before red
  digitalWrite(carGreen, LOW);
  digitalWrite(carYellow, HIGH);
  delay(yellowTime);
  digitalWrite(carYellow, LOW);

  // Step 2: Cars red
  digitalWrite(carRed, HIGH);

  // Step 3: Pedestrians go
  digitalWrite(pedRedA, LOW);
  digitalWrite(pedGreenA, HIGH);
  digitalWrite(pedRedB, LOW);
  digitalWrite(pedGreenB, HIGH);

  unsigned long start = millis();
  while (millis() - start < crossTime) {
    tone(buzzer, 1900);   // 1000 Hz tone
    delay(180);
    noTone(buzzer);
    delay(180);
  }

  // Step 4: Reset to default
  digitalWrite(pedGreenA, LOW);
  digitalWrite(pedRedA, HIGH);
  digitalWrite(pedGreenB, LOW);
  digitalWrite(pedRedB, HIGH);

  digitalWrite(carRed, LOW);
  digitalWrite(carGreen, HIGH);

  digitalWrite(buzzer, LOW);

  // Start cooldown period - pedestrians cannot activate crossing during this time
  lastCrossingEnd = millis();
  cooldownActive = true;
}
