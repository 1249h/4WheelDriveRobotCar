#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
SoftwareSerial BT(12, 13);

const int IN1 = A1;
const int IN2 = A2;
const int IN3 = A3;
const int IN4 = A4;
const int ENA = 11;
const int ENB = A5;

const int motorSpeed = 150;
const int motorSpeedL = 150;
const int motorSpeedR = 190;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  BT.begin(9600);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Waiting");
  stopCar();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Waiting");
}

void loop() {
  if (BT.available()) {
    char command = BT.read();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Command: ");
    lcd.print(command);

    if (command == 'R' || command == 'r') {
      backwards();
    }
    else if (command == 'L' || command == 'l') {
      forwards();
    }
    else if (command == 'F' || command == 'f') {
      left();
    }
    else if (command == 'B' || command == 'b') {
      right();
    }
    else if (command == 'S' || command == 's') {
      stopCar();
    }
  }
}

void backwards() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void forwards() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void left() {
  analogWrite(ENA, motorSpeedL);
  analogWrite(ENB, motorSpeedR);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void right() {
  analogWrite(ENA, motorSpeedL);
  analogWrite(ENB, motorSpeedR);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
