# ESP32 motion drums

A tiny wireless drum you play by tapping it. An accelerometer feels the taps, and an ESP32 sends them as MIDI notes over Bluetooth.

[Watch it being played](https://youtube.com/shorts/2VDLU7kPZmI)

![An ESP32 board with an MPU-6050 accelerometer attached, held in front of a BeatBuddy pedal and a WIDI Jack](images/drummer.jpg)

## How to play it

Tap the left or right side of the board. How you tilt it picks the sounds:

| Position | Left tap | Right tap |
| --- | --- | --- |
| Facing down | Cowbell (56) | Pedal hi-hat (44) |
| Flat | Kick (36) | Snare (38) |
| Facing up | Tambourine (54) | Open hi-hat (46) |

Harder taps play louder. The numbers are MIDI notes, sent on channel 10.

## Parts

- An ESP32 board. The one in the picture is a Mini32.
- An MPU-6050 accelerometer
- Something that makes drum sounds from Bluetooth MIDI. In the video, a CME WIDI Jack receives the notes and passes them to a BeatBuddy pedal.

The board makes no sound of its own.

## Wiring

| MPU-6050 | ESP32 |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

This follows the [Random Nerd Tutorials guide](https://randomnerdtutorials.com/esp32-mpu-6050-accelerometer-gyroscope-arduino/).

## Install

1. In the Arduino IDE, install the **esp32** boards by Espressif. This was built with version 2.0.4; version 3 hasn't been tried.
2. Install the **ESP32-BLE-MIDI** library (0.3.1) and the **NimBLE-Arduino** library it needs (1.4.1).
3. Open `esp32-motion-drums/esp32-motion-drums.ino`, choose your ESP32 board and port, and upload.
4. Turn on your Bluetooth MIDI receiver. The WIDI Jack connects by itself. On other devices, look for "ESP Drums F".

## Make it yours

The settings are at the top of the sketch:

- **Sounds:** `LEFT_TAP` and `RIGHT_TAP`
- **Taps are missed:** lower `MIN_FORCE` or `MIN_CHANGE`
- **It plays when you didn't tap:** raise them
- **One tap plays twice:** raise `PAUSE_AFTER_NOTE_MS`

## How it works

- **Taps:** the sketch watches the sideways (x) reading. A tap is a sudden, strong change. Tapping the left side pushes the board right, and the other way around.
- **Kickback:** a hard tap swings the reading back the other way, which could play the other drum too. Very large jumps are ignored, and so are the 20 ms after each note.
- **Tilt:** gravity shows up in the y reading, which is split into zones. A tap also shakes that reading, so the zone is an average of the last 10.
- **Speed:** the sensor is read directly. The first version used the Adafruit library, and notes came about a second late.

## Credits

- [ESP32-BLE-MIDI](https://github.com/max22-/ESP32-BLE-MIDI) by Maxime André
- The sensor reading code is based on JohnChi's public domain MPU-6050 example, found on the [Adafruit forum](https://forums.adafruit.com/viewtopic.php?t=180809)

## License

[MIT](LICENSE)
