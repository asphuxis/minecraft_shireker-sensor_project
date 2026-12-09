#include <SD.h>
#include <SPI.h>
#include <TMRpcm.h>
#include <avr/io.h>

#define SD_CS 4 // Määrietään SD-kortti shieldin pinni
#define Button_D2 2 // Määritetään RF-lähettimen "Nappi" 


TMRpcm audio; // Luo ääniluokan

const char* audioSensor[] = {"sensor1.wav", "sensor2.wav", "sensor3.wav", "sensor4.wav", "sensor5.wav"}; // Soitettavien äänitiedostojen nimet taulukosssa

int soundCount = 0;

void playSculkEffect(){ // Funktio äänitehosteiden soittamista varten
  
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

void sendDataOverRF(){ // Funktio tietojen lähetystä varten
  digitalWrite(Button_D2, HIGH);
  delay(50);
  digitalWrite(Button_D2, LOW);
};


void setup() {

  Serial.begin(9600);

  pinMode(Button_D2, OUTPUT);

  // Määritetään A0 syöttöpinniks, tän voi salee vaihtaa mut 6 ja 7 on "ongelmallisia" ehkä emt pitää kysyä
  DDRC &= ~(1 << DDC0);

  // Referenssijännitteen valinta -> otetaan käyttöön AVCC eli 5V referenssijännite
  ADMUX = (1 << REFS0);

  // Prescaler käyttöönotto ja määritys; 1,1,1 == 128
  ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

  if (!SD.begin(SD_CS)) {
    Serial.println("SD initialization failed!");
    return;
  }
  audio.speakerPin = 9; // Määritetään kajarin pinni
  audio.setVolume(5);   // 0 - 7
  audio.quality(1); // Muuttaa signaalikäsittelyä siten, että signaalin näytteistäminen tehdään 2x signaalin kaistaleveyden verran. Parantaa äänenlaatua, kuten nimi kertoo.

}

void loop() {

  ADCSRA |= (1 << ADSC); // Määrittää ADCSRA-rekisterin ADSC-bittiin arvo 1
  while (ADCSRA & (1 << ADSC)); 
  uint16_t soundValue = ADC; // Määrittä mitatun "samplen" soundValue-muuttujaan
  
  Serial.println(soundValue);

  if(soundValue > 200){ // Tarkistusfunktio äänirajan ylitykselle; jos raja ylittyy, ajetaan datan lähetys ja äänitehostefunktiot
    playSculkEffect();
    sendDataOverRF();
    delay(500); // Ettei dataa lähetetä liian monta kertaa samanaikaisesti
  }

  delay(100);

}
