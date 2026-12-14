#include <SoftwareSerial.h>

// Pin Definitions
const int gasSensorPin = A0;
const int buzzerPin = 8;
const int fanRelayPin = 9;
const int lightRelayPin = 10; // Optional

// GSM Module on D2 (RX), D3 (TX)
SoftwareSerial gsm(2, 3);

const int gasThreshold = 200;  // Base threshold
const char phoneNumber[] = "+919420846020";  // Replace with your number

bool gasDetected = false;
bool smsSent = false;
bool callMade = false;
bool safeMessageSent = true;

int lastReportedGasValue = 0;
unsigned long detectionTime = 0;

void setup() {
  Serial.begin(9600);
  gsm.begin(9600);

  pinMode(buzzerPin, OUTPUT);
  pinMode(fanRelayPin, OUTPUT);
  pinMode(lightRelayPin, OUTPUT);

  digitalWrite(buzzerPin, LOW);
  digitalWrite(fanRelayPin, LOW);
  digitalWrite(lightRelayPin, LOW);

  Serial.println("🚨 Gas Detection System Initialized");
  delay(2000);
}

void loop() {
  int gasValue = analogRead(gasSensorPin);
  Serial.print("📈 Gas Value: ");
  Serial.println(gasValue);

  checkIncomingSMS(); // Check for RESET

  // GAS DETECTED
  if (gasValue > gasThreshold) {
    if (!gasDetected) {
      gasDetected = true;
      smsSent = false;
      callMade = false;
      safeMessageSent = false;
      detectionTime = millis();
      lastReportedGasValue = gasValue;

      Serial.println("⚠️  Gas Leak Detected! Turning ON Fan and Buzzer...");
      digitalWrite(buzzerPin, HIGH);
      digitalWrite(fanRelayPin, HIGH);
    }

    // First SMS after 3 seconds
    if (!smsSent && millis() - detectionTime >= 3000) {
      sendSMSWithValue(gasValue, "⚠️ ALERT: LPG Gas Leak Detected!");
      smsSent = true;
    }

    // Call after 30 seconds
    if (!callMade && millis() - detectionTime >= 30000) {
      makeCall();
      callMade = true;
    }

    // Additional SMS for every +50 gas level increase
    if (gasValue >= lastReportedGasValue + 50) {
      sendSMSWithValue(gasValue, "📈 UPDATE: Gas level increased further.");
      lastReportedGasValue = gasValue;
    }
  }

  // GAS LEVEL NORMAL
  else if (gasDetected && gasValue < gasThreshold - 30) {
    Serial.println("✅ Gas Level Normal. Turning OFF Fan and Buzzer...");
    digitalWrite(buzzerPin, LOW);
    digitalWrite(fanRelayPin, LOW);
    gasDetected = false;

    if (!safeMessageSent) {
      sendSMSWithValue(gasValue, "✅ INFO: Gas levels back to normal.");
      safeMessageSent = true;
    }
  }

  delay(500);
}

// ✅ Send SMS with gas level and type message
void sendSMSWithValue(int gasValue, const char* messageType) {
  gsm.println("AT+CMGF=1"); // Set text mode
  delay(1000);

  gsm.print("AT+CMGS=\"");
  gsm.print(phoneNumber);
  gsm.println("\"");
  delay(1000);

  gsm.print(String(messageType) + "\nGas Level: " + gasValue);
  delay(500);

  gsm.write(26); // Ctrl+Z to send SMS
  delay(5000);

  Serial.print("📩 SMS Sent: ");
  Serial.print(messageType);
  Serial.print(" | Gas Level: ");
  Serial.println(gasValue);
}

// ✅ Make a voice call
void makeCall() {
  gsm.print("ATD");
  gsm.print(phoneNumber);
  gsm.println(";");
  Serial.println("📞 Calling...");
}

// ✅ Check if RESET message is received
void checkIncomingSMS() {
  if (gsm.available()) {
    String msg = gsm.readString();
    msg.toUpperCase(); // For case-insensitive search

    if (msg.indexOf("+CMT") != -1 && msg.indexOf("RESET") != -1) {
      resetSystem();
    }
  }
}

// ✅ Reset all flags and turn OFF outputs
void resetSystem() {
  Serial.println("🔁 RESET command received via SMS. System resetting...");
  gasDetected = false;
  smsSent = false;
  callMade = false;
  safeMessageSent = true;
  digitalWrite(buzzerPin, LOW);
  digitalWrite(fanRelayPin, LOW);
}
