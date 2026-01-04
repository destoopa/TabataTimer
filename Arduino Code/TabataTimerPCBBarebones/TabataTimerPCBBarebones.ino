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

#define NOTE_B6  1976
#define NOTE_C7  2093

//FSM
enum class State : uint8_t {
  INITIAL,
  PREPARE,
  WORK,
  WORK_PAUZED,
  WORK_SETUP,
  REST,
  REST_PAUZED,
  REST_SETUP
};

const char* toString(State s) { //Purely for debugging
  switch (s) {
    case State::INITIAL: return "INITIAL";
    case State::PREPARE: return "PREPARE";
    case State::WORK:    return "WORK";
    case State::WORK_PAUZED:  return "WORK_PAUZED";
    case State::REST:    return "REST";
    case State::REST_PAUZED:  return "REST_PAUZED";
    case State::WORK_SETUP:  return "WORK_SETUP";
    case State::REST_SETUP:  return "REST_SETUP";
    default:             return "UNKNOWN";
  }
}

const char* toShortString(State s) { //For printing
  switch (s) {
    case State::PREPARE: return "prp";
    case State::WORK:    return "wrk";
    case State::WORK_PAUZED:  return "pau";
    case State::REST:    return "rst";
    case State::REST_PAUZED:  return "hlt";
    case State::WORK_SETUP:  return "WRK";
    case State::REST_SETUP:  return "RST";
    default:             return "???";
  }
}

//---------------------//
//Variable declarations//
//---------------------//
//FSM
State currentState;
State previousState;

unsigned long stateEntryTime = 0;
unsigned long previousStateEntryTime = 0;
unsigned long stopTime = 0;
long remainingTime = 0;

//configurable parameters
int sets = 10;

int globalWorkTime = 90; // 5;
int globalRestTime = 10; //3;
int globalPrepareTime = 5;

int currentWorkTime = 5;
int currentRestTime = 2;
int currentPrepareTime = 5;
int currentSet = 0;

const int MAX_WORK_TIME = 300;
const int MAX_REST_TIME = 300;
const int MIN_WORK_TIME = 5;
const int MIN_REST_TIME = 5;

boolean debug = true;
boolean workChanged = false;
boolean restChanged = false;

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
  Serial.begin(115200);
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
  stateEntryTime = 0;
  remainingTime = 0;
  stopTime = 0;

  displayTextOnly("Testen");
}

//-----------//
//main loop()//
//-----------//
void loop() {
  displayStateAndRemainingTime();

/*  if (debug) {
    Serial.print("1 - State ");
    Serial.print(toString(currentState));
    Serial.print(", remaining ");
    Serial.print(remainingTime);
    Serial.print("s (now: ");
    Serial.print(millis());
    Serial.print("ms, stopTime: ");
    Serial.print(stopTime);
    Serial.println("ms)");
  }
*/
  readButtonInputs();

  long now = millis();
  // actOnButtons(now);

/*  if (debug) {
    Serial.print("2 - State ");
    Serial.print(toString(currentState));
    Serial.print(", remaining ");
    Serial.print(remainingTime);
    Serial.print("s (now: ");
    Serial.print(now);
    Serial.print("ms, stopTime: ");
    Serial.print(stopTime);
    Serial.println("ms)");
  }
*/
  if (currentState == State::PREPARE || currentState == State::WORK || currentState == State::REST || currentState == State::WORK_SETUP || currentState == State::REST_SETUP) {
    //long elapsedTime = (now - stateEntryTime) / 1000;
    remainingTime = ((long)(stopTime/1000)) - ((long)((now+999)/1000));  // We add 999 because after 1 microsecond we still want the same second, doesn't work correctly yet

    // now beep if remainingTime is less then 3s
    checkBeep(stopTime - now);

    if (remainingTime < 0) {
      if (currentState == State::PREPARE) {
        startWork(now, now - stopTime);
      } else if (currentState == State::WORK) {
        startRest(now, now - stopTime);
      } else if (currentState == State::REST) {
        startWork(now, now - stopTime);
      }
    }
  }
}

