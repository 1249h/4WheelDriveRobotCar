#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

const int IN1 = A3;
const int IN2 = A4;
const int IN3 = A1;
const int IN4 = A2;

int seconds = 0;
const int timelimit = 10;
unsigned long previousinterval = 0;
const unsigned long interval = 1000;
int finished = 0;

void setup()
{
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Countdown");
  lcd.setCursor(0, 1);
  lcd.print(seconds);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void loop()
{
  if (millis() - previousinterval >= interval)
  {
    previousinterval += interval;
    seconds++;
    
    if (seconds < timelimit)
    {
      lcd.setCursor(0, 0);
      lcd.print("Countdown");
      lcd.setCursor(0, 1);
      lcd.print(seconds);
    }
    else if (finished == 0)
    {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW);
      digitalWrite(IN4, LOW);

      lcd.clear();
      lcd.print("Finished");
      finished = 1;
    }
  }
}