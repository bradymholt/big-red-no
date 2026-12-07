const int SLOWEST = 1000;    // milliseconds on (and off) at the start
const int FASTEST = 15;      // start over once it gets this fast
const float SPEEDUP = 0.85;  // each blink is 85% as long as the last

int wait = SLOWEST;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  // The D1's built-in LED is active-low: LOW turns it on.
  digitalWrite(LED_BUILTIN, LOW);
  delay(wait);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(wait);

  wait = wait * SPEEDUP;
  if (wait < FASTEST) {
    wait = SLOWEST;
  }
}
