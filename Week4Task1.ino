#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

const int ENA = 3;
const int ENB = 11;
const int IN1 = A2;
const int IN2 = A3;
const int IN3 = A4;
const int IN4 = A1;
const int leftsensor = 12;
const int rightsensor = 13;
const int leftencoder = 2;
const int rightencoder = A5;
const int buttonpin = A0;

const int normalspeed = 87;
const int turnfast = 200;
const int turnslow = 240;  //spins backwards

const float pulsesperrev = 20.0;
const float wheelcircumference = 18.849556;
const float cmperpulse = wheelcircumference / pulsesperrev;

volatile long leftpulses = 0;
volatile long rightpulses = 0;
volatile bool leftforward = true;
volatile bool rightforward = true;
unsigned long starttime = 0;
float finaltime = 0;
float finaldistance = 0;
bool finished = false;
bool paused = false;
unsigned long lastlcd = 0;  //last time the LCD was updated

void leftpulse() {
  if (leftforward) {
    leftpulses++;
  } else {
    leftpulses--;
  }
}

ISR(PCINT1_vect) {
  static bool laststate = LOW;
  bool state = digitalRead(rightencoder);
  if (state == HIGH && laststate == LOW) {
    if (rightforward) {
      rightpulses++;
    } else {
      rightpulses--;
    }
  }
  laststate = state;
}

float getdistance() {
  noInterrupts();
  long l = leftpulses;
  long r = rightpulses;
  interrupts();
  float averagepulses = (l + r) / 2.0;
  return averagepulses * cmperpulse;
}

void stopcar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void carmovement() {
  //makes the car stop once at 190 cm for 2 seconds
  float currentdistance = getdistance();
  if (paused == false && currentdistance >= 190) {
    stopcar();
    unsigned long pausestart = millis();
    while (millis() - pausestart < 2000) {
      updatelcd();
    }
    paused = true;
  }

  int leftvalue = digitalRead(leftsensor);
  int rightvalue = digitalRead(rightsensor);

  //turn left
  if (leftvalue == HIGH && rightvalue == HIGH) {
    leftforward = true;
    rightforward = false;
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENA, turnfast);
    analogWrite(ENB, turnslow);

    //keeps turning until the car is back on the line
    unsigned long turnstart = millis();
    while (millis() - turnstart < 1000 && !(digitalRead(leftsensor) == HIGH && digitalRead(rightsensor) == LOW)) {
      updatelcd();
    }
  }

  //go forward
  else if (leftvalue == HIGH && rightvalue == LOW) {
    leftforward = true;
    rightforward = true;
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENA, normalspeed);
    analogWrite(ENB, normalspeed);
  }

  //turn right
  else if (leftvalue == LOW && rightvalue == LOW) {
    leftforward = false;
    rightforward = true;
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENA, turnslow);
    analogWrite(ENB, turnfast);

    //keeps turning until the car is back on the line
    unsigned long turnstart = millis();
    while (millis() - turnstart < 1000 && !(digitalRead(leftsensor) == HIGH && digitalRead(rightsensor) == LOW)) {
      updatelcd();
    }
  }

  //finish check
  else {
    if (digitalRead(leftsensor) == LOW && digitalRead(rightsensor) == HIGH) {
      finaltime = (millis() - starttime) / 1000.0;
      stopcar();
      finaldistance = getdistance();
      finished = true;
      lcdDisplay();
    }
  }
}

void lcdDisplay() {
  float seconds = (millis() - starttime) / 1000.0;
  float distance = getdistance();

  //show final time and distance when the car stops
  if (finished == true) {
    seconds = finaltime;
    distance = finaldistance;
  }
  
  lcd.setCursor(0, 0);
  lcd.print("T: ");
  lcd.print(seconds);
  lcd.print(" s ");
  lcd.setCursor(0, 1);
  lcd.print("D: ");
  lcd.print(distance);
  lcd.print(" cm ");
}

//updates the LCD every 200 ms
void updatelcd() {
  if (millis() - lastlcd > 200) {
    lastlcd = millis();
    lcdDisplay();
  }
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(leftsensor, INPUT);
  pinMode(rightsensor, INPUT);
  pinMode(leftencoder, INPUT_PULLUP);
  pinMode(rightencoder, INPUT_PULLUP);

  stopcar();
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Press any button");

  attachInterrupt(digitalPinToInterrupt(leftencoder), leftpulse, RISING);
  PCICR |= (1 << PCIE1);
  PCMSK1 |= (1 << PCINT13);
}

void loop() {
  while (analogRead(buttonpin) > 900) {}
  delay(50);
  while (analogRead(buttonpin) <= 900) {}
  delay(50);

  //resets distance and state
  noInterrupts();
  leftpulses = 0;
  rightpulses = 0;
  interrupts();
  leftforward = true;
  rightforward = true;
  finished = false;
  paused = false;
  lcd.clear();
  starttime = millis();
  lastlcd = 0;

  while (finished == false) {
    carmovement();
    updatelcd();
  }
}
