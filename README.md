# Arduino Music Box

A hand-made, password-locked wooden gift box. Turn the knob in the right sequence: the box beeps, a servo slides the bolt open, music starts and an LED strip inside plays a light show synced to the track. Turn the knob again to close it.

The outside is hand-painted as a "soft space" scene: nebulae, two galaxies, star dust and a glow-in-the-dark `<3` on the lid.

## Videos

[![Short 1](https://img.youtube.com/vi/daiFCfFxzWE/hqdefault.jpg)](https://www.youtube.com/shorts/daiFCfFxzWE)
[![Short 2](https://img.youtube.com/vi/Ld1Rpt46ORY/hqdefault.jpg)](https://www.youtube.com/shorts/Ld1Rpt46ORY)

## The board

| Top | Bottom |
|---|---|
| ![Board top](docs/board-top.jpg) | ![Board bottom](docs/board-bottom.jpg) |

## Stack

**Hardware**

| Part | Role | Pin |
|---|---|---|
| Arduino Nano (CH340/FTDI clone) | brain | — |
| KY-040 rotary encoder | password input | CLK D3, DT D2, SW D5 |
| MG90S servo + pushrod | sliding bolt (lock) | D4 |
| DFPlayer Mini + microSD | MP3 playback | RX D11, TX D10 (via 1 kΩ), BUSY D12 |
| 8 Ω 1 W speaker | sound | DFPlayer SPK1/SPK2 |
| LC filter (100 µH + 1000 µF + 100 nF) | clean power for the player | — |
| WS2812B strip, 36 LEDs | light show | D6 |
| Active buzzer | password feedback | D7 |
| 6×AA → toggle switch → LM2596 (5.0 V) | power | — |
| Perfboard, hot glue, epoxy | assembly | — |

**Software**

- Arduino (C++): `FastLED`, `DFRobotDFPlayerMini`, `SoftwareSerial`, `EEPROM`
- Python 3: `librosa`, `numpy` (generating the light shows)

## How it works

- **Password.** The code is a sequence of left/right knob turns (5 detents each), set in `Password.cpp`. Every correct step gives a short beep, a wrong one gives three beeps and resets, and success gives one long beep.
- **Lock.** The servo is driven with software pulses (`Lock::drive`). The open/closed state is saved in EEPROM, so the box remembers it after the batteries are swapped.
- **Music.** On opening, the DFPlayer plays the next track (5 tracks in rotation, last one also kept in EEPROM).
- **Light show.** `analyze.py` runs each MP3 through librosa (beats, bass, notes, sections) and writes a `trackN.h` header with a compact event list in PROGMEM (3 bytes per event: delay, effect, parameter). The LEDs start when the DFPlayer BUSY pin reports the sound actually playing, so light and music stay in sync. Each track has its own colour palette, with a second, shifted palette for alternate sections.
- **Closing.** Turn the knob left: the music and lights stop and the bolt closes.

## Project layout

```
0001–0005.mp3      tracks (copy to the microSD card, FAT32, in this order)
analyze.py         MP3 → light-show header generator
gen.bat            regenerates all five track headers
main/
  main.ino         main loop: password → lock → music + lights
  Password.*       encoder password and buzzer feedback
  Lock.*           servo bolt + EEPROM state
  Player.*         DFPlayer wrapper (+ BUSY pin)
  Led.*            FastLED strip (36 LEDs, current limited)
  LightShow.*      plays track events on the strip
  Tracks.* track*.h generated light-show data
  Encoder.*        KY-040 reading
  EepromMap.h      EEPROM addresses
```

## Build

1. Install the libraries `FastLED` and `DFRobotDFPlayerMini`, open `main/main.ino`, choose Arduino Nano and upload.
2. Copy `0001.mp3` … `0005.mp3` to a FAT32 microSD card and put it in the DFPlayer.
3. To use your own music, replace the MP3s, set section times in `gen.bat` and run it (`pip install librosa numpy`), then copy the new `track*.h` into `main/`.

## How the box was painted

1. **Prep.** Light sanding, then two coats of gesso.
2. **Base.** Black acrylic over the whole box.
3. **Nebulae.** A white underlayer first (colours disappear on pure black), then violet, blue and a little pink dabbed on with a torn, damp sponge and blended with a clean damp sponge. Patchy spots were softened with a thin lilac veil (violet + white).
4. **Galaxies.** A spiral galaxy on one wall and an edge-on galaxy on another. Black veils between the arms give them depth.
5. **Stars.** Star dust was flicked from a toothbrush over the dark areas (galaxies covered with paper). Small stars were dotted with the tip of a brush, bigger ones with the back end of the brush handle, using thick white paint.
6. **Lid.** A `<3` made of dots, placed with a pricked paper stencil.
7. **Glow.** 2–3 coats of glow-in-the-dark paint on the heart and the biggest stars.
8. **Varnish.** Water-based acrylic varnish, each wall laid flat while coating. The first varnish was satin, and on black paint over rough wood its matting agent left a white haze. A final coat of clear **gloss** water-based varnish (Oskar Aqua Lac, incolor) cleared it up.

## Lessons learned

- **DFPlayer hang.** The library's ACK mode could freeze the Nano after a few open/close cycles. Fixed with `begin(serial, false)`.
- **Satin varnish on black.** Use gloss for every coat, or keep satin to one thin final coat. The haze builds up with each layer.
- **Hot glue near switches.** Keep it away from toggle switches: glue that gets into the mechanism can jam it or leave it dead.
