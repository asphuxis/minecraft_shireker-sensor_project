#include <SD.h>
#include <SPI.h>
#include <TMRpcm.h>

#define SD_CS 4
#define Button_D2 2

const int sampleWindow = 50;
int const AMP_PIN = A0;
unsigned int sample;

TMRpcm audio;

//FILE NAMES ON SDCARD TO BE PLAYED
const char* audioSensor[] = {"sensor1.wav", "sensor2.wav", "sensor3.wav", "sensor4.wav", "sensor5.wav"};
const char* audioStop[]   = {"stop1.wav", "stop2.wav", "stop3.wav", "stop4.wav", "stop5.wav"};

const int numSensor = sizeof(audioSensor) / sizeof(audioSensor[0]);
const int numStop   = sizeof(audioStop) / sizeof(audioStop[0]);

int lastSensorIndex = -1;
int lastStopIndex   = -1;

bool playingSensorSound = false;
unsigned long cooldownUntil = 0;
const unsigned long retriggerCooldownMs = 2000; // Prevents speaker output from re-triggering mic

// Random sound helper function for playing random sounds (s for sensor, x for stop sounds)
void playRandomSound(char type) {
  const char** files = nullptr;
  int numFiles = 0;
  int* lastIdx = nullptr;

  if (type == 's') {
    files = audioSensor;
    numFiles = numSensor;
    lastIdx = &lastSensorIndex;
  } else if (type == 'x') {
    files = audioStop;
    numFiles = numStop;
    lastIdx = &lastStopIndex;
  } else {
    return;
  }

  if (numFiles <= 0) return;

  int i = 0;
  if (numFiles == 1) {
    i = 0;
  } else {
    do {
      i = random(numFiles);
    } while (i == *lastIdx);
  }
  *lastIdx = i;

  Serial.print("Playing ");
  Serial.println(files[i]);
  audio.play((char*)files[i]);
}

void setup() {

  Serial.begin(9600);

  //SOUND SENSOR SETUP
  pinMode(Button_D2, INPUT_PULLUP);
  pinMode(A0, INPUT);

  //SD CARD AND SPEAKER SETUP
  randomSeed(analogRead(A1)); // Seed RNG using an unconnected analog pin
  audio.speakerPin = 9;

  if (!SD.begin(SD_CS)) {
    Serial.println("SD initialization failed!");
    return;
  }

  audio.setVolume(5);   // 0 to 7
  audio.quality(1);
}

void loop() {
  unsigned long startMillis = millis();
  unsigned int peakToPeak = 0;

  unsigned int signalMax = 0;
  unsigned int signalMin = 1024;

  while (millis() - startMillis < sampleWindow) {
    sample = analogRead(AMP_PIN);
    if (sample < 1024) {
      if (sample > signalMax) {
        signalMax = sample;
      } else if (sample < signalMin) {
        signalMin = sample;
      }
    }
  }

  peakToPeak = signalMax - signalMin;
  Serial.println(peakToPeak);

  unsigned long now = millis();

  if (playingSensorSound && !audio.isPlaying()) {
    playingSensorSound = false;
    playRandomSound('x');
    cooldownUntil = now + retriggerCooldownMs;
    return;
  }

  if (!playingSensorSound && !audio.isPlaying() && now >= cooldownUntil) {
    if (peakToPeak > 200) {
      Serial.print("Starting sensor sound at peakToPeak = ");
      Serial.println(peakToPeak);
      playRandomSound('s');
      playingSensorSound = true;
    }
  }
}