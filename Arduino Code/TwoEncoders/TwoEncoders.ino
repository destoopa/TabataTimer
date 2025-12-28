// Rotary Encoder Inputs
#define EncA1 2
#define SW1 7
#define EncB1 6

#define EncA2 3
#define SW2 5
#define EncB2 4

volatile int counter1 = 0;
volatile int counter2 = 0;

int currentStateEncA1;
int lastStateEncA1;

int currentStateEncA2;
int lastStateEncA2;

void setup() {

  // Set encoder pins as inputs
  pinMode(EncA1, INPUT_PULLUP);
  pinMode(EncB1, INPUT_PULLUP);
  pinMode(SW1,   INPUT_PULLUP);

  // Set encoder pins as inputs
  pinMode(EncA2, INPUT_PULLUP);
  pinMode(EncB2, INPUT_PULLUP);
  pinMode(SW2,   INPUT_PULLUP);

  // Set EncA as input interrupt
  attachInterrupt(digitalPinToInterrupt(EncA1), encoderISR1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(EncA2), encoderISR2, CHANGE);

  // Setup Serial Monitor
  Serial.begin(9600);
  Serial.println("Start code");
}

void loop() {
  noInterrupts(); //safe copy
  long c1 = counter1;
  long c2 = counter2;
  interrupts();

  Serial.print("Counter 1: ");
  Serial.print(c1);
  Serial.print("\t Counter 2: ");
  Serial.println(c2);
  delay(10);
}

void encoderISR1() {
  static uint32_t lastInterruptTime = 0;
  static byte lastA = 0;

  //~0,5ms debounce
  uint32_t now = micros();
  if (now - lastInterruptTime < 500) return;
  lastInterruptTime = now;

  bool A = digitalRead(EncA1);
  bool B = digitalRead(EncB1);

  if (A!= lastA) {
    if (A == B) {
      counter1++;
    } else {
      counter1 --;
    }
  }

  lastA = A;

}

void encoderISR2() {
  static uint32_t lastInterruptTime = 0;
  static byte lastA = 0;

  //~0,5ms debounce
  uint32_t now = micros();
  if (now - lastInterruptTime < 500) return;
  lastInterruptTime = now;

  bool A = digitalRead(EncA2);
  bool B = digitalRead(EncB2);

  if (A!= lastA) {
    if (A == B) {
      counter2++;
    } else {
      counter2 --;
    }
  }

  lastA = A;

}
