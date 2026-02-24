#include <Arduino.h>
#include <FastLED.h>

#define PIN_FAN_RPM 5
#define PIN_FAN_PWM 6
#define PIN_LED 17
#define PIN_DATA 3
#define NUM_LEDS 8
#define NUM_LEDS_IDDLE 4
#define DELAY_CLEAR_DATA 2000
#define DELAY_FAN_UPDATE 250
#define FAN_MIN_SPEED 0
#define FAN_MAX_SPEED 80

struct ReceiveData {
  uint16_t rpmMax;
  uint16_t rpmLimit;
  uint16_t rpm;
  uint8_t gearMax;
  uint8_t gear;
  float speed;
} __attribute__((packed));

unsigned long lastUpdatedFanSpeed = 0;

CRGB leds[NUM_LEDS];

byte receivedBytes[sizeof(ReceiveData)];
ReceiveData receivedData;
int byteIndex = 0;
bool newData = false;
unsigned long lastReceivedDataTime = 0;
int currentIddleLedIndex = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_FAN_RPM, INPUT);
  pinMode(PIN_FAN_PWM, OUTPUT);

  pinMode(PIN_LED, OUTPUT);
  FastLED.addLeds<NEOPIXEL, PIN_DATA>(leds, NUM_LEDS);
  FastLED.clear();
  FastLED.show();

  clearReceivedData();
}

void clearReceivedData() {
  receivedData.rpmMax = 7000;
  receivedData.rpmLimit = 5000;
  receivedData.rpm = 0;
  receivedData.gearMax = 5;
  receivedData.gear = 0;
  receivedData.speed = 0;
}

void receiveSerialData() {
  while (Serial.available()) {
    byte inByte = Serial.read();
    
    if (byteIndex < sizeof(ReceiveData)) {
      receivedBytes[byteIndex] = inByte;
      byteIndex++;
      
      if (byteIndex == sizeof(ReceiveData)) {
        newData = true;
        lastReceivedDataTime = millis();
        byteIndex = 0;
      }
    }
  }
}

void processData() {
  receiveSerialData();

  if (millis() - lastReceivedDataTime > DELAY_CLEAR_DATA) {
    clearReceivedData();
    flashIddle();
    return;
  }
  
  FastLED.clear();
  FastLED.show();  

  if (newData) {
    memcpy(&receivedData, receivedBytes, sizeof(ReceiveData));
    newData = false;
  }

  flashLight();
}

void flashIddle() {
  FastLED.clear();
  for (int i = 0; i < NUM_LEDS_IDDLE; i++){
    int indexShifted = currentIddleLedIndex + i;
    if(indexShifted >= NUM_LEDS) indexShifted -= NUM_LEDS;
    leds[indexShifted] = i < NUM_LEDS_IDDLE-1 ? 0x111111 : 0x222222;
  }
  FastLED.show();
  delay(100);
  
  
  if (++currentIddleLedIndex >= NUM_LEDS) currentIddleLedIndex = 0;
}

void flashLight() {
  if (receivedData.rpm <= receivedData.rpmLimit) return;
  
  for (int i = 0; i < NUM_LEDS; i++)
    leds[i] = CRGB::Red;
  FastLED.show();
  delay(50);

  FastLED.clear();
  FastLED.show();
  delay(50);
}

void adjustFanVelocity() {
  if (millis() - lastUpdatedFanSpeed < DELAY_FAN_UPDATE)
    return; 

  float rangeSpeed = receivedData.speed;
  if(rangeSpeed < FAN_MIN_SPEED) rangeSpeed = FAN_MIN_SPEED;
  if(rangeSpeed > FAN_MAX_SPEED) rangeSpeed = FAN_MAX_SPEED;

  int outputPwm = (int) map(rangeSpeed, FAN_MIN_SPEED, FAN_MAX_SPEED, 0, 255);
  analogWrite(PIN_FAN_PWM, outputPwm);
  
  lastUpdatedFanSpeed = millis();
}

void loop() {
  processData();
  adjustFanVelocity();
}