void checkBeep(long timeInMillisLeft) {
      // Check play tone:
    if (timeInMillisLeft < 4000) {
      switch(currentState) {
        case State::PREPARE:
        case State::REST:
          if (timeInMillisLeft % 1000 < 100) {
            if (timeInMillisLeft < 1000) {
              tone(BuzzerPin, NOTE_B6, 50);
            } else {
              tone(BuzzerPin, NOTE_C7, 50);
            }
          } else {
            noTone(BuzzerPin);
          }
          break;

        case State::WORK:
          if (timeInMillisLeft % 1000 < 100) {
            if (timeInMillisLeft < 1000) {
              tone(BuzzerPin, NOTE_C7, 50);
            } else {
              tone(BuzzerPin, NOTE_B6, 50);
            }
          } else {
            noTone(BuzzerPin);
          }
          break;

        default:
            noTone(BuzzerPin);
            break;
      }
    } else {
      noTone(BuzzerPin);
    }
}

/*
void actOnButtons(long now) {
  if (buttonPressDetected[PLAY_BUTTON]) {
    playPressed(now);
  }
  //
  if (buttonPressDetected[REST_ENCODER_BUTTON]) {
    toggleDebug();
  }
  // WORK_ENCODER_BUTTON
}
*/

void playPressed(long now) {
    switch(currentState) {
      case State::INITIAL:
        startPrepare(now);
        break;
      
      case State::PREPARE:
      case State::REST:
        halt(now);
        break;
        
      case State::WORK:
        pauze(now);
        break;

      case State::WORK_PAUZED:
        resume(now);
        break;

      case State::REST_PAUZED:
        continueRest(now);
        break;
    }
}

void toggleSetup() {
  switch(currentState) {
    case State::PREPARE:
    case State::REST:
      startSetupRest(millis());
      break;

    case State::WORK:
      startSetupWork(millis());
      break;

    case State::REST_SETUP:
      resumeAfterRestSetup();
      break;

    case State::WORK_SETUP:
      resumeAfterWorkSetup();
      break;

    // TODO Determine what to do in other cases, such as INITIAL where it is normal to change
  }

}

void toggleDebug() {
    if (!debug) { 
      Serial.println("Turn on debug"); 
    } else {
      Serial.println("Turn on debug"); 
    }
    debug = !debug;
}

void startPrepare(long now) {
  Serial.println("Start prepare");
  currentState = State::PREPARE;
  remainingTime = currentPrepareTime;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now;
  stopTime = stateEntryTime + remainingTime * 1000;
}

void startWork(long now, long overrunTime) {
  Serial.println("Start work");
  currentState = State::WORK;
  remainingTime = currentWorkTime;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now - overrunTime;
  stopTime = stateEntryTime + remainingTime * 1000;
}

void startRest(long now, long overrunTime) {
  Serial.println("Start rest");
  currentState = State::REST;
  remainingTime = currentRestTime;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now - overrunTime;
  stopTime = stateEntryTime + remainingTime * 1000;
}

void halt(long now) {
  Serial.println("Halt");
  currentState = State::REST_PAUZED;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now;
  stopTime = 0; // Unknown
}

void continueRest(long now) {
  Serial.println("Continue rest");
  currentState = State::REST;
  //long lostTime = stateEntryTime - now;
  stateEntryTime = previousStateEntryTime - (stateEntryTime - now);
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now;
  stopTime = stateEntryTime + remainingTime * 1000;
}

void pauze(long now) {
  Serial.println("Pauze");
  currentState = State::WORK_PAUZED;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now;
  stopTime = 0; // unknown
}

void resume(long now) {
  Serial.println("Resume");
  currentState = State::WORK;
  //long lostTime = stateEntryTime - now;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = previousStateEntryTime - (stateEntryTime - now);
  stopTime = stateEntryTime + remainingTime * 1000;
}

void startSetupRest(long now) {
  Serial.println("Start setup rest");
  currentState = State::REST_SETUP;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now;
  // don't touch stopTime Just continue Rest/Prepare meanwhile
}

void startSetupWork(long now) {
  Serial.println("Start setup work");
  currentState = State::WORK_SETUP;
  previousStateEntryTime = stateEntryTime;
  stateEntryTime = now;
  // don't touch stopTime Just continue Work meanwhile
}

