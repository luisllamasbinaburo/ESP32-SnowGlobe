// Tunable settings for the snow globe
#pragma once
#include <stdint.h>

namespace Settings
{
	// Globe: must match the glass drawn in background.h (320x240 image)
	constexpr float GLOBE_CENTER_X = 160;
	constexpr float GLOBE_CENTER_Y = 120;
	constexpr float GLOBE_RADIUS = 100;

	// Snow: big flakes that collide with each other and pile up at the bottom of the globe
	constexpr int SNOW_COUNT = 120;
	constexpr int SNOW_MIN_RADIUS = 2;
	constexpr int SNOW_MAX_RADIUS = 4;

	// Glitter: small flakes that sink slowly and come back in at the top, so it keeps snowing
	constexpr int GLITTER_COUNT = 200;
	constexpr int GLITTER_MIN_RADIUS = 1;
	constexpr int GLITTER_MAX_RADIUS = 2;

	// Physics
	constexpr float GRAVITY = 500;          // px/s^2 for 1 g on the accelerometer
	constexpr float DRAG = 0.5f;            // 1/s, the liquid slows the snow down
	constexpr float GLITTER_GRAVITY = 0.5f; // glitter feels this fraction of gravity...
	constexpr float GLITTER_DRAG = 4.0f;    // ...and this multiple of the drag
	constexpr float WALL_BOUNCE = 0.4f;     // fraction of the speed towards the glass kept after a hit
	constexpr float WALL_FRICTION = 0.1f;   // fraction of the speed along the glass lost on a hit
	constexpr float PUSH = 0.025f;          // how hard two overlapping flakes push each other apart
	constexpr float COLLISION_DAMPING = 0.01f;
	constexpr float PHYSICS_DT = 0.02f;     // fixed time step (s): same behaviour at any frame rate
	constexpr int MAX_STEPS_PER_FRAME = 4;

	// Shake: a jolt above this many g stirs the snow
	constexpr float SHAKE_THRESHOLD_G = 2.5f;
	constexpr float SHAKE_SPEED = 350;      // px/s, top speed given to each flake by a shake
	constexpr uint32_t SHAKE_COOLDOWN_MS = 300;

	// Accelerometer axes -> screen axes (landscape, M5Stack Core2). Flip a sign if the
	// snow falls the wrong way on another board.
	constexpr float TILT_SIGN_X = -1;
	constexpr float TILT_SIGN_Y = 1;

	// Colours (RGB565)
	constexpr uint16_t SNOW_COLOR = 0xFFFF;
	constexpr uint16_t GLITTER_COLOR = 0xE73F;
}
