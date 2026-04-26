#include <AccelStepper.h>
#include <esp_now.h>
#include <WiFi.h>


const int stepPin = 9;
const int dirPin = 10;
const int enablePin = 8;
#define motorInterfaceType 1

// Constants for 1/16 microstepping
const float stepsPerRotation = 3200.0; 
const float stepsPerDegree = stepsPerRotation / 360.0;

AccelStepper stepper(motorInterfaceType, stepPin, dirPin);

// Structure to receive data (Must match the sender)
typedef struct struct_message {
    float angle;
} struct_message;

struct_message myData;

// Track current angle to avoid redundant calculations
int currentTargetAngle = 0;

// Callback function executed when data is received
void OnDataRecv(const esp_now_recv_info *info, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));

  // Round the incoming float to the nearest integer
  int newAngle = round(myData.angle);

  // Print the data for debugging
  Serial.print("Received Float: ");
  Serial.print(myData.angle);
  Serial.print(" | Target Int: ");
  Serial.println(newAngle);

  // Only push a new target if the angle has actually changed
  if (newAngle != currentTargetAngle) {
    currentTargetAngle = newAngle;

    // Calculate new absolute step target based on the received angle
    //long targetStep = currentTargetAngle * stepsPerDegree;
    // New (Reversed):
    long targetStep = -(currentTargetAngle * stepsPerDegree);
    
    // Update the stepper target position instantly
    stepper.moveTo(targetStep);
  }
}

void setup() {
  Serial.begin(115200);
    pinMode(enablePin, OUTPUT);
    digitalWrite(enablePin, LOW); // Pull LOW to enable the driver
  // High speed and acceleration for snappy response
  stepper.setMaxSpeed(4000);      
  stepper.setAcceleration(3000);  

  // --- ESP-NOW SETUP ---
  // Set device as a Wi-Fi Station (required for ESP-NOW)
  WiFi.mode(WIFI_STA);

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  // Register the receive callback function
  // Note: ESP32 Core v3.x uses the esp_now_recv_info struct 
  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("ESP-NOW Initialized. Waiting for broadcasts...");
  Serial.println("Assuming starting physical position is 0 degrees (UP).");
}

void loop() {
  // run() calculates the required timing and steps the motor if needed.
  // It MUST be called as frequently as possible. 
  // Absolutely no delay() or blocking code should go in this loop.
  stepper.run();
}

// #include <AccelStepper.h>

// // Pins for ESP32-H2
// const int stepPin = 9;
// const int dirPin = 10;
// const int enablePin = 8;
// #define motorInterfaceType 1

// AccelStepper stepper(motorInterfaceType, stepPin, dirPin);

// bool movingClockwise = true;

// void setup() {
//   Serial.begin(115200);
//   pinMode(enablePin, OUTPUT);
//   digitalWrite(enablePin, LOW); // Pull LOW to enable the driver
//   // High speed/acceleration for 1/16 microstepping
//   stepper.setMaxSpeed(4000);      
//   stepper.setAcceleration(2000);  

//   Serial.println("--- Motor Direction Test ---");
//   Serial.println("Target: 1 Full Rotation (3200 steps) Clockwise...");
  
//   // Set initial target
//   stepper.moveTo(3200); 
// }

// void loop() {
//   // Check if the motor has reached its target position
//   if (stepper.distanceToGo() == 0) {
    
//     // Pause for 1 second at the end of the movement
//     delay(1000); 
    
//     // Toggle direction and set the new target
//     if (movingClockwise) {
//       Serial.println("Target: 1 Full Rotation Anti-Clockwise...");
//       stepper.moveTo(0); // Move back to the starting point
//       movingClockwise = false;
//     } else {
//       Serial.println("Target: 1 Full Rotation Clockwise...");
//       stepper.moveTo(3200); // Move forward again
//       movingClockwise = true;
//     }
//   }

//   // Execute the physical steps
//   stepper.run();
// }