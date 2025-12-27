// Tabata Timer program with MAX7192
//

#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

const uint16_t WAIT_TIME = 1000;

// Define the number of devices we have in the chain and the hardware interface
// NOTE: These pin numbers will probably not work with your hardware and may
// need to be adapted
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define CLK_PIN   13
#define DATA_PIN  11
#define CS_PIN    10

// Hardware SPI connection
MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
// Arbitrary output pins
// MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

#define SPEED_TIME  50
#define PAUSE_TIME  1000

char text[20];

char buffer[100];

#define STATE_INITIAL 0
#define STATE_PREPARE 1
#define STATE_WORK    2
#define STATE_REST    3
#define STATE_SETUP   4

boolean play = false;

#define buzzer 9
#define resetButton  6
#define playPauseButton   7

// Rotary encoder
#define encButton  5
static int pinA = 2; // Our first hardware interrupt pin is digital pin 2
static int pinB = 3; // Our second hardware interrupt pin is digital pin 3
volatile byte aFlag = 0; // let's us know when we're expecting a rising edge on pinA to signal that the encoder has arrived at a detent
volatile byte bFlag = 0; // let's us know when we're expecting a rising edge on pinB to signal that the encoder has arrived at a detent (opposite direction to when aFlag is set)
volatile byte encoderPos = 0; //this variable stores our current value of encoder position. Change to int or uin16_t instead of byte if you want to record a larger range than 0-255
volatile byte oldEncPos = 0; //stores the last encoder position value so we can compare to the current reading and see if it has changed (so we know when to print to the serial monitor)
volatile byte reading = 0; //somewhere to store the direct values we read from our interrupt pins before checking to see if we have moved a whole detent
// Rotary encoder end

// Rotary encoder 2
#define encButton2  A2
#define pinA2 A3 // Our first hardware interrupt pin is digital pin A3
#define pinB2 A4 // Our second hardware interrupt pin is digital pin A4
volatile byte a2Flag = 0; // let's us know when we're expecting a rising edge on pinA to signal that the encoder has arrived at a detent
volatile byte b2Flag = 0; // let's us know when we're expecting a rising edge on pinB to signal that the encoder has arrived at a detent (opposite direction to when aFlag is set)
volatile byte encoder2Pos = 0; //this variable stores our current value of encoder position. Change to int or uin16_t instead of byte if you want to record a larger range than 0-255
volatile byte oldEnc2Pos = 0; //stores the last encoder position value so we can compare to the current reading and see if it has changed (so we know when to print to the serial monitor)
volatile byte reading2 = 0; //somewhere to store the direct values we read from our interrupt pins before checking to see if we have moved a whole detent
// Rotary encoder end 2


// Rotary encoder 3
#define encButton3  A5;
#define pinA3 A6; // Our first hardware interrupt pin is digital pin 2
#define pinB3 A7; // Our second hardware interrupt pin is digital pin 3
volatile byte a3Flag = 0; // let's us know when we're expecting a rising edge on pinA to signal that the encoder has arrived at a detent
volatile byte b3Flag = 0; // let's us know when we're expecting a rising edge on pinB to signal that the encoder has arrived at a detent (opposite direction to when aFlag is set)
volatile byte encoder3Pos = 0; //this variable stores our current value of encoder position. Change to int or uin16_t instead of byte if you want to record a larger range than 0-255
volatile byte oldEnc3Pos = 0; //stores the last encoder position value so we can compare to the current reading and see if it has changed (so we know when to print to the serial monitor)
volatile byte reading3 = 0; //somewhere to store the direct values we read from our interrupt pins before checking to see if we have moved a whole detent
// Rotary encoder end 3

int state = STATE_INITIAL;

// variable declarations
//byte current_digit;
//int count = 0;
unsigned long stopMillis = 0;
long millisLeft = 0;
//int countToDisplay = 0;
long maxPrepareSeconds = 10;
long maxWorkSeconds = 30;
long maxRestSeconds = 15;
long reps = 10;
long currentRep = 0;
// For tones.h

