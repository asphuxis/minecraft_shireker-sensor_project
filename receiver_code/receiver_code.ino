#include <SD.h>
#include <SPI.h>
#include <TMRpcm.h>
#include <util/atomic.h>

#define SD_CS 4

TMRpcm audio;

volatile uint8_t secCounter = 0;
volatile unsigned long millisCounter = 0;
volatile uint8_t buttonCounter = 0;

const char* audioFiles[] = {"shriek1.wav", "shriek2.wav", "shriek3.wav", "shriek4.wav", "shriek5.wav"};
const int numFiles = sizeof(audioFiles) / sizeof(audioFiles[0]);

uint8_t lastIndex = -1;

// G = PD7, F = PD6, E = PD5, D = PD3
const uint8_t numsD[]{
  0b01101000, // 0: F E D
  0b00000000, // 1: -
  0b10101000, // 2: G E D
  0b10001000, // 3: G D
  0b11000000, // 4: G F
  0b11001000, // 5: G F D
  0b11101000, // 6: G F E D
  0b00000000, // 7: -
  0b11101000, // 8: G F E D 
  0b11001000  // 9: G F D
};

/// taytyy siirtaa kayttamaan esim DDRC PC5 PC4 ja PC3 (A3-A5)

// // C = PB4, B = PB3, A = PB2
// const uint8_t numsB[]{
//   0b00011100, // 0: C B A
//   0b00011000, // 1: C B
//   0b00001100, // 2: B A
//   0b00011100, // 3: C B A
//   0b00011000, // 4: B C 
//   0b00010100, // 5: C A
//   0b00010100, // 6: C A
//   0b00011100, // 7: C B A
//   0b00011100, // 8: C B A
//   0b00011100  // 9: C B A
// };

// C = PC3, B = PC4, A = PC5
const uint8_t numsC[]{
  0b00111000, // 0: C B A
  0b00011000, // 1: C B
  0b00110000, // 2: B A
  0b00111000, // 3: C B A
  0b00011000, // 4: B C
  0b00101000, // 5: C A
  0b00101000, // 6: C A
  0b00111000, // 7: C B A
  0b00111000, // 8: C B A
  0b00111000  // 9: C B A
};

// =====================================================================

void initSegDisplay(){
  // Set 7-seg display led pins as output
  DDRC |= (1 << PC3) | (1 << PC4) | (1 << PC5);
  DDRD |= (1 << PD3) | (1 << PD5) | (1 << PD6) | (1 << PD7);
}

void initButton(){
  // Data Direction Register D
  DDRD &= ~(1 << PD2);  // Set pin 2 as input (0)
  // Data Register D
  PORTD &= ~(1 << PD2); // Disable internal pull-up (0)

  // External Interruptor Controll Register A
  // ISC01 = 1 ja ISC00 = 0 => falling edge
  EICRA |= (1 << ISC01);
  EICRA &= ~(1 << ISC00);

  // External Interrupt Mask
  EIMSK |= (1 << INT0);
}

// void initTimerCounter1(){

//   // Timer/Counter Control Register 
//   TCCR1A = 0x00;  //Normal Mode
//   TCCR1B = 0x00;  //TC1 is OFF
  
//   // set prescaler to 256 and CTC (Clear Timer on Compare Match)
//   TCCR1B |= (1 << CS12) | (1 << WGM12);

//   // Output Compare Register 
//   // 1000 ms time delay, prescaler 256
//   // (62499 + 1) / 62500 = 1 s
//   OCR1A = 62499;

//   // Timer Interrupt Mask Register 
//   TIMSK1 |= (1 << OCIE1A);
// }

void initTimerCounter0(){

  TCCR0A = 0x00;  // normal mode
  TCCR0B = 0x00;  // TC0 off

  TCCR0A |= (1 << WGM01);
  TCCR0B = (1 << CS01) | (1 << CS00);

  // Output Compare Register
  // 1 ms time delay, prescaler 
  //(16000000 / (64 * 1000)) - 1 = 249
  OCR0A = 249;  

  // Timer Interrupt Mask Register 
  TIMSK0 |= (1 << OCIE0A);
}

// =====================================================================

//
void playRandomSound(){

  if (numFiles == 0)
    return;

  int index = random(numFiles);

  if (numFiles > 1){
    while(index == lastIndex){
      index = random(numFiles);
    }
  }

  lastIndex = index;

  audio.play(audioFiles[index]);
}

// Update 7-segment display pins (PB2-PB4 and PD3, PD5-PD7) without affecting other pins
void printNumber(){
  PORTC = (PORTC & 0b11000111) | (numsC[buttonCounter] & 0b00111000);
  PORTD = (PORTD & 0b00010111) | (numsD[buttonCounter] & 0b11101000);
}


unsigned long customMillis(){
  unsigned long millis = 0;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
    millis = millisCounter;
  }
  return millis;
}

// =====================================================================

void setup() {  

  Serial.begin(115200);
  cli();  // disable interrupts 

  // generate random seed from floating analog pin value and micros
  randomSeed(analogRead(A1) ^ micros());  
  audio.speakerPin = 9;

  if (!SD.begin(SD_CS)) 
    while (true) {}

  audio.setVolume(5);          
  audio.quality(1);

  // init 
  initSegDisplay();
  initButton();
  // initTimerCounter1();
  initTimerCounter0();

  sei();  // Enable global interrupts
}

void loop() {

  char buffer[200];
  static unsigned long previousMillis = 0;
  static uint8_t lastCounter = 0;

  unsigned long currentMillis = customMillis();

  //
  if(currentMillis - previousMillis >= 30 && lastCounter != buttonCounter){
    
    printNumber();
    sprintf(buffer, "Current number: %d", buttonCounter);
    Serial.println(buffer);
    lastCounter = buttonCounter;
    previousMillis = currentMillis;

    playRandomSound();
  }
}

// // inteterrupt service routine timer1
// ISR(TIMER1_COMPA_vect){
//   secCounter++;
// }

// inteterrupt service routine timer0 
ISR(TIMER0_COMPA_vect){
  millisCounter++;
}

// inteterrupt service routine INT0
ISR(INT0_vect){
  buttonCounter++;

  if(buttonCounter > 9){
    buttonCounter = 0;
  }
}
