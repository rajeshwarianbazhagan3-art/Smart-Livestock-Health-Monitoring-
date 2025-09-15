#include <Servo.h>

Servo feeder;

// Pin definitions
const int servoPin = 9;      // Servo motor
const int potPin = A0;       // Potentiometer (heart rate simulation)
const int tempPin = A1;      // LM35 temperature sensor
const int ledPin = 6;        // LED for alert
const int buzzerPin = 7;     // Buzzer for alert
const int pirPin = 2;        // PIR motion sensor

// Cow name
const char cowName[] = "Lumoo";

// Timing variables
unsigned long previousFeedTime = 0;
const unsigned long feedInterval = 3UL * 60UL * 60UL * 1000UL; // 3 hours

unsigned long previousDisplayTime = 0;
const unsigned long displayInterval = 30UL * 60UL * 1000UL; // 30 minutes

// Motion activity variables
bool isActive = false;
unsigned long lastMotionTime = 0;
const unsigned long restThreshold = 4UL * 60UL * 60UL * 1000UL; // 4 hours

void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(pirPin, INPUT);

  feeder.attach(servoPin);
  feeder.write(0); // Initial position - closed

  Serial.begin(9600);
  Serial.print("Smart Livestock Monitoring System Started for Cow: ");
  Serial.println(cowName);

  // Optional: Test servo
  Serial.println("Testing Servo...");
  feeder.write(90);
  delay(1000);
  feeder.write(0);
  delay(1000);
}

void loop() {
  unsigned long currentTime = millis();

  // === PIR Motion Detection ===
  int pirState = digitalRead(pirPin);
  if (pirState == HIGH) {
    lastMotionTime = currentTime;
    if (!isActive) {
      Serial.print(cowName);
      Serial.println(" Motion Detected: Active");
      isActive = true;
    }
  } else {
    if (isActive) {
      Serial.print(cowName);
      Serial.println(" Motion: Resting");
    }
  }

  if (isActive && (currentTime - lastMotionTime > restThreshold)) {
    Serial.print(cowName);
    Serial.println(" has been resting (No motion) for more than 4 hours");
    isActive = false;
  }

  // === Scheduled Feeding ===
  if (currentTime - previousFeedTime >= feedInterval || previousFeedTime == 0) {
    Serial.print(cowName);
    Serial.println(" Scheduled Feeding Time - Dispensing Food");

    feeder.write(90);       // Open feeder
    delay(60000);           // Wait 1 minute
    feeder.write(0);        // Close feeder

    previousFeedTime = currentTime;  // Update last feed time
  }

  // === Heart Rate Reading ===
  int potVal = analogRead(potPin);
  int heartRate = map(potVal, 0, 1023, 60, 120); // Simulated BPM range

  // === Temperature Reading from LM35 ===
  int tempRaw = analogRead(tempPin);
  float voltage = tempRaw * (5.0 / 1023.0);
  float temperature = voltage * 100; // Celsius

  // === Display Data Every 30 Minutes ===
  if (currentTime - previousDisplayTime >= displayInterval || previousDisplayTime == 0) {
    Serial.println("-------------------------------------------------");
    Serial.print("Cow Name: ");
    Serial.println(cowName);

    Serial.print("Heart Rate: ");
    Serial.print(heartRate);
    Serial.println(" BPM");

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");

    Serial.print("Motion: ");
    Serial.println(pirState == HIGH ? "active" : "resting");

    Serial.println("-------------------------------------------------");

    previousDisplayTime = currentTime;
  }

  // === Alert for Abnormal Conditions ===
  if (heartRate > 90 || temperature > 39.0) {
    digitalWrite(ledPin, HIGH);
    tone(buzzerPin, 1000); // 1kHz buzzer
    Serial.println("ALERT: Abnormal Vital Signs Detected!");
  } else {
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
  }

  delay(2000); // Loop delay
}
