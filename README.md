# ESP32-SnowGlobe

A digital snow globe for the M5Stack Core2: tilt it and the snow slides inside the glass, shake it and it snows again.

<p align="center">
  <img src="docs/images/demo.gif" alt="Snow globe on an M5Stack Core2: the snow lies at the bottom of the glass, slides to the left and to the right as the device tilts, and flies everywhere after a shake" width="364">
</p>

<p align="center">
  <img alt="Platform: ESP32" src="https://img.shields.io/badge/platform-ESP32-E7352C">
  <img alt="Device: M5Stack Core2" src="https://img.shields.io/badge/device-M5Stack%20Core2-2C2C30">
  <img alt="Framework: Arduino" src="https://img.shields.io/badge/framework-Arduino-00979D">
  <img alt="License: AGPL-3.0" src="https://img.shields.io/badge/license-AGPL--3.0-blue">
</p>

A Christmas snow globe that lives on the screen. The accelerometer says where "down" is, so the snow behaves as if the glass were real: it falls slowly through the liquid, piles up at the bottom, flows around the glass when you turn the device and flies everywhere when you shake it. Behind it, a fine glitter keeps falling all the time.

It is a small particle simulation: 120 snow flakes that collide with each other and with the glass, and 200 glitter flakes that drift through the scene.

## Features

- Gravity from the IMU: the snow always falls towards the real floor.
- Snow flakes that push each other apart, so they settle into a pile that flows when tilted.
- Bounces off the glass, with a little energy lost on each hit.
- Shake to stir the snow; button A to scatter it again.
- Glitter that sinks slowly and comes back in at the top, so it never stops snowing.
- Fixed physics time step: the globe behaves the same at any frame rate.
- A PC simulator that runs the same code and generates the images of this README.

<p align="center">
  <img src="docs/images/states.png" alt="Three screens of the globe: the snow settled at the bottom, the snow piled against the left side of the glass with the device tilted, and the snow flying around just after a shake" width="840">
</p>

## How it works

**Verlet particles.** Each flake stores its current position and the position one step ago, and the velocity is the difference between the two. Every step the flake moves by that velocity plus `a·dt²/2`, where the acceleration is the gravity read from the IMU minus a drag proportional to the speed (the liquid in the globe). With Verlet, collisions only have to move positions: the velocity follows on its own.

**The glass.** A flake that ends up outside the circle is put back inside, as far as it had gone out. Its velocity is split into the part towards the glass and the part along it: the first is reversed and keeps 40% (`WALL_BOUNCE`), the second loses 10% (`WALL_FRICTION`). That is why the snow slides down the glass instead of sticking to it.

**The pile.** Two snow flakes that overlap push each other apart by a small fraction of the distance between them, and lose a little speed. It is a soft spring instead of a hard collision, so after a few steps the flakes rest on each other and the pile behaves like loose snow: it holds its shape, but flows when the device is tilted. Checking every pair is 7,140 checks per step, cheap enough for the ESP32 with a quick bounding-box rejection first.

**The glitter.** The small flakes feel half the gravity and four times the drag, so they sink slowly. They do not collide; when one leaves the globe it comes back in from the opposite side with the same velocity, so there is always something falling.

**Shaking.** When the accelerometer reads more than 2.5 g, every flake gets a random velocity of up to 350 px/s. During the shake the gravity used for the snow is limited to 1 g, so the jolt stirs the snow instead of slamming it against the glass.

**Time.** The physics runs in fixed steps of 20 ms, as many per frame as the elapsed time needs (up to 4). The behaviour does not depend on how long a frame takes to draw.

The physics (`SnowGlobe`) has no drawing and no hardware code, which is what lets the simulator run it on a PC.

## Hardware

| Device | Status | Notes |
|---|---|---|
| M5Stack Core2 | 🟡 compiles, not tested on hardware | Main target, 320x240 |
| M5Stack CoreS3 | 🟡 compiles, not tested on hardware | 320x240. Different IMU: the axes may not match, see `TILT_SIGN_X` / `TILT_SIGN_Y` |
| Boards without IMU (Cardputer...) | ❌ | The snow needs the accelerometer |

