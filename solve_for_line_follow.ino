#include <BluetoothSerial.h>  // ESP32 Bluetooth library
#include <IRremote.h>         // IR remote library
#define IR_USE_ESP32_TIMER2  
#include <IRremote.hpp>
#include <ESP32Servo.h>       // Library for servo motor

BluetoothSerial BT_Serial;
const int RECV_PIN = 22;
IRrecv irrecv(RECV_PIN);
decode_results results;

// Motor control pins
#define enA 32
#define in1 33
#define in2 25
#define in3 26
#define in4 27
#define enB 14
#define led 2
#define buzzer 23
#define R_S 21
#define L_S 19
#define servoPin 4  // Servo pin for steering
#define trigPin 12
#define echoPin 18
#define SCAN_LEFT 160   // Adjust angles if your servo has limited range
#define SCAN_RIGHT 20
#define SCAN_CENTER 90
#define OBSTACLE_DISTANCE 20  // 20cm threshold

// Global variables
int currentMode = 9; // Default to manual mode
int bt_ir_data; // Combined Bluetooth/IR data
int ir_data;    // IR-specific data
int Speed = 90;     // Default speed
int TurnSpeed = 130; // Default turn speed
const int maxSpeed = 255; // Maximum PWM value
const int minSpeed = 20;   // Minimum PWM value
Servo steeringServo;  // Servo object
bool servoActive = false;

