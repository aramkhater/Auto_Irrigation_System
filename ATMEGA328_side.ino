#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <LowPower.h>
#include <avr/power.h>

#define CE_PIN   9
#define CSN_PIN 10
#define INPUT_PIN   8   // PB0 (pin 14)
#define OUTPUT_PIN  7

RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001";

volatile bool changed = false;
volatile uint8_t currentState = 0;

// ---------------- Pin Change Interrupt ----------------
ISR(PCINT0_vect) {
  currentState = (PINB & _BV(PB0)) ? 1 : 0;
  changed = true;
  
  digitalWrite(OUTPUT_PIN, currentState);

    
    //radio.write(&currentState, sizeof(currentState));
    // Send RF message
    radio.powerUp();
    delay(2);
    radio.write(&currentState, sizeof(currentState));
    radio.powerDown();


}

void disable_unused_peripherals() {
  ADCSRA &= ~(1 << ADEN);
  power_adc_disable();
  power_twi_disable();
  //power_timer0_disable();
  power_timer1_disable();
  power_timer2_disable();
}

void setup() {


  pinMode(INPUT_PIN, INPUT_PULLUP);
  //pinMode(OUTPUT_PIN, OUTPUT);


 // pinMode(INPUT_PIN, INPUT);
  pinMode(OUTPUT_PIN, OUTPUT);

  currentState = (PINB & _BV(PB0)) ? 1 : 0;
  digitalWrite(OUTPUT_PIN, currentState);

  disable_unused_peripherals();

  // Enable PCINT on PB0
  PCICR  |= _BV(PCIE0);
  PCMSK0 |= _BV(PCINT0);
  sei();

SPI.begin();
SPI.beginTransaction(SPISettings(250000, MSBFIRST, SPI_MODE0));
  radio.begin();
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_MIN);
  radio.stopListening();
}

void loop() {
  // 1. Go to sleep first
  LowPower.powerDown(SLEEP_FOREVER, ADC_OFF, BOD_OFF);

  
}
