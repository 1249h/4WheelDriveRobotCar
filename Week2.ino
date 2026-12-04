#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

int seconds = 0;
float distance = 0;
volatile unsigned long pulses = 0;
unsigned long previousinterval = 0;
const unsigned long interval = 1000;
int finished = 0;

const int IN1 = A3;
const int IN2 = A4;
const int IN3 = A1;
const int IN4 = A2;
const int ENA = 3;
const int ENB = 11;
const int leftsensor = 12;
const int rightsensor = 13;
const int encoderpin = A5;

const int leftspeed = 120;
const int rightspeed = 120;
const int leftturningspeed = 250;
const int rightturningspeed = 250;
const int pulsesinrev = 20;
const float wheeldiameter = 6.0;
const double wheelcircumference = 3.141592653589 * wheeldiameter;

void pulsecount() {
  pulses++;
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, INPUT);
  pinMode(leftsensor, INPUT);
  pinMode(rightsensor, INPUT);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  attachInterrupt(digitalPinToInterrupt(encoderpin), countpulse, RISING);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Time: ");
  lcd.setCursor(0, 1);
  lcd.print("Distance: ");
}

void loop() {
  unsigned long count;
  noInterrupts();
  count = pulses;
  interrupts();
  distance = (float)count / pulsesperrev * wheelcircumference;

  if (finished == 0) {
    analogWrite(ENA, leftspeed);
    analogWrite(ENB, rightspeed);

    if (digitalRead(left) == HIGH && digitalRead(right) == LOW) {
      analogWrite(ENA, leftturningspeed);
      analogWrite(ENB, rightspeed);
    }

    else if (digitalRead(left) == LOW && digitalRead(right) == HIGH) {
      analogWrite(ENA, leftspeed);
      analogWrite(ENB, rightturningspeed);
    }

    else if (digitalRead(left) == HIGH && digitalRead(right) == HIGH) {
      analogWrite(ENA, 0);
      analogWrite(ENB, 0);
      finished = 1;
    }
  }

  if (millis() - previousinterval >= interval) {
    previousinterval += interval;
    seconds++;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Time: ");
    lcd.print(seconds);
    lcd.setCursor(1, 0);
    lcd.print("Distance: ");
    lcd.setCursor(1, 1);
    lcd.print(" cm");

    if (finished == 1) {
      lcd.setCursor(0, 0);
      lcd.print("Countdown");
      lcd.setCursor(0, 1);
      lcd.print(seconds);
    }
    lcd.clear();
    lcd.print("Time:");
  }
}
}