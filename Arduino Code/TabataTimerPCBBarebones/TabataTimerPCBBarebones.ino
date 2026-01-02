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
#define DisplayDINPin 11 //Not directly used, assumed by MD_Parola
#define DisplayCLKPin 13 //Not directly used, assumed by MD_Parola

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
  PAUSE,
  REST
};

const char* toString(State s) { //Purely for debugging
  switch (s) {
    case State::INITIAL: return "INITIAL";
    case State::PREPARE: return "PREPARE";
    case State::WORK:    return "WORK";
    case State::PAUSE:   return "PAUSE";
    case State::REST:    return "REST";
    default:             return "UNKNOWN";
  }
}

//---------------------//
//Variable declarations//
//---------------------//
//FSM
State currentState;
State previousState;
State nextState;

unsigned long stateEntryTime = 0;

//configurable parameters
int sets = 10;

int globalWorkTime = 5;
int globalRestTime = 3;

int currentWorkTime = 5;
int currentRestTime = 2;
int currentSet = 0;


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

bool buttonPressDetected[NUM_BUTTONS];
bool buttonLongPressDetected[NUM_BUTTONS];

const unsigned long buttonDebounceDelay = 50; // ms


//------------//
//Main Setup()//
//------------//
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
    buttonLastReading[i] = HIGH;
    buttonLastDebounceTime[i] = 0;

    buttonPressDetected[i] = false;
    buttonLongPressDetected[i] = false;
  }

  //Setup FSM
  currentState = State::INITIAL;
  previousState = State::INITIAL;
  nextState = State::INITIAL;
}

//-----------//
//main loop()//
//-----------//
void loop() {
  //Have fun :)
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
          buttonPressDetected[i] = true; //TODO long button press detection. only set flag on release or timeout?
          //onButtonPressed(i);
        }
      }
    }

    buttonLastReading [i] = buttonReading;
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

void displayTextAndValue(String textToDisplay, int valueToDisplay) {
  //String longer then 3 handeling?
  textToDisplay.toCharArray(leftZoneBuffer, sizeof(leftZoneBuffer));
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
      // INCREASE Rotation RestEncoder detected
    } else {
      // DECREASE Rotation RestEncoder detected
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
      // INCREASE Rotation WorkEncoder detected
    } else {
      // DECREASE Rotation WorkEncoder detected
    }
  }

  lastA = A;

}