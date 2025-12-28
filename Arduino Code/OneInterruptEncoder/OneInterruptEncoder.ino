// Rotary Encoder Inputs
#define EncA 2
#define SW 7
#define EncB 6


volatile int counter = 0;
int currentStateEncA;
int lastStateEncA;
String currentDir = "";
unsigned long lastButtonPress = 0;

void setup() {

  // Set encoder pins as inputs
  pinMode(EncA, INPUT_PULLUP);
  pinMode(EncB, INPUT_PULLUP);
  pinMode(SW,   INPUT_PULLUP);

  // Set EncA as input interrupt
  attachInterrupt(digitalPinToInterrupt(EncA), encoderISR, CHANGE);

  // Setup Serial Monitor
  Serial.begin(9600);
  Serial.println("Start code");
}

void loop() {
  noInterrupts(); //safe copy
  long c = counter;
  interrupts();
  
  if (digitalRead(SW) == LOW) {
    
  }

  Serial.println(c);
  delay(10);
}

void encoderISR() {
  static uint32_t lastInterruptTime = 0;
  static byte lastA = 0;

  //~0,5ms debounce
  uint32_t now = micros();
  if (now - lastInterruptTime < 500) return;
  lastInterruptTime = now;

  bool A = digitalRead(EncA);
  bool B = digitalRead(EncB);

  if (A!= lastA) {
    if (A == B) {
      counter++;
    } else {
      counter --;
    }
  }

  lastA = A;
  
  /*
  Serial.print("Trigger and B: ");
  Serial.print( digitalRead(EncB) );
  Serial.println(" Counter =" + counter);
  */
}
