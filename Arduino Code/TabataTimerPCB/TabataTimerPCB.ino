//Libraries
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

//Define Pinout
#define restEncoderAPin 2
#define restEncoderBPin 6
#define restEncoderSWPin 7

#define workEncoderPinA 3
#define workEncoderPinB 4
#define workEncoderPinSW 5

#define PlayButtonPin 8

#define BuzzerPin 9

#define DisplayCSPin 10
#define DisplayDINPin 11 //Implicit, not needed
#define DisplayCLKPin 13 //Implicit, not needed

#define BatteryVoltage A0

//MAX7219 LED Dot Matrix Display
#define DISPLAY_TYPE MD_MAX72XX::FC16_HW
#define MAX_DISPLAYS 4
MD_Parola myDisplay = MD_Parola(DISPLAY_TYPE, DisplayCSPin, MAX_DISPLAYS);
char leftZoneBuffer[16];
char rightZoneBuffer[16];
#define LEFT_ZONE 0
#define RIGHT_ZONE 1
#define DISPLAY_SPEED 50
#define DISPLAY_PAUSE 1000

//FSM
enum class State : uint8_t {
  INITIAL,
  PREPARE,
  WORK,
  REST
};

State currentState;
State nextState;
State previousState;


//Variable declarations
unsigned long stopMillis = 0;
long millisLeft = 0;
long maxPrepareSeconds = 10;
long maxWorkSeconds = 30;
long maxRestSeconds = 15;
long reps = 10;
long currentRep = 0;

//Button Reading and debouncing
enum ButtonID {
  REST_ENCODER_BUTTON,
  WORK_ENCODER_BUTTON,
  PLAY_BUTTON,
  NUM_BUTTONS  //Keep last, defines max of arrays
};
const byte buttonPin[NUM_BUTTONS] = {restEncoderSWPin, workEncoderPinSW, PlayButtonPin};

bool buttonState[NUM_BUTTONS];
bool buttonLastReading[NUM_BUTTONS];
unsigned long buttonLastDebounceTime[NUM_BUTTONS];

const unsigned long buttonDebounceDelay = 50; // ms

void setup() {
  Serial.begin(9600);
  Serial.println("Start code TabataTimer");
  
  //Setup Rest Encoder
  pinMode(restEncoderAPin, INPUT_PULLUP);
  pinMode(restEncoderBPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(restEncoderAPin), encoderRestISR, CHANGE);
  
  //Setup Work Encoder
  pinMode(workEncoderPinA, INPUT_PULLUP);
  pinMode(workEncoderPinB, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(workEncoderPinA), encoderWorkISR, CHANGE);

  //Setup Buzzer
  pinMode(BuzzerPin, OUTPUT);

  //Setup Display
  myDisplay.begin(2); // 2 zones
  myDisplay.setZone(0, 2, 3); // 1st zone = zone 3 = left matrix
  myDisplay.setZone(1, 0, 1); // 2nd zone = zone 0 to 2 = 3 right side matrices
  myDisplay.setIntensity(0); //Intensity 0 (low) to 15 (bright), can make config?
  myDisplay.displayClear();

  //Setup/init Buttons (encoders and playbutton)
  for (byte i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttonPin[i], INPUT_PULLUP);
    buttonState[i] = HIGH;
    buttonLastReading [i] = HIGH;
    buttonLastDebounceTime[i] = 0;
  }

  //Setup FSM
  currentState = State::INITIAL;
}

void loop() {
  //readButtonInputs();
  //mainFSM();
  
  // displayStateAndValue(10);
  // delay(1000);
  // displayStateAndValue(15);

  //TESTING
  displayString("Ready");
  delay(3000);
  displayString("Test");
  delay(3000);
  displayString("A1");
  delay(3000);
  displayString("lllll");
  delay(3000);
  displayString("A really long string that might break something");
  delay(3000);
}

//Main logic
void mainFSM() {
  previousState = currentState;
  currentState = nextState;

  switch (currentState) {
    case State::INITIAL:
      //Do main logic
      //Set next state
      nextState = State::PREPARE;
      break;

    case State::PREPARE:
      if (previousState != currentState) { //Do once when entering state
        displayStateAndValue(10);
      }
      
      nextState = State::PREPARE;
      break;
  
    case State::WORK:

      nextState = State::WORK;
      break;

    case State::REST:

      nextState = State::REST;
      break;

    default:
      break;
  }
}

//Read and handle buttonpresses (and debounce)
void readButtonInputs() {
  for (byte i = 0; i < NUM_BUTTONS; i++) {
    bool buttonReading = digitalRead(buttonPin[i]);

    if (buttonReading != buttonLastReading [i]) {
      buttonLastDebounceTime[i] = millis();
    }

    if ((millis() - buttonLastDebounceTime[i]) > buttonDebounceDelay) {
      if (buttonReading != buttonState[i]) {
        buttonState[i] = buttonReading;

        if (buttonState[i] == LOW) {
          onButtonPressed(i);
        }
      }
    }

    buttonLastReading [i] = buttonReading;
  }
}

void onButtonPressed(byte buttonIndex) {
  switch (buttonIndex) {
    case REST_ENCODER_BUTTON:
      //Logic
      Serial.println("RestEncoderSW Pressed");
      break;
      
    case WORK_ENCODER_BUTTON:
      //Logic
      Serial.println("WorkEncoderSW Pressed");
      break;

    case PLAY_BUTTON:
      //Logic
      Serial.println("Playbutton Pressed");
      break;

    default: Serial.println("Undefined button pressed?");
  }
}

//Display functions
void displayString(String textToDisplay) {
  String leftText, rightText;
  if (textToDisplay.length() <= 3) {
    leftText = textToDisplay;
    rightText = "";
  } else {
    leftText = textToDisplay.substring(0, 3);
    rightText = textToDisplay.substring(3);
  }

  leftText.toCharArray(leftZoneBuffer, sizeof(leftZoneBuffer));
  rightText.toCharArray(rightZoneBuffer, sizeof(rightZoneBuffer));

  myDisplay.displayZoneText(LEFT_ZONE, leftZoneBuffer, PA_LEFT, 0, 0, PA_NO_EFFECT, PA_NO_EFFECT);
  myDisplay.displayZoneText(RIGHT_ZONE, rightZoneBuffer, PA_LEFT, 0, 0, PA_NO_EFFECT, PA_NO_EFFECT);
  myDisplay.displayAnimate(); // Call update of display
}

void displayStateAndValue(int valueToDisplay) {
  switch (currentState) {
    case State::PREPARE:
      sprintf(leftZoneBuffer, "PRP");
      break;
    
    case State::WORK:
      sprintf(leftZoneBuffer, "WRK");
      break;
      
    case State::REST:
      sprintf(leftZoneBuffer, "RST");
      break;
    
    default:
    sprintf(leftZoneBuffer, "?");
      break;
  }
  sprintf(rightZoneBuffer, "%d", valueToDisplay);
  myDisplay.displayZoneText(LEFT_ZONE, leftZoneBuffer, PA_LEFT, 0, 0, PA_NO_EFFECT, PA_NO_EFFECT);
  myDisplay.displayZoneText(RIGHT_ZONE, rightZoneBuffer, PA_RIGHT, 0, 0, PA_NO_EFFECT, PA_NO_EFFECT);
  myDisplay.displayAnimate(); // Call update of display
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