/* transmitter.ino
  Transmitter for Smart Traffic Control
  - Rotary encoder selects vehicle type (1..4)
  - Push button sends the selection as a small LoRa packet
  - Uses LoRa library (Sandeep Mistry)
*/

#include <SPI.h>
#include <LoRa.h>

// ----- Hardware pins (change if needed) -----
const int encA = 2;     // Encoder A (must be interrupt-capable on Uno)
const int encB = 4;     // Encoder B
const int encBtn = 5;   // Encoder push button (send)
const int selLed = 13;  // Optional: indicates transmit
// LoRa SPI pins: default for Arduino UNO (SS=10, RST=9, DIO0=2) — but we use our pins below if needed
const long LORA_FREQ = 915E6; // Change if you need another freq (e.g., 868E6)

// ----- State -----
volatile int encoderPos = 0; // 0..3 -> we will map to 1..4
int lastEncA = LOW;
unsigned long lastSendMillis = 0;
const unsigned long sendDebounce = 300; // ms

void setup() {
  Serial.begin(9600);
  pinMode(encA, INPUT_PULLUP);
  pinMode(encB, INPUT_PULLUP);
  pinMode(encBtn, INPUT_PULLUP);
  pinMode(selLed, OUTPUT);
  digitalWrite(selLed, LOW);

  // Simple encoder initial read
  lastEncA = digitalRead(encA);

  // Initialize LoRa (using default pins: NSS=10, RST=9, DIO0=2)
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed. Check wiring.");
    while (1);
  }
  Serial.println("LoRa init OK");
  encoderPos = 0; // default selection -> 0 (Ambulance)
  printSelection();
}

void loop() {
  // Read encoder (simple state-machine)
  int newEncA = digitalRead(encA);
  int newEncB = digitalRead(encB);
  if (newEncA != lastEncA) {
    // A changed -> determine direction from B
    if (newEncB != newEncA) { // clockwise
      encoderPos++;
    } else { // counter-clockwise
      encoderPos--;
    }
    // wrap 0..3
    if (encoderPos < 0) encoderPos = 3;
    if (encoderPos > 3) encoderPos = 0;
    printSelection();
    lastEncA = newEncA;
    delay(3); // small debounce
  }

  // Send on button press (active LOW)
  if (digitalRead(encBtn) == LOW) {
    if (millis() - lastSendMillis > sendDebounce) {
      sendSelection();
      lastSendMillis = millis();
      // wait until release
      while (digitalRead(encBtn) == LOW) delay(10);
    }
  }
}

// map encoderPos 0..3 to vehicle codes 1..4
int getVehicleCode() {
  return encoderPos + 1;
}

void sendSelection() {
  int code = getVehicleCode();
  Serial.print("Sending selection: ");
  Serial.println(code);
  digitalWrite(selLed, HIGH);
  // Send as single byte representing code '1','2','3','4'
  LoRa.beginPacket();
  LoRa.print(code); // small payload
  LoRa.endPacket();
  delay(150); // short LED flash
  digitalWrite(selLed, LOW);
}

void printSelection() {
  String names[4] = {"Ambulance", "Fire Engine", "Police", "VVIP"};
  Serial.print("Selected: ");
  Serial.println(names[encoderPos]);
  // Optionally blink built-in LED corresponding to selection count
  // (not necessary)
}
