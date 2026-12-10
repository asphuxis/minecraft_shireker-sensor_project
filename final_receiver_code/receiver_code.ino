#include <SD.h>
#include <SPI.h>
#include <TMRpcm.h>
#include <util/atomic.h>
#include <avr/wdt.h>
#include <EEPROM.h>

TMRpcm audio;

const uint8_t COUNTER_ADDR = 10;
const uint8_t SD_CS = 4;

volatile unsigned long long millisCounter = 0;
volatile bool spawnFlag = false, saveFlag = false;
volatile uint8_t signalCounter = 0;

const char* audioFiles[] = {"shriek1.wav", "shriek2.wav", "shriek3.wav", "shriek4.wav", "shriek5.wav"};
const char* spawnFile = "spawn.wav";
const int numFiles = sizeof(audioFiles) / sizeof(audioFiles[0]);

int8_t lastIndex = -1;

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

void initReceiver(){
  DDRB &= ~(1 <<PB0);  // set pin 8 as input
  PORTB |= (1 << PB0);   // internal pull-up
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


void initTimerCounter2(){
  TCCR2A = 0x00;  // normal mode
  TCCR2B = 0x00;  // TC0 off
  
  TCCR2A |= (1 << WGM21); // Waveform Generation Mode
  TCCR2B = (1 << CS22); // set prescaler to 64

  // Output Compare Register
  // 1 ms time delay, prescaler 
  //(16000000 / (64 * 1000)) - 1 = 249
  OCR2A = 249;
	
  TCNT2 = 0; // set the counter to 0
  
  // Timer Interrupt Mask Register 
  TIMSK2 |= (1 << OCIE2A);
}

void initWatchdog(){
  wdt_reset();  // Clear watchdog timer
  wdt_enable(WDTO_2S);
}

// =====================================================================

void loadEepromCounter(){
  EEPROM.get(COUNTER_ADDR, signalCounter);

  if (signalCounter > 4) {
    signalCounter = 0;
  }
}

void saveEepromCounter(){
  EEPROM.put(COUNTER_ADDR, signalCounter);
}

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

void playSpawnSound(){
  if(!spawnFile)
    return;

  audio.play(spawnFile);
}

// Update 7-segment display pins (PB2-PB4 and PD3, PD5-PD7) without affecting other pins
void printNumber(){
  PORTC = (PORTC & 0b11000111) | (numsC[signalCounter] & 0b00111000);
  PORTD = (PORTD & 0b00010111) | (numsD[signalCounter] & 0b11101000);
}


unsigned long long customMillis(){
  unsigned long long m = 0;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
    m = millisCounter;
  }
  return m;
}

bool readReceiverValue(){
  return PINB & 0b00000001;
}

// =====================================================================

void setup() {  

  // reset watchdog
  MCUSR = 0;
  wdt_disable();

  cli();  // disable interrupts 

  // generate random seed from floating analog pin value and micros
  randomSeed(analogRead(A1) ^ micros());  
  audio.speakerPin = 9;

  if (!SD.begin(SD_CS)) 
    while (true) {}

  audio.setVolume(5);          
  audio.quality(1);

  initSegDisplay();
  initButton();
  initReceiver();
  initTimerCounter2();
  initWatchdog();

  // get signalCounter from EEPROM and print the number to 7-seg
  loadEepromCounter();
  printNumber();

  sei();  // Enable global interrupts
}

void loop() {

  static bool lastValue = 0, value = 0;
  static unsigned long long previousMillis = 0, decreaseMillis = 0;

  unsigned long long currentMillis = customMillis();

  value = readReceiverValue(); 

  if (value && !lastValue && currentMillis - previousMillis >= 50){

    previousMillis = currentMillis;

    if(signalCounter < 4)
      signalCounter++;

    printNumber();
    saveFlag = true;    

    if (signalCounter == 4) {
      spawnFlag = true;
    }

    if (!audio.isPlaying()) {
      playRandomSound();
    }

    value = 0;
  }
  lastValue = value;  

  // Decrease and print Counter every 30 seconds 
  if(currentMillis - decreaseMillis >= 30000 && signalCounter >= 1){    
    signalCounter--;
    printNumber();
    decreaseMillis = currentMillis;
    saveFlag = true;
  }

  // play the spawning sound
  if (spawnFlag && !audio.isPlaying()) {
    spawnFlag = false;
    playSpawnSound();
  }

  // save the signalCounter to EEPROM after reset
  if (saveFlag){
    saveFlag = false;
    saveEepromCounter();
  }

  wdt_reset();  // Clear watchdog timer
}

// Inteterrupt Service Routine timer2
ISR(TIMER2_COMPA_vect){
  millisCounter++;
}

// inteterrupt service routine INT0
ISR(INT0_vect){  
  signalCounter = 0;
  printNumber();
  saveFlag = true;
}