#define NOTE_B0  31
#define NOTE_C1  33
#define NOTE_CS1 35
#define NOTE_D1  37
#define NOTE_DS1 39
#define NOTE_E1  41
#define NOTE_F1  44
#define NOTE_FS1 46
#define NOTE_G1  49
#define NOTE_GS1 52
#define NOTE_A1  55
#define NOTE_AS1 58
#define NOTE_B1  62
#define NOTE_C2  65
#define NOTE_CS2 69
#define NOTE_D2  73
#define NOTE_DS2 78
#define NOTE_E2  82
#define NOTE_F2  87
#define NOTE_FS2 93
#define NOTE_G2  98
#define NOTE_GS2 104
#define NOTE_A2  110
#define NOTE_AS2 117
#define NOTE_B2  123
#define NOTE_C3  131
#define NOTE_CS3 139
#define NOTE_D3  147
#define NOTE_DS3 156
#define NOTE_E3  165
#define NOTE_F3  175
#define NOTE_FS3 185
#define NOTE_G3  196
#define NOTE_GS3 208
#define NOTE_A3  220
#define NOTE_AS3 233
#define NOTE_B3  247
#define NOTE_C4  262
#define NOTE_CS4 277
#define NOTE_D4  294
#define NOTE_DS4 311
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_FS4 370
#define NOTE_G4  392
#define NOTE_GS4 415
#define NOTE_A4  440
#define NOTE_AS4 466
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_CS5 554
#define NOTE_D5  587
#define NOTE_DS5 622
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_FS5 740
#define NOTE_G5  784
#define NOTE_GS5 831
#define NOTE_A5  880
#define NOTE_AS5 932
#define NOTE_B5  988
#define NOTE_C6  1047
#define NOTE_CS6 1109
#define NOTE_D6  1175
#define NOTE_DS6 1245
#define NOTE_E6  1319
#define NOTE_F6  1397
#define NOTE_FS6 1480
#define NOTE_G6  1568
#define NOTE_GS6 1661
#define NOTE_A6  1760
#define NOTE_AS6 1865
#define NOTE_B6  1976
#define NOTE_C7  2093
#define NOTE_CS7 2217
#define NOTE_D7  2349
#define NOTE_DS7 2489
#define NOTE_E7  2637
#define NOTE_F7  2794
#define NOTE_FS7 2960
#define NOTE_G7  3136
#define NOTE_GS7 3322
#define NOTE_A7  3520
#define NOTE_AS7 3729
#define NOTE_B7  3951
#define NOTE_C8  4186
#define NOTE_CS8 4435
#define NOTE_D8  4699
#define NOTE_DS8 4978

void setup(void)
{
  Serial.begin(9600); // initialize debugging using console
  pinMode(playPauseButton, INPUT_PULLUP);
  pinMode(resetButton, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);

  initializeRotaryEncoder();
  initializeRotaryEncoder2();
  initializeRotaryEncoder3();
  initializeDisplay();

  state = STATE_INITIAL;
}

// ROTARY ENCODER
void initializeRotaryEncoder() {
  pinMode(pinA, INPUT_PULLUP); // set pinA as an input, pulled HIGH to the logic voltage (5V or 3.3V for most cases)
  pinMode(pinB, INPUT_PULLUP); // set pinB as an input, pulled HIGH to the logic voltage (5V or 3.3V for most cases)
  pinMode(encButton, INPUT_PULLUP);
  attachInterrupt(0,PinA,RISING); // set an interrupt on PinA, looking for a rising edge signal and executing the "PinA" Interrupt Service Routine (below)
  attachInterrupt(1,PinB,RISING); // set an interrupt on PinB, looking for a rising edge signal and executing the "PinB" Interrupt Service Routine (below)
}

// Te reactoren naar 1 methode
void initializeRotaryEncoder2() {
  pinMode(pinA2, INPUT_PULLUP); // set pinA as an input, pulled HIGH to the logic voltage (5V or 3.3V for most cases)
  pinMode(pinB2, INPUT_PULLUP); // set pinB as an input, pulled HIGH to the logic voltage (5V or 3.3V for most cases)
  pinMode(encButton2, INPUT_PULLUP);
  // 0 en 1 nog verhogen?
  // Methodes PinA2 en PinB2 nog te schrijven
  attachInterrupt(0,PinA2,RISING); // set an interrupt on PinA, looking for a rising edge signal and executing the "PinA" Interrupt Service Routine (below)
  attachInterrupt(1,PinB2,RISING); // set an interrupt on PinB, looking for a rising edge signal and executing the "PinB" Interrupt Service Routine (below)
}