// Setup
void setup() {
  Serial.begin(115200);
  BT_Serial.begin("ESP32_Robot");
  pinMode(led, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(enA, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(R_S, INPUT);
  pinMode(L_S, INPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  steeringServo.attach(servoPin, 500, 2400);  // Attach the servo to the specified pin
  steeringServo.write(90);  // Start with the servo at 90 degrees (neutral)

  // irrecv.begin(RECV_PIN);
  // irrecv.enableIRIn();
}

// Loop
void loop() {
  // Handle incoming commands
  if (BT_Serial.available()) {
    bt_ir_data = BT_Serial.read();
    ledblink();
    processCommand(bt_ir_data);
  }

  // if (irrecv.decode()) {
  //   if (irrecv.decodedIRData.decodedRawData != 0xFFFFFFFF) {
  //     ir_data = mapIRCommand(irrecv.decodedIRData.decodedRawData);
  //     ledblink();
  //     processCommand(ir_data);
  //   }
  //   irrecv.resume();
  // }

  // Execute current mode continuously
  switch (currentMode) {
    case 1:  // Line following
      lineFollow();
      break;
    case 3:  // Obstacle avoiding
      obstacleAvoid();
      break;
    case 7:  // Hybrid mode
      lineFollowWithObstacleAvoidance();
      break;
    case 9:  // Manual mode (no action needed here)
      break;
    default:
      Stop();
      break;
  }
}

// Process command function
void processCommand(int command) {
  // Mode switching commands
  if (command == 1 || command == 3 || command == 7 || command == 9) {
    currentMode = command;
    Stop(); // Stop previous mode actions
  }

  // Manual control commands (only in mode 9)
  if (currentMode == 9) {
    switch (command) {
      case 2: forward(); break;
      case 8: backward(); break;
      case 4: turnLeft(); break;
      case 6: turnRight(); break;
      case 5: Stop(); break;
      case 10: increaseSpeed(); break;
      case 11: decreaseSpeed(); break;
      case 12: increaseTurnSpeed(); break;
      case 13: decreaseTurnSpeed(); break;
      default: Stop(); break;
    }
  }
}

// IR mapping function
int mapIRCommand(unsigned long rawData) {
  if (rawData == 0xF20DFF00) return 0;
  else if (rawData == 0xF30CFF00) return 1;
  else if (rawData == 0xBF40FF00 || rawData == 0xE718FF00) return 2;
  else if (rawData == 0xA15EFF00) return 3;
  else if (rawData == 0xFB07FF00 || rawData == 0xF708FF00) return 4;
  else if (rawData == 0xEA15FF00 || rawData == 0xE31CFF00) return 5;
  else if (rawData == 0xF609FF00 || rawData == 0xA55AFF00) return 6;
  else if (rawData == 0xBD42FF00) return 7;
  else if (rawData == 0xE619FF00 || rawData == 0xAD52FF00) return 8;
  else if (rawData == 0xB54AFF00) return 9;
  else if (rawData == 0xBA45FF00) return 10; // Increase Speed
  else if (rawData == 0xBB44FF00) return 11; // Decrease Speed
  else if (rawData == 0xB847FF00) return 12; // Increase TurnSpeed
  else if (rawData == 0xBC43FF00) return 13; // Decrease TurnSpeed
  return -1; // Default for unrecognized commands
}

// Movement functions
void forward() {
  analogWrite(enA, Speed);
  analogWrite(enB, Speed);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void backward() {
  analogWrite(enA, Speed);
  analogWrite(enB, Speed);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void turnLeft() {
  analogWrite(enA, TurnSpeed);
  analogWrite(enB, TurnSpeed);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void turnRight() {
  analogWrite(enA, TurnSpeed);
  analogWrite(enB, TurnSpeed);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void Stop() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
}

// Speed adjustment functions
void increaseSpeed() { Speed = min(Speed + 10, maxSpeed); }
void decreaseSpeed() { Speed = max(Speed - 10, minSpeed); }
void increaseTurnSpeed() { TurnSpeed = min(TurnSpeed + 10, maxSpeed); }
void decreaseTurnSpeed() { TurnSpeed = max(TurnSpeed - 10, minSpeed); }

// Optimized LED blink function
void ledblink() { 
  digitalWrite(led, HIGH); 
  delay(100); 
  digitalWrite(led, LOW);
}

void beep(){
      digitalWrite(buzzer, HIGH);
      delay(100);
      digitalWrite(buzzer, LOW);
}

void lineFollow() {
  bool leftSensor = digitalRead(L_S);
  bool rightSensor = digitalRead(R_S);

  if (!leftSensor && !rightSensor) {
    forward(); // Both sensors on the line
  }
  else if (leftSensor && !rightSensor) {
    turnLeft(); // Adjust to the left
  } 
  else if (!leftSensor && rightSensor) {
    turnRight(); // Adjust to the right
  } 
  else {
    Stop(); // No line detected (both sensors off)
  }
}

void obstacleAvoid() {
  static unsigned long lastScanTime = 0;
  static int scanPhase = 0;
  static int leftDistance, rightDistance;
  int distance = readDistance();

  if (distance < OBSTACLE_DISTANCE) {
    if (scanPhase == 0) {
      Stop();
      beep();
      scanPhase = 1;
      lastScanTime = millis();
      servoActive = true;
    }

    if (millis() - lastScanTime >= 300) {
      switch (scanPhase) {
        case 1:
          steeringServo.write(SCAN_LEFT);
          scanPhase = 2;
          lastScanTime = millis();
          break;
        case 2:
          leftDistance = readDistance();
          steeringServo.write(SCAN_RIGHT);
          scanPhase = 3;
          lastScanTime = millis();
          break;
        case 3:
          rightDistance = readDistance();
          steeringServo.write(SCAN_CENTER);
          scanPhase = 4;
          lastScanTime = millis();
          break;
        case 4:
          if (leftDistance > rightDistance && leftDistance > OBSTACLE_DISTANCE) {
            turnLeft();
          } else if (rightDistance > leftDistance && rightDistance > OBSTACLE_DISTANCE) {
            turnRight();
          } else {
            backward();
            delay(300);
            turnRight();
          }
          servoActive = false;
          scanPhase = 0;
          break;
      }
    }
  } else {
    scanPhase = 0;
    if (!servoActive) forward();
  }
}


void lineFollowWithObstacleAvoidance() {
  lineFollow();
  obstacleAvoid();
}

// Improved distance reading function
int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 1000;  // No obstacle detected
  return duration * 0.034 / 2;  // Convert to cm
}