void displayStateAndRemainingTime() {
  switch(currentState) {
    case State::INITIAL:
      if (workChanged) {
        displayTextAndValue("WRK", currentWorkTime);
      } else if (restChanged) {
        displayTextAndValue("RST", currentRestTime);
      } else {
        displayTextOnly("Ready!");
      }
      break;

    case State::WORK:
    case State::WORK_PAUZED:
      if (!restChanged) {
        displayTextAndValue(toShortString(currentState), remainingTime+1);
      } else {
        displayTextAndValue("RST", currentRestTime);
        restChanged = false;        
      }
    case State::PREPARE:
    case State::REST:
    case State::REST_PAUZED:
      if (!workChanged) {
        displayTextAndValue(toShortString(currentState), remainingTime+1);
      } else {
        displayTextAndValue("WRK", currentWorkTime);
        workChanged = false;        
      }
      break;

    case State::WORK_SETUP:
    case State::REST_SETUP:
      if (workChanged) {
        displayTextAndValue("WRK", currentWorkTime);
      } else if (restChanged) {
        displayTextAndValue("RST", currentRestTime);
      } else {
        displayTextAndValue(toShortString(currentState), currentState == State::WORK_SETUP ? currentWorkTime : currentRestTime);
      }
      break;
  }
}

void resumeAfterWorkSetup() {
  Serial.println("Resume after work setup");
  currentState = State::WORK;
  //long lostTime = stateEntryTime - now;
  previousStateEntryTime = stateEntryTime;
  // don't touch stateEntryTime, act as it continued
  // stateEntryTime = previousStateEntryTime - (stateEntryTime - now);
  // don't touch stopTime Just continue Work meanwhile
}

void resumeAfterRestSetup() {
  Serial.println("Resume after rest setup");
  currentState = State::REST;
  //long lostTime = stateEntryTime - now;
  previousStateEntryTime = stateEntryTime;
  // don't touch stateEntryTime, act as it continued
  // stateEntryTime = previousStateEntryTime - (stateEntryTime - now);
  // don't touch stopTime Just continue Work meanwhile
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
          if (i == PLAY_BUTTON) {
            playPressed(millis());
          } else if (i == WORK_ENCODER_BUTTON) {
            toggleSetup();
          } else if (i == REST_ENCODER_BUTTON) {
            toggleDebug();
          }
          buttonPressDetected[i] = false;
        }
      }
    }

    buttonLastReading [i] = buttonReading;
  }
}

//Display functions
void displayTextOnly(String textToDisplay) {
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
    workChanged = true;
    restChanged = false;
    if (A == B) {
      // INCREASE Rotation WorkEncoder detected
      switch(currentState) {
        case State::INITIAL:
        case State::WORK_SETUP:
        case State::REST_SETUP:
        case State::REST:
        case State::REST_PAUZED:
        case State::PREPARE:
          currentWorkTime = min(currentWorkTime + 5, MAX_REST_TIME);
          break;

        case State::WORK:
        case State::WORK_PAUZED:
          stopTime = stopTime + 5 * 1000;
          break;
      }
    } else {
      // DECREASE Rotation WorkEncoder detected
      switch(currentState) {
        case State::INITIAL:
        case State::WORK_SETUP:
        case State::REST_SETUP:
        case State::REST:
        case State::REST_PAUZED:
        case State::PREPARE:
          currentWorkTime = max(currentWorkTime - 5, MIN_WORK_TIME);
          break;

        case State::WORK:
        case State::WORK_PAUZED:
          stopTime = stopTime - 5 * 1000;
          break;
      }
    }
  }

  lastA = A;
}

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
    workChanged = false;
    restChanged = true;
    if (A == B) {
      // INCREASE Rotation RestEncoder detected
      switch(currentState) {
        case State::INITIAL:
        case State::WORK_SETUP:
        case State::REST_SETUP:
        case State::WORK:
        case State::WORK_PAUZED:
          currentRestTime = min(currentRestTime + 5, MAX_REST_TIME);
          break;

        case State::REST:
        case State::REST_PAUZED:
        case State::PREPARE:
          stopTime = stopTime + 5 * 1000;
          break;
      }
    } else {
      // DECREASE Rotation RestEncoder detected
      switch(currentState) {
        case State::INITIAL:
        case State::WORK_SETUP:
        case State::REST_SETUP:
        case State::WORK:
        case State::WORK_PAUZED:
          currentRestTime = max(currentRestTime - 5, MIN_REST_TIME);
          break;

        case State::REST:
        case State::REST_PAUZED:
        case State::PREPARE:
          stopTime = stopTime - 5 * 1000;
          break;
      }
    }
  }

  lastA = A;
}