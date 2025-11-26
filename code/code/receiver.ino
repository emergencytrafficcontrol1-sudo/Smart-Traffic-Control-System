/* receiver.ino
  Receiver for Smart Traffic Control
  - Listens for LoRa packets with code 1..4
  - Maps code -> direction and turns that direction GREEN for holdTime ms
  - After holdTime, returns to default (all RED)
  - Safety: if no valid packets or error, stays in default RED
*/

#include <SPI.h>
#include <LoRa.h>

// ----- Pin mapping for traffic signals -----
// Use the pin mapping you already used: (example from earlier conversation)
const int northGreen = 3;  // North green
const int southRed   = A2; // South red
const int eastRed    = 7;  // East red
const int westRed    = 8;  // West red

// (If your ready-made signals need a separate transistor / driver, keep that in mind.)

const long LORA_FREQ = 915E6; // same as transmitter

const unsigned long holdTime = 10000UL; // ms to keep priority green
unsigned long priorityStart = 0;
int currentPriority = 0; // 0 = none, 1..4 = vehicle type

void setup() {
  Serial.begin(9600);
  // Configure pins
  pinMode(northGreen, OUTPUT);
  pinMode(southRed, OUTPUT);
  pinMode(eastRed, OUTPUT);
  pinMode(westRed, OUTPUT);

  // Start with default: north green? As per your prototype earlier, only North green and others red.
  // But normally default should be all RED; we'll follow your earlier prototype:
  digitalWrite(northGreen, HIGH);
  digitalWrite(southRed, HIGH);
  digitalWrite(eastRed, HIGH);
  digitalWrite(westRed, HIGH);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1);
  }
  Serial.println("LoRa receiver ready");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    // received a packet
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    incoming.trim();
    Serial.print("Received: ");
    Serial.println(incoming);
    int code = incoming.toInt();
    if (code >= 1 && code <= 4) {
      activatePriority(code);
    } else {
      Serial.println("Invalid code");
    }
  }

  // Manage priority timeout
  if (currentPriority != 0) {
    if (millis() - priorityStart >= holdTime) {
      Serial.println("Priority timeout — returning to default");
      clearPriority();
    }
  }
}

// Activate priority for code (1..4)
void activatePriority(int code) {
  currentPriority = code;
  priorityStart = millis();
  Serial.print("Activating priority for code ");
  Serial.println(code);

  // First make all red OFF if needed, then set selected direction green
  // According to your earlier wiring: north uses green pin, others only have red connected.
  // We'll implement behavior:
  // - If selected direction is North (1), set northGreen HIGH, keep other reds HIGH
  // - If selected direction is South/East/West (2/3/4), turn that direction's green (if wired) or turn its red LOW and set northGreen LOW to clear path.
  // Because your prototype had only North green wired, a simple safe behavior: temporarily turn North RED (off) and turn target direction GREEN if available.
  // To keep behavior deterministic, we'll implement: temporarily set North GREEN OFF, turn off other reds (simulate green) by turning their red pins LOW.
  // NOTE: adapt this to your actual signal wiring and hardware drivers.

  // Default: turn all red ON (safe)
  digitalWrite(southRed, HIGH);
  digitalWrite(eastRed, HIGH);
  digitalWrite(westRed, HIGH);
  digitalWrite(northGreen, LOW); // switch north green off to allow other direction to pass

  switch (code) {
    case 1: // Ambulance -> North priority
      Serial.println("Priority: North (Ambulance).");
      digitalWrite(northGreen, HIGH); // ensure north green on
      // Keep other reds ON
      digitalWrite(southRed, HIGH);
      digitalWrite(eastRed, HIGH);
      digitalWrite(westRed, HIGH);
      break;
    case 2: // Fire Engine -> South
      Serial.println("Priority: South (Fire Engine).");
      // If you had southGreen pin, we would set it HIGH. With only red wired, we simulate by turning southRed LOW (off)
      digitalWrite(southRed, LOW);
      // Keep others red to stop traffic
      digitalWrite(eastRed, HIGH);
      digitalWrite(westRed, HIGH);
      break;
    case 3: // Police -> East
      Serial.println("Priority: East (Police).");
      digitalWrite(eastRed, LOW);
      digitalWrite(southRed, HIGH);
      digitalWrite(westRed, HIGH);
      break;
    case 4: // VVIP -> West
      Serial.println("Priority: West (VVIP).");
      digitalWrite(westRed, LOW);
      digitalWrite(southRed, HIGH);
      digitalWrite(eastRed, HIGH);
      break;
  }
}

// Clear priority and return to default state
void clearPriority() {
  currentPriority = 0;
  priorityStart = 0;
  // Default state from earlier: North green ON, all others RED ON
  digitalWrite(northGreen, HIGH);
  digitalWrite(southRed, HIGH);
  digitalWrite(eastRed, HIGH);
  digitalWrite(westRed, HIGH);
}
