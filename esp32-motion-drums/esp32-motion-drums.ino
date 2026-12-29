// ESP32 motion drums: tap the board on its left or right side to play a drum over Bluetooth MIDI.
// Tilting the board picks which pair of drums the two sides play.
//
// Wiring (MPU-6050 -> ESP32): VCC -> 3V3, GND -> GND, SDA -> GPIO 21, SCL -> GPIO 22
// Wiring guide: https://randomnerdtutorials.com/esp32-mpu-6050-accelerometer-gyroscope-arduino/
//
// The sensor is read directly over I2C. The Adafruit library was tried first and was too slow:
// about a second passed between a tap and its MIDI note.
// The fast reading code is based on the public domain MPU-6050 example by Arduino user JohnChi,
// found through https://forums.adafruit.com/viewtopic.php?t=180809
//
// Bluetooth MIDI library: https://github.com/max22-/ESP32-BLE-MIDI

#include <Wire.h>
#include <BLEMidi.h>

const char DEVICE_NAME[] = "ESP Drums F";  // the name other Bluetooth devices see
const int MIDI_CHANNEL = 9;                // counted from 0, so this is channel 10, the usual drum channel

// ---- Sounds ----
// One column per tilt zone: facing down, flat, facing up, straight up.
// "Straight up" is a very small zone, so it repeats the sounds of "facing up".
// Note numbers: https://usermanuals.finalemusic.com/SongWriter2012Win/Content/PercussionMaps.htm
const int LEFT_TAP[]  = {56, 36, 54, 54};  // cowbell,      kick,  tambourine,  tambourine
const int RIGHT_TAP[] = {44, 38, 46, 46};  // pedal hi-hat, snare, open hi-hat, open hi-hat
const int ZONE_COUNT = sizeof(LEFT_TAP) / sizeof(LEFT_TAP[0]);

// ---- Sensitivity ----
// Readings go from -32768 to 32767. At the sensor's default range, 16384 is 1 g.
const int MIN_CHANGE = 6000;   // a tap has to change the reading by at least this much...
const int MAX_CHANGE = 32767;  // ...but by less than this, or the kickback plays the other side too
const int MIN_FORCE = 15000;   // and the reading itself has to be past this
const int MAX_FORCE = 32767;   // the reading that plays at full velocity
const int MIN_VELOCITY = 40;
const int MAX_VELOCITY = 127;

const int NOTE_LENGTH_MS = 2;
const int PAUSE_AFTER_NOTE_MS = 20;  // ignores the shaking right after a tap

// ---- Tilt ----
const int TILT_RANGE = 18000;  // a little over 1 g
const int HISTORY_SIZE = 10;   // tilt is averaged over this many readings

const int MPU_ADDRESS = 0x68;
const int REG_POWER = 0x6B;
const int REG_ACCEL_X = 0x3B;  // X and Y follow each other from here, two bytes each

int16_t accelX, accelY, previousX;
int zoneHistory[HISTORY_SIZE];

void setup() {
  Wire.begin();
  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(REG_POWER);
  Wire.write(0);  // wakes up the sensor
  Wire.endTransmission(true);

  BLEMidiServer.begin(DEVICE_NAME);
}

void loop() {
  readSensor();
  int zone = currentZone();

  int change = abs(accelX - previousX);
  if (change > MIN_CHANGE && change < MAX_CHANGE) {
    if (accelX > MIN_FORCE) {
      playDrum(LEFT_TAP[zone], velocityFor(accelX));   // tapped on the left, pushed to the right
    } else if (accelX < -MIN_FORCE) {
      playDrum(RIGHT_TAP[zone], velocityFor(accelX));  // tapped on the right, pushed to the left
    }
  }
  previousX = accelX;
}

void readSensor() {
  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(REG_ACCEL_X);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDRESS, 4);
  accelX = readInt16();
  accelY = readInt16();
}

int16_t readInt16() {
  int high = Wire.read();
  return (high << 8) | Wire.read();
}

// A hard tap makes the tilt reading jump for a moment even though the board hasn't turned,
// so the zone is the average of the last few readings.
int currentZone() {
  int sum = 0;
  for (int i = 0; i < HISTORY_SIZE - 1; i++) {
    zoneHistory[i] = zoneHistory[i + 1];
    sum += zoneHistory[i];
  }
  zoneHistory[HISTORY_SIZE - 1] = map(accelY, -TILT_RANGE, TILT_RANGE, 0, ZONE_COUNT - 1);
  sum += zoneHistory[HISTORY_SIZE - 1];

  int average = (int)((float)sum / HISTORY_SIZE + 0.5);
  return constrain(average, 0, ZONE_COUNT - 1);
}

int velocityFor(int force) {
  return map(abs(force), MIN_FORCE, MAX_FORCE, MIN_VELOCITY, MAX_VELOCITY);
}

void playDrum(int note, int velocity) {
  if (!BLEMidiServer.isConnected()) return;
  BLEMidiServer.noteOn(MIDI_CHANNEL, note, velocity);
  delay(NOTE_LENGTH_MS);
  BLEMidiServer.noteOff(MIDI_CHANNEL, note, velocity);
  delay(PAUSE_AFTER_NOTE_MS);
}