void initializeRotaryEncoder3() {
  pinMode(pinA3, INPUT_PULLUP); // set pinA as an input, pulled HIGH to the logic voltage (5V or 3.3V for most cases)
  pinMode(pinB3, INPUT_PULLUP); // set pinB as an input, pulled HIGH to the logic voltage (5V or 3.3V for most cases)
  pinMode(encButton3, INPUT_PULLUP);
  // 0 en 1 nog verhogen?
  // Methodes PinA2 en PinB2 nog te schrijven
  attachInterrupt(0,PinA3,RISING); // set an interrupt on PinA, looking for a rising edge signal and executing the "PinA" Interrupt Service Routine (below)
  attachInterrupt(1,PinB3,RISING); // set an interrupt on PinB, looking for a rising edge signal and executing the "PinB" Interrupt Service Routine (below)
}

void PinA(){
  cli(); //stop interrupts happening before we read pin values
  reading = PIND & 0xC; // read all eight pin values then strip away all but pinA and pinB's values
  if(reading == B00001100 && aFlag) { //check that we have both pins at detent (HIGH) and that we are expecting detent on this pin's rising edge
    encoderPos --; //decrement the encoder's position count
    bFlag = 0; //reset flags for the next turn
    aFlag = 0; //reset flags for the next turn

    // New code:
    decreaseValue();
  }
  else if (reading == B00000100) bFlag = 1; //signal that we're expecting pinB to signal the transition to detent from free rotation
  sei(); //restart interrupts
}
void PinB(){
  cli(); //stop interrupts happening before we read pin values
  reading = PIND & 0xC; //read all eight pin values then strip away all but pinA and pinB's values
  if (reading == B00001100 && bFlag) { //check that we have both pins at detent (HIGH) and that we are expecting detent on this pin's rising edge
    encoderPos ++; //increment the encoder's position count
    bFlag = 0; //reset flags for the next turn
    aFlag = 0; //reset flags for the next turn

    // New code:
    increaseValue();
  }
  else if (reading == B00001000) aFlag = 1; //signal that we're expecting pinA to signal the transition to detent from free rotation
  sei(); //restart interrupts
}

void PinA2(){
  cli(); //stop interrupts happening before we read pin values
  reading = PIND & 0xC; // read all eight pin values then strip away all but pinA and pinB's values
  if(reading == B00001100 && aFlag2) { //check that we have both pins at detent (HIGH) and that we are expecting detent on this pin's rising edge
    encoder2Pos --; //decrement the encoder's position count
    bFlag2 = 0; //reset flags for the next turn
    aFlag2 = 0; //reset flags for the next turn

    // New code:
    decreaseValue2();
  }
  else if (reading == B00000100) bFlag2 = 1; //signal that we're expecting pinB to signal the transition to detent from free rotation
  sei(); //restart interrupts
}
void PinB2(){
  cli(); //stop interrupts happening before we read pin values
  reading = PIND & 0xC; //read all eight pin values then strip away all but pinA and pinB's values
  if (reading == B00001100 && bFlag2) { //check that we have both pins at detent (HIGH) and that we are expecting detent on this pin's rising edge
    encoder2Pos ++; //increment the encoder's position count
    bFlag2 = 0; //reset flags for the next turn
    aFlag2 = 0; //reset flags for the next turn

    // New code:
    increaseValue2();
  }
  else if (reading == B00001000) aFlag2 = 1; //signal that we're expecting pinA to signal the transition to detent from free rotation
  sei(); //restart interrupts
}

void PinA3(){
  cli(); //stop interrupts happening before we read pin values
  reading = PIND & 0xC; // read all eight pin values then strip away all but pinA and pinB's values
  if(reading == B00001100 && aFlag3) { //check that we have both pins at detent (HIGH) and that we are expecting detent on this pin's rising edge
    encoder3Pos --; //decrement the encoder's position count
    bFlag3 = 0; //reset flags for the next turn
    aFlag3 = 0; //reset flags for the next turn

    // New code:
    decreaseValue3();
  }
  else if (reading == B00000100) bFlag3 = 1; //signal that we're expecting pinB to signal the transition to detent from free rotation
  sei(); //restart interrupts
}
void PinB3(){
  cli(); //stop interrupts happening before we read pin values
  reading = PIND & 0xC; //read all eight pin values then strip away all but pinA and pinB's values
  if (reading == B00001100 && bFlag3) { //check that we have both pins at detent (HIGH) and that we are expecting detent on this pin's rising edge
    encoder3Pos ++; //increment the encoder's position count
    bFlag3 = 0; //reset flags for the next turn
    aFlag3 = 0; //reset flags for the next turn

    // New code:
    increaseValue3();
  }
  else if (reading == B00001000) aFlag3 = 1; //signal that we're expecting pinA to signal the transition to detent from free rotation
  sei(); //restart interrupts
}

