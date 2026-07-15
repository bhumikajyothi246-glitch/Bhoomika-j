#include <ESP32Servo.h>

/* ---------------- MOTOR PINS ---------------- */
#define AIN1 25
#define AIN2 26
#define BIN1 27
#define BIN2 14

/* ---------------- SENSOR PINS ---------------- */
#define TRIG 5
#define ECHO 18
#define SERVO_PIN 13

/* ---------------- SETTINGS ---------------- */
#define PWM_FREQ 5000
#define PWM_RES 8
#define MOTOR_SPEED 180   // Increased slightly to overcome friction
#define SAFE_DISTANCE 25  // Increased for better reaction time
#define START_KICK 230    // High power burst to "kickstart" the motors

Servo scanner;

/* ---------------- SETUP ---------------- */
void setup() {
  Serial.begin(115200);

  // Attach PWM for Motors
  ledcAttach(AIN1, PWM_FREQ, PWM_RES);
  ledcAttach(AIN2, PWM_FREQ, PWM_RES);
  ledcAttach(BIN1, PWM_FREQ, PWM_RES);
  ledcAttach(BIN2, PWM_FREQ, PWM_RES);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  // Setup Servo
  scanner.setPeriodHertz(50); // Standard 50hz servo
  scanner.attach(SERVO_PIN, 500, 2400); 
  scanner.write(90);   // Center position
  
  Serial.println("Bot Initialized. Waiting 3 seconds...");
  delay(3000); 
}

/* ---------------- MOTOR FUNCTIONS WITH SOFT-START ---------------- */

// This function helps prevent the "buzzing" by giving a quick kick of power
void drive(int speedA1, int speedA2, int speedB1, int speedB2) {
  ledcWrite(AIN1, speedA1);
  ledcWrite(AIN2, speedA2);
  ledcWrite(BIN1, speedB1);
  ledcWrite(BIN2, speedB2);
}

void moveForward(int speed) {
  Serial.println("Forward");
  // Kickstart burst to prevent stalling/buzzing
  drive(START_KICK, 0, START_KICK, 0);
  delay(50); 
  drive(speed, 0, speed, 0);
}

void turnLeft(int speed) {
  Serial.println("Turning Left");
  drive(0, speed, speed, 0);
}

void turnRight(int speed) {
  Serial.println("Turning Right");
  drive(speed, 0, 0, speed);
}

void stopBot() {
  drive(0, 0, 0, 0);
}

/* ---------------- ULTRASONIC FUNCTION ---------------- */
float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);
  if (duration == 0) return 400; // No obstacle
  
  return duration * 0.034 / 2;
}

/* ---------------- MAIN LOOP ---------------- */
void loop() {
  float frontDistance = getDistance();
  Serial.print("Distance: ");
  Serial.println(frontDistance);

  if (frontDistance > SAFE_DISTANCE) {
    moveForward(MOTOR_SPEED);
    delay(50); // Small delay to stabilize readings
  }
  else {
    stopBot();
    delay(500); // Wait for physical momentum to stop

    // Look Left
    scanner.write(160);
    delay(600); 
    float leftDistance = getDistance();
    
    // Look Right
    scanner.write(20);
    delay(600);
    float rightDistance = getDistance();

    // Reset Scanner
    scanner.write(90);
    delay(400);

    // Decision Logic
    if (leftDistance > rightDistance && leftDistance > SAFE_DISTANCE) {
      turnLeft(MOTOR_SPEED);
      delay(700); 
    } 
    else if (rightDistance > SAFE_DISTANCE) {
      turnRight(MOTOR_SPEED);
      delay(700);
    } 
    else {
      // If both sides are blocked, back up
      drive(0, MOTOR_SPEED, 0, MOTOR_SPEED); 
      delay(800);
      turnRight(MOTOR_SPEED); // Spin around
      delay(800);
    }
    
    stopBot();
    delay(500); 
  }
}