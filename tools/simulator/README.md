# Simulator

Runs the real `SnowGlobe` sketch on a PC and records the screen, to generate the images of the README.

## Build and run

Needs CMake and a C++17 compiler (Visual Studio, GCC or Clang). From the repository root:

```bash
bash tools/simulator/make_images.sh
```

or by hand:

```bash
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
tools/simulator/build/Release/snow_sim docs/images      # tools/simulator/build/snow_sim with GCC/Clang
magick docs/images/demo.gif -layers Optimize docs/images/demo.gif   # optional, shrinks the GIF
```

It writes:

| File | Content |
|---|---|
| `demo.gif` | 11 seconds: settled snow, tilt left and right, shake, inside a drawn M5Stack Core2 body |
| `states.png` | Settled, tilted and stirred snow, side by side |

The PNG files are written uncompressed; `make_images.sh` recompresses them with ImageMagick if it is installed.

## How it works

- `main.cpp` includes `SnowGlobe.ino` and `SnowGlobe.cpp` is compiled as it is.
- `fake/M5Unified.h` implements only what the sketch uses: a 320x240 RGB565 display, `M5Canvas` with `pushImage` and circles, the accelerometer and button A.
- `fake/Arduino.h` gives a simulated `millis()` and a seeded `random()`, so every run produces the same frames.
- The script in `main()` turns the gravity vector read by the fake IMU from straight down to the left, to the right and back, then reads 3.2 g for one frame to simulate a shake.
- The background has thousands of colours, so the GIF palette is reduced to 255 colours with median cut.
- `GifWriter.h` is a tiny GIF encoder (from [ESP32_Faces](https://github.com/luisllamasbinaburo/ESP32_Faces)), with a transparent colour for the background around the device.