void decreaseValue() {
  Serial.print("decrease work (enc1): ");
  if (state == STATE_SETUP || state == STATE_PREPARE || state == STATE_REST) {
    if (maxWorkSeconds > 5) {
      maxWorkSeconds -= 5;
      Serial.print("Work -5: ");
      Serial.println(maxWorkSeconds);
    }
  } else if (state == STATE_WORK) {
    //stopMillis -= 5000;
    stopMillis -= (millisLeft+150)%5000;
    if (!play) {
      // We need to update millisLeft manually in this case
      millisLeft = stopMillis - millis();
    }
    Serial.print("Timeleft -1s: ");
    Serial.println(millisLeft);
  }
}
void increaseValue() {
  Serial.print("increase work (enc1): ");
  if (state == STATE_SETUP || state == STATE_PREPARE || state == STATE_REST) {
    if (maxWorkSeconds < 200) {
      maxWorkSeconds += 5;
      Serial.print("Work +5: ");
      Serial.println(maxWorkSeconds);
    }
  } else if ( state == STATE_WORK) {
    int diff = millisLeft%5000; // Calculate what to add to the next 5 digit - if within second (diff>4000), add 5 more seconds.
    stopMillis += ((diff>4000)? 10000 : 5000) - diff;
  }
}
void decreaseValue2() {
  Serial.print("decrease prepare (enc2): ");
  if (state == STATE_SETUP || state == STATE_WORK || state == STATE_REST) {
    if (maxPrepareSeconds > 5) {
      maxPrepareSeconds -= 5;
      Serial.print("Prepare -5: ");
      Serial.println(maxPrepareSeconds);
    }
  } else if (state == STATE_PREPARE) {
    //stopMillis -= 5000;
    stopMillis -= (millisLeft+150)%5000;
    if (!play) {
      // We need to update millisLeft manually in this case
      millisLeft = stopMillis - millis();
    }
    Serial.print("Timeleft -1s: ");
    Serial.println(millisLeft);
  }
}
void increaseValue2() {
  Serial.print("increase prepare (enc2): ");
  if (state == STATE_SETUP || state == STATE_WORK || state == STATE_REST) {
    if (maxPrepareSeconds < 200) {
      maxPrepareSeconds += 5;
      Serial.print("Prepare +5: ");
      Serial.println(maxPrepareSeconds);
    }
  } else if ( state == STATE_PREPARE) {
    int diff = millisLeft%5000; // Calculate what to add to the next 5 digit - if within second (diff>4000), add 5 more seconds.
    stopMillis += ((diff>4000)? 10000 : 5000) - diff;
  }
}
void decreaseValue3() {
  Serial.print("decrease rest (enc3): ");
  if (state == STATE_SETUP || state == STATE_PREPARE || state == STATE_WORK) {
    if (maxRestSeconds > 5) {
      maxRestSeconds -= 5;
      Serial.print("Rest -5: ");
      Serial.println(maxRestSeconds);
    }
  } else if (state == STATE_REST) {
    //stopMillis -= 5000;
    stopMillis -= (millisLeft+150)%5000;
    if (!play) {
      // We need to update millisLeft manually in this case
      millisLeft = stopMillis - millis();
    }
    Serial.print("Timeleft -1s: ");
    Serial.println(millisLeft);
  }
}
void increaseValue3() {
  Serial.print("increase rest (enc3): ");
  if (state == STATE_SETUP || state == STATE_PREPARE || state == STATE_WORK) {
    if (maxRestSeconds < 200) {
      maxRestSeconds += 5;
      Serial.print("Rest +5: ");
      Serial.println(maxRestSeconds);
    }
  } else if ( state == STATE_REST) {
    int diff = millisLeft%5000; // Calculate what to add to the next 5 digit - if within second (diff>4000), add 5 more seconds.
    stopMillis += ((diff>4000)? 10000 : 5000) - diff;
  }
}
// END ROTARY ENCODER