It uses [M5Unified](https://github.com/m5stack/M5Unified), so the board is detected at run time. The background image is 320x240; on a larger screen it is centred.

## Controls

| Input | Action |
|---|---|
| Tilt | The snow falls towards the floor |
| Shake | Stir the snow |
| Button A (left touch button) | Scatter the snow all over the globe again |

## Getting started (Arduino IDE)

1. **ESP32 core.** In *File → Preferences → Additional boards manager URLs* add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`,
   then install **esp32** by Espressif Systems from *Tools → Board → Boards Manager*. Built with version 4.0.0.
2. **Libraries.** From *Sketch → Include Library → Manage Libraries*, install:
   - **M5Unified** by M5Stack, 0.3.1 or later
   - **M5GFX** by M5Stack, 0.3.1 or later (normally installed with M5Unified)
3. **Board.** *Tools → Board → esp32 → M5Core2* (or `M5CoreS3`).
4. Open `SnowGlobe/SnowGlobe.ino`, select the port and upload.

With `arduino-cli`:

```bash
arduino-cli compile -b esp32:esp32:m5stack_core2 SnowGlobe
arduino-cli upload  -b esp32:esp32:m5stack_core2 -p <PORT> SnowGlobe
```

## Configuration

In `SnowGlobe/Config.h`:

| Constant | Default | Meaning |
|---|---|---|
| `SNOW_COUNT` | `120` | Snow flakes. The collision check grows with the square of this number |
| `SNOW_MIN_RADIUS`, `SNOW_MAX_RADIUS` | `2`, `4` | Snow flake size, in pixels |
| `GLITTER_COUNT` | `200` | Glitter flakes |
| `GLITTER_MIN_RADIUS`, `GLITTER_MAX_RADIUS` | `1`, `2` | Glitter size, in pixels |
| `GRAVITY` | `500` | Acceleration for 1 g, in px/s² |
| `DRAG` | `0.5` | Drag of the liquid, in 1/s |
| `GLITTER_GRAVITY`, `GLITTER_DRAG` | `0.5`, `4` | Gravity and drag of the glitter, relative to the snow |
| `WALL_BOUNCE` | `0.4` | Fraction of the speed towards the glass kept after a hit |
| `WALL_FRICTION` | `0.1` | Fraction of the speed along the glass lost on a hit |
| `PUSH` | `0.025` | How hard two overlapping flakes push each other apart |
| `COLLISION_DAMPING` | `0.01` | Speed lost on each contact between flakes |
| `PHYSICS_DT` | `0.02` | Physics time step, in seconds |
| `SHAKE_THRESHOLD_G` | `2.5` | Acceleration that counts as a shake |
| `SHAKE_SPEED` | `350` | Top speed a shake gives to a flake, in px/s |
| `TILT_SIGN_X`, `TILT_SIGN_Y` | `-1`, `1` | Accelerometer to screen axes. Flip one if the snow falls the wrong way |
| `GLOBE_CENTER_X`, `GLOBE_CENTER_Y`, `GLOBE_RADIUS` | `160`, `120`, `100` | Position of the glass in the background image |

### Changing the background

The background is `tools/assets/background.png` (320x240), converted to `SnowGlobe/background.h` with:

```bash
python tools/assets/make_background.py
```

It needs ImageMagick (`magick`) and no Python packages. If the glass is somewhere else in your image, change `GLOBE_CENTER_X`, `GLOBE_CENTER_Y` and `GLOBE_RADIUS`.

## Simulator

`tools/simulator` compiles the real sketch for the PC against a minimal fake of M5Unified. A script tilts and shakes the virtual device, and the screen is recorded to GIF. To regenerate `docs/images` (needs CMake, a C++17 compiler and, optionally, ImageMagick to shrink the GIF):

```bash
bash tools/simulator/make_images.sh
```

See [tools/simulator/README.md](tools/simulator/README.md) for details.

## Project structure

```
SnowGlobe/
├── SnowGlobe.ino   setup() and loop(): IMU, shake detection, button, drawing
├── Config.h        globe, physics and control settings
├── SnowGlobe.*     physics: Verlet flakes, glass, collisions, glitter
└── background.h    320x240 background image (generated)
tools/assets/       background image and its converter
tools/simulator/    PC simulator that generates the README images
docs/images/        README images
```

## License

[GNU Affero General Public License v3.0](LICENSE).

Made by [Luis Llamas](https://www.luisllamas.es).
