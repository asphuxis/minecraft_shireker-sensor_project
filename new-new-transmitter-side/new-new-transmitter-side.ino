#include <SD.h>
#include <SPI.h>
#include <TMRpcm.h>
#include <avr/io.h>

#define SD_CS 4
#define Button_D2 2


TMRpcm audio;

const char* audioSensor[] = {"sensor1.wav", "sensor2.wav", "sensor3.wav", "sensor4.wav", "sensor5.wav"};

int soundCount = 0;

void playSculkEffect(){
  
  const char** files = nullptr;
  files=audioSensor;
  Serial.println(files[soundCount]);
  Serial.println(soundCount);
  audio.play((char*)files[soundCount]);

  if(soundCount == 4){
    soundCount = 0;
  } else {
    soundCount++;
  }

}

void sendDataOverRF(){
  digitalWrite(Button_D2, HIGH);
  delay(50);
  digitalWrite(Button_D2, LOW);
};


void setup() {

  Serial.begin(9600);

  pinMode(Button_D2, OUTPUT);

  // Määritetään A0 syöttöpinniks, tän voi salee vaihtaa mut 6 ja 7 on "ongelmallisia" ehkä emt pitää kysyä
  DDRC &= ~(1 << DDC0);

  // Referenssijännitteen valinta -> otetaan käyttöön AVCC eli 5V refe
  ADMUX = (1 << REFS0);

  // Prescaler käyttöönotto ja määritys; 1,1,1 == 128
  ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

  if (!SD.begin(SD_CS)) {
    Serial.println("SD initialization failed!");
    return;
  }
  audio.speakerPin = 9;
  audio.setVolume(5);   // 0 to 7
  audio.quality(1);

}

void loop() {

  ADCSRA |= (1 << ADSC);
  while (ADCSRA & (1 << ADSC));
  uint16_t soundValue = ADC;
  
  Serial.println(soundValue);

  if(soundValue > 200){
    playSculkEffect();
    sendDataOverRF();
    delay(500);
  }

  delay(100);

}