void initializeDisplay() {
  // Optie 1:
//  P.begin(2); // 2 zones
//  P.setZone(0, 3, 3); // 1st zone = zone 3 = left matrix
//  P.setZone(1, 0, 2); // 2nd zone = zone 0 to 2 = 3 right side matrices

  // Optie 2:
  P.begin(2); // 2 zones
  P.setZone(0, 2, 3); // 1st zone = zone 3 = left matrix
  P.setZone(1, 0, 1); // 2nd zone = zone 0 to 2 = 3 right side matrices

  // 1 zone:
  //P.begin();
  // Choose from   PA_PRINT,  PA_SCAN_HORIZ,  PA_SCROLL_LEFT,  PA_WIPE,  PA_SCROLL_UP_LEFT,  PA_SCROLL_UP,  PA_OPENING_CURSOR,
  // PA_GROW_UP,  PA_MESH,  PA_SCROLL_UP_RIGHT,  PA_BLINDS,  PA_CLOSING,  PA_RANDOM,  PA_GROW_DOWN,  PA_SCAN_VERT,
  // PA_SCROLL_DOWN_LEFT,  PA_WIPE_CURSOR,   PA_DISSOLVE,  PA_OPENING,  PA_CLOSING_CURSOR,  PA_SCROLL_DOWN_RIGHT,
  // PA_SCROLL_RIGHT,  PA_SLICE,  PA_SCROLL_DOWN,
  //P.displayText("Ready", PA_CENTER, SPEED_TIME, PAUSE_TIME, PA_PRINT, PA_PRINT);
  //displayInitialPodValues();
  //P.print("Ready");
  //displayReady();
}

