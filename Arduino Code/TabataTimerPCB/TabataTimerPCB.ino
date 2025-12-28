//Libraries
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

//Define Pinout
#define restEncoderAPin 2
#define restEncoderBPin 7
#define restEncoderSWPin 6

#define workEncoderPinA 31
#define workEncoderPinB 5
#define workEncoderPinSW 4

#define PlayButtonPin 8

#define BuzzerPin 9

#define DisplayCSPin 10
#define DisplayDINPin 11
#define DisplayCLKPin 13

#define BatteryVoltage A0

//MAX7219 LED Dot Matrix Display stuff
#define DISPLAY_TYPE MD_MAX72XX::FC16_HW
#define MAX_DISPLAYS 4
MD_Parola myDisplay = MD_Parola(DISPLAY_TYPE, DisplayCSPin, MAX_DISPLAYS);

void setup() {
  //Setup Rest Encoder
  pinMode(restEncoderAPin, INPUT_PULLUP);
  pinMode(restEncoderBPin, INPUT_PULLUP);
  pinMode(restEncoderSWPin,INPUT_PULLUP); //Unused
  attachInterrupt(digitalPinToInterrupt(restEncoderAPin), encoderRestISR, CHANGE);
  
  //Setup Work Encoder
  pinMode(workEncoderPinA, INPUT_PULLUP);
  pinMode(workEncoderPinB, INPUT_PULLUP);
  pinMode(workEncoderPinSW,   INPUT_PULLUP); //Unused
  attachInterrupt(digitalPinToInterrupt(workEncoderPinA), encoderWorkISR, CHANGE);

  //Setup Display
  myDisplay.begin();
  myDisplay.setIntensity(0); //Intensity 0 (low) to 15 (bright), can make config?
  myDisplay.displayClear();
}

void loop() {
   
}

//Encoder Intterupt Service Routines
void encoderRestISR() {
  static uint32_t lastInterruptTime = 0;
  static byte lastA = 0;

  //~0,5ms debounce
  uint32_t now = micros();
  if (now - lastInterruptTime < 500) return;
  lastInterruptTime = now;

  bool A = digitalRead(restEncoderAPin);
  bool B = digitalRead(restEncoderBPin);

  if (A!= lastA) {
    if (A == B) {
      // [TODO] Put INC function rest here
    } else {
      // [TODO] Put DEC function rest here
    }
  }

  lastA = A;

}

void encoderWorkISR() {
  static uint32_t lastInterruptTime = 0;
  static byte lastA = 0;

  //~0,5ms debounce
  uint32_t now = micros();
  if (now - lastInterruptTime < 500) return;
  lastInterruptTime = now;

  bool A = digitalRead(workEncoderPinA);
  bool B = digitalRead(workEncoderPinB);

  if (A!= lastA) {
    if (A == B) {
      // [TODO] Put INC function work here
    } else {
      // [TODO] Put DEC function work here
    }
  }

  lastA = A;

}