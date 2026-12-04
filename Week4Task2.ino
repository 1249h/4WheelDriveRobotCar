#include <LiquidCrystal.h>
#include <Wire.h>
#include <math.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

const int ENA = 2;
const int ENB = 11;
const int IN1 = A1;
const int IN2 = A2;
const int IN3 = A3;
const int IN4 = 3;
const int buttonpin = A0;
const int mpu = 0x68;  //I2C address of the MPU

const float rampstartangle = 5.0; //the angle that counts as being on the ramp
const float topangle = 3.0; //an angle below this means the car is at the top
const unsigned long rampconfirmms = 300; //how long in ms the angle has to stay above rampstartangle
const unsigned long topconfirmms = 200; //how long in ms the angle has to stay below topangle
const float spincomp = 10.0; //stops the spin this many degrees early because the car keeps turning
const int drivespeed = 255;
const int spinspeed = 160;

float baseangle = 0;
float gyrozoffset = 0;
float displayangle = 0;
float filteredangle = 0;
float yawangle = 0;
float peakangle = 0;
float ax = 0;
float ay = 0;
float az = 0;
int16_t rawax = 0;
int16_t raway = 0;
int16_t rawaz = 0;
int16_t rawgx = 0;
int16_t rawgy = 0;
int16_t rawgz = 0;

int state = 0; //0 = going up the ramp, 1 = at the top of the ramp, 2 = spinning, 3 = done
bool rampstarted = false;
bool finaldisplayed = false;
int lastremaining = -1;
unsigned long rampstarttime = 0;
unsigned long toptime = 0;
unsigned long waitstart = 0;
unsigned long lastlcd = 0;
unsigned long previousmicros = 0;

//reads the accelerometer and gyro values from the MPU
void readmpu() {
  Wire.beginTransmission(mpu);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)mpu, (uint8_t)14, (uint8_t) true);

  if (Wire.available() >= 14) {
    rawax = Wire.read() << 8 | Wire.read();
    raway = Wire.read() << 8 | Wire.read();
    rawaz = Wire.read() << 8 | Wire.read();
    Wire.read();  //skips the temperature reading
    Wire.read();
    rawgx = Wire.read() << 8 | Wire.read();
    rawgy = Wire.read() << 8 | Wire.read();
    rawgz = Wire.read() << 8 | Wire.read();

    //converts the raw values to g
    ax = rawax / 16384.0;
    ay = raway / 16384.0;
    az = rawaz / 16384.0;
  }
}

//calculates the tilt of the car in degrees from the accelerometer
float calculateangle() {
  return atan2(ax, sqrt(ay * ay + az * az)) * 180.0 / PI;
}

void stopcar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  lcd.begin(16, 2);
  Wire.begin();
  Wire.beginTransmission(mpu);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission();

  Wire.beginTransmission(mpu);
  Wire.write(0x1B);
  Wire.write(0);
  Wire.endTransmission();

  Wire.beginTransmission(mpu);
  Wire.write(0x1C);
  Wire.write(0);
  Wire.endTransmission();

  stopcar();
  delay(500);

  //finds the flat angle and the gyro offset while the car is not moving
  float angletotal = 0;
  long gyrototal = 0;
  lcd.clear();
  lcd.print("calibrating");

  //takes 500 readings and averages them
  for (int i = 0; i < 500; i++) {
    readmpu();
    angletotal += calculateangle();
    gyrototal += rawgz;
    delay(5);
  }

  baseangle = angletotal / 500.0;
  gyrozoffset = gyrototal / 500.0;

  lcd.clear();
  lcd.print("Calibrated");
  delay(100);
  lcd.clear();

  previousmicros = micros();
}

void loop() {
  readmpu();
  displayangle = -(calculateangle() - baseangle);
  filteredangle = 0.9 * filteredangle + 0.1 * displayangle;

  if (state == 0) {
    //go forward
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENA, drivespeed);
    analogWrite(ENB, drivespeed);

    if (rampstarted == false) {
      if (filteredangle >= rampstartangle) {
        if (rampstarttime == 0) {
          rampstarttime = millis();
        }
        if (millis() - rampstarttime >= rampconfirmms) {
          rampstarted = true;
          peakangle = filteredangle;
        }
      } 
      else {
        rampstarttime = 0;
      }
    }

    if (rampstarted == true) {
      if (filteredangle > peakangle) {
        peakangle = filteredangle;
      }

      if (filteredangle < topangle) {
        if (toptime == 0) {
          toptime = millis();
        }
        if (millis() - toptime >= topconfirmms) {
          stopcar();
          state = 1;
          waitstart = millis();
          lcd.clear();
        }
      } 
      else {
        toptime = 0;
      }
    }

    //updates the LCD every 150 ms
    if (millis() - lastlcd >= 150) {
      lcd.setCursor(0, 0);
      lcd.print("Angle: ");
      lcd.print(filteredangle);
      lcd.print("     ");
      lcd.setCursor(0, 1);
      lcd.print("Max: ");
      lcd.print(peakangle);
      lcd.print("       ");
      lastlcd = millis();
    }
  }

  else if (state == 1) {
    stopcar();
    int remaining = 4 - (millis() - waitstart) / 1000;
    if (remaining < 1) {
      remaining = 1;
    }

    if (remaining != lastremaining) {
      lcd.setCursor(0, 0);
      lcd.print("Spinning in: ");
      lcd.print(remaining);
      lcd.print(" s     ");
      lastremaining = remaining;
    }

    if (millis() - waitstart >= 4000) {
      yawangle = 0;
      previousmicros = micros();
      lcd.clear();
      state = 2;
    }
  }

  else if (state == 2) {
    unsigned long now = micros();
    float dt = (now - previousmicros) / 1000000.0;
    previousmicros = now;

    //adds up the turning speed over time to get the angle turned
    float gyroz = (rawgz - gyrozoffset) / 131.0;
    yawangle += gyroz * dt;

    //spins the car
    if (fabs(yawangle) < (360.0 - spincomp)) {
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW);
      digitalWrite(IN4, HIGH);
      analogWrite(ENA, spinspeed);
      analogWrite(ENB, spinspeed);
    } 
    else {
      stopcar();
      state = 3;
    }

    //updates the LCD every 150 ms
    if (millis() - lastlcd >= 150) {
      lcd.setCursor(0, 0);
      lcd.print("Rotating        ");
      lcd.setCursor(0, 1);
      lcd.print(fabs(yawangle));
      lcd.print((char)223);
      lcd.print("          ");
      lastlcd = millis();
    }
  }

  else if (state == 3) {
    stopcar();
    if (finaldisplayed == false) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Angle: ");
      lcd.print(peakangle);
      lcd.print((char)223);
      finaldisplayed = true;
    }
  }
}