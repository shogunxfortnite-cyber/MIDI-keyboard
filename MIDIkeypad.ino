#include <Arduino.h>
#include "USB.h"
#include "USBMIDI.h"

USBMIDI MIDI;

const int touchPins[] = {1, 2, 3, 4, 5, 6, 7};
const int switchPins[] = {44, 43, 13}; // SW1, SW2, SW3

// C major scale: C, D, E, F, G, A, B
const int scaleNotes[] = {0, 2, 4, 5, 7, 9, 11};

bool touchOn[7] = {};
bool switchOn[3] = {};

int octave = 0;              // 0 = C3–B3; 12 = C4–B4
int lastA;
int volume = 64;

bool sw1LastReading = HIGH;
bool sw1StableState = HIGH;
unsigned long sw1ChangedAt = 0;
const unsigned long debounceMs = 30;

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < 3; i++) {
    pinMode(switchPins[i], INPUT_PULLUP);
  }

  pinMode(8, INPUT_PULLUP);
  pinMode(9, INPUT_PULLUP);
  lastA = digitalRead(8);

  MIDI.begin();
  USB.begin();
}

void loop() {
  // SW1 toggles the touch-pad octave (button connects GPIO44 to GND).
  bool sw1Reading = digitalRead(switchPins[0]);
  if (sw1Reading != sw1LastReading) {
    sw1ChangedAt = millis();
    sw1LastReading = sw1Reading;
  }

  if ((millis() - sw1ChangedAt) > debounceMs &&
      sw1Reading != sw1StableState) {
    sw1StableState = sw1Reading;
    if (sw1StableState == LOW) {
      octave = (octave == 0) ? 12 : 0;
    }
  }

  // Touch pads play the C major scale in the selected octave.
  for (int i = 0; i < 7; i++) {
    bool touched = touchRead(touchPins[i]) > 50000;
    int note = 48 + octave + scaleNotes[i]; // C3 is MIDI note 48

    if (touched != touchOn[i]) {
      if (touched) MIDI.noteOn(note, 100, 1);
      else         MIDI.noteOff(note, 0, 1);
      touchOn[i] = touched;
    }
  }

  // SW2 = hi-hat (MIDI note 42); SW3 = snare (MIDI note 38).
  const int drumNotes[] = {0, 42, 38};

  for (int i = 1; i < 3; i++) {
    bool pressed = digitalRead(switchPins[i]) == LOW;
    if (pressed != switchOn[i]) {
      if (pressed) MIDI.noteOn(drumNotes[i], 110, 1);
      else         MIDI.noteOff(drumNotes[i], 0, 1);
      switchOn[i] = pressed;
    }
  }

  // EC11 rotation controls MIDI volume (CC 7).
  int a = digitalRead(8);
  int b = digitalRead(9);

  if (a != lastA) {
    volume += (a == b) ? 2 : -2;
    volume = constrain(volume, 0, 127);
    MIDI.controlChange(7, volume, 1);
    lastA = a;
  }

  delay(2);
}