void displayInitialPodValues() {
  sprintf(text, "prp %d-wrk %d-rst %d", maxPrepareSeconds, maxWorkSeconds, maxRestSeconds);
  P.displayText(text, PA_LEFT, SPEED_TIME, PAUSE_TIME, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
}

void startPrepare() {
  stopMillis = millis() + (maxPrepareSeconds * 1000 - millisLeft);
  state = STATE_PREPARE;
}

void diplayStateAndTimeLeft() {
  boolean ready = P.displayAnimate();
  //if (P.displayAnimate()) { // Even if not all animations are done, update the data anyway
  if (state == STATE_PREPARE || state == STATE_WORK || state == STATE_REST) {
    displayStateAndValue(1+(millisLeft/1000));
  } else if (state == STATE_SETUP_PREPARE) {
    displayStateAndValue(maxPrepareSeconds);
  } else if (state == STATE_SETUP_WORK) {
    displayStateAndValue(maxWorkSeconds);
  } else if (state == STATE_SETUP_REST) {
    displayStateAndValue(maxRestSeconds);
  } else if (state == STATE_SETUP_REPS) {
    displayStateAndValue(reps);
  } else {
    displayReady();
  }
}

char zone0[16];
char zone1[16];

void displayStateAndValue(int valueToDisplay) {
  if (state == STATE_PREPARE || state == STATE_SETUP_PREPARE) {
    sprintf(zone0, "prp");
  } else if (state == STATE_WORK || state == STATE_SETUP_WORK) {
    sprintf(zone0, "wrk");
  } else if (state == STATE_REST || state == STATE_SETUP_REST) {
    sprintf(zone0, "rst");
  } else if (state == STATE_SETUP_REPS) {
    sprintf(zone0, "rep");
  } else {
    sprintf(zone0, "ini");
  }
  sprintf(zone1, "%d", valueToDisplay);
  P.displayZoneText(0, zone0, PA_CENTER, SPEED_TIME, 1000, PA_PRINT, PA_PRINT); // NO_EFFECT for last param?
  P.displayZoneText(1, zone1, PA_CENTER, SPEED_TIME, 1000, PA_PRINT, PA_PRINT);
}

void displaySetup() {
  sprintf(zone0, "%d", work);
  sprintf(zone1, "%d", rest);
  P.displayZoneText(0, zone0, PA_CENTER, SPEED_TIME, 1000, PA_PRINT, PA_PRINT); // NO_EFFECT for last param?
  P.displayZoneText(1, zone1, PA_CENTER, SPEED_TIME, 1000, PA_PRINT, PA_PRINT);
}

void displayReady() {
  sprintf(zone0, "Rea");
  sprintf(zone1, "dy  ");
  P.displayZoneText(0, zone0, PA_CENTER, SPEED_TIME, 1000, PA_PRINT, PA_PRINT); // NO_EFFECT for last param?
  P.displayZoneText(1, zone1, PA_CENTER, SPEED_TIME, 1000, PA_PRINT, PA_PRINT);
}

boolean pressedPlayPause = false;
boolean pressedReset = false;
boolean pressedSetup = false;

void readButtonValues() {
  if(digitalRead(playPauseButton) == 0) {
    if (!pressedPlayPause) {
      pressedPlayPause = true;
      if (play) {
        doPauze();
      } else {
        doPlay();
      }
    }
  } else {
    if (pressedPlayPause) {
      pressedPlayPause = false;
    }
  }

  if(digitalRead(resetButton) == 0) {
    if (!pressedReset) {
      pressedReset = true;
      doReset();
    }
  } else {
    if (pressedReset) {
      pressedReset = false;
    }
  }

  if(digitalRead(encButton) == 0) {
    if (!pressedSetup) {
      pressedSetup = true;
      doSetup();
    }
  } else {
    if (pressedSetup) {
      pressedSetup = false;
    }
  }

// Currently do the same, should increase rep
  if(digitalRead(encButton2) == 0) {
    if (!pressedSetup) {
      pressedSetup = true;
      doSetup();
    }
  } else {
    if (pressedSetup) {
      pressedSetup = false;
    }
  }

// Currently do the same, should decrease rep
  if(digitalRead(encButton3) == 0) {
    if (!pressedSetup) {
      pressedSetup = true;
      doSetup();
    }
  } else {
    if (pressedSetup) {
      pressedSetup = false;
    }
  }
}

void doPlay() {
  Serial.println("Play");
  play = true;
  if (state == STATE_INITIAL || state == STATE_SETUP) {
    state = STATE_PREPARE;
    currentRep = 0;
    stopMillis = millis() + (maxPrepareSeconds * 1000 - millisLeft);
  } else {
    stopMillis = millis() + millisLeft;
  }
}

void doPauze() {
  Serial.println("Pauze");
  play = false;
}

void doReset() {
  Serial.println("Reset");
  play = false;
  state = STATE_PREPARE;
  currentRep = 0;
  millisLeft = maxPrepareSeconds * 1000;
  stopMillis = millis() + millisLeft;
}

void doSetup() {
  Serial.println("Setup");
  play = false;
  if (state == STATE_INITIAL || state == STATE_PREPARE || state == STATE_WORK || state == STATE_REST || state == STATE_SETUP_REPS) {
    state = STATE_SETUP;
  }
  millisLeft = 0;
}

void loop(void) {
  diplayStateAndTimeLeft();

  readButtonValues();

  if (play) {
    millisLeft = stopMillis - millis();
    //Serial.print("Millis left: ");
    //Serial.println(millisLeft);

    // Check play tone:
    if (millisLeft < 4000) {
      if (state == STATE_PREPARE || state == STATE_REST) {
        if (millisLeft % 1000 < 100) {
          if (millisLeft < 1000) {
            tone(buzzer, NOTE_B6, 50);
          } else {
            tone(buzzer, NOTE_C7, 50);
          }
        } else {
          noTone(buzzer);
        }
      } else if (state == STATE_WORK) {
        if (millisLeft % 1000 < 100) {
          if (millisLeft < 1000) {
            tone(buzzer, NOTE_C7, 50);
          } else {
            tone(buzzer, NOTE_B6, 50);
          }
        } else {
          noTone(buzzer);
        }
      }
    } else {
      noTone(buzzer);
    }
    
    if (millisLeft < 0) {
      if (state == STATE_PREPARE) {
        //Serial.print("Start WORK phase: millisLeft = "); Serial.print(millisLeft); Serial.print(" + "); Serial.print(maxWorkSeconds); Serial.print(" x 1000 = "); Serial.println(millisLeft + (maxWorkSeconds*1000));
        millisLeft += maxWorkSeconds*1000;
        stopMillis += maxWorkSeconds*1000;
        state = STATE_WORK;
      } else if (state == STATE_WORK) {
        //Serial.println("Start REST phase");
        millisLeft += maxRestSeconds*1000;
        stopMillis += maxRestSeconds*1000;
        if (++currentRep >= reps && reps > -1) {
          Serial.println("Done");
          tone(buzzer, 2000, 100);
          state = STATE_INITIAL;
        } else {
          Serial.print("Repetition ");
          Serial.print(currentRep);
          Serial.println(" started");
          state = STATE_REST;
        }
      } else if (state == STATE_REST) {
        Serial.println("Start WORK phase");
        millisLeft += maxWorkSeconds*1000;
        stopMillis += maxWorkSeconds*1000;
        state = STATE_WORK;
      }
    }
  }
}
