#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

const int ENA = A5;
const int ENB = 11;
const int IN1 = A1;
const int IN2 = A2;
const int IN3 = A3;
const int IN4 = A4;
const int buttonpin = A0;
const int trigpin = 13;
const int echopin = 12;

const int normalspeed = 150;
const int stopdistance = 40; //car stops if an object is detected as this distance away
const unsigned long echotimeout = 4000; //max time to wait for the echo in microseconds 
bool running = false;
unsigned long starttime = 0;
unsigned long lastlcd = 0;
unsigned long lastping = 0;
bool objectdetected = false;
float objectdistance = 999;

//returns the distance to the object in front in cm (999 if nothing is in range)
float getobjectdistance() {
  digitalWrite(trigpin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigpin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigpin, LOW);

  long duration = pulseIn(echopin, HIGH, echotimeout);
  if (duration == 0) {
    return 999;
  }
  return duration * 0.0343 / 2.0;
}

//checks the sensor every 60 ms and remembers the result
void checkobject() {
  if (millis() - lastping >= 60) {
    lastping = millis();
    objectdistance = getobjectdistance();
    objectdetected = (objectdistance <= stopdistance);
  }
}

void stopcar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void driveforward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, normalspeed);
  analogWrite(ENB, normalspeed);
}

//updates the LCD every 200 ms
void updatelcd() {
  if (millis() - lastlcd > 200) {
    lastlcd = millis();

    float seconds = (millis() - starttime) / 1000.0;
    lcd.setCursor(0, 0);
    lcd.print("T: ");
    lcd.print(seconds);
    lcd.print(" s   ");

    lcd.setCursor(0, 1);
    if (objectdetected) {
      lcd.print("Object detected ");
    } 
    else {
      lcd.print("Clear           ");
    }
  }
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(trigpin, OUTPUT);
  pinMode(echopin, INPUT);
  digitalWrite(trigpin, LOW);

  stopcar();
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Press any button");
}

void loop() {
  //wait for the button to start the run
  if (!running) {
    while (analogRead(buttonpin) > 900) {}
    delay(50);
    while (analogRead(buttonpin) <= 900) {}
    delay(50);

    running = true;
    objectdetected = false;
    lastping = 0;
    lastlcd = 0;
    starttime = millis();
    lcd.clear();
  }

  checkobject();
  if (objectdetected) {
    stopcar();
  } 
  else {
    driveforward();
  }
  updatelcd();
}