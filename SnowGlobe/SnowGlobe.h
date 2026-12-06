// Snow globe physics: Verlet particles inside a circle. No hardware or drawing code here,
// so the same file runs on the device and in the PC simulator.
#pragma once

#include <stdint.h>
#include "Config.h"

struct Flake
{
	float x, y;          // current position (px)
	float prevX, prevY;  // position one step ago: Verlet keeps the velocity implicitly
	uint8_t radius;
};

class SnowGlobe
{
public:
	void Begin();

	// Spreads all the flakes at random inside the globe, at rest
	void Scatter();

	// Throws every flake in a random direction, like shaking a real snow globe
	void Stir();

	// Gravity direction in screen axes, in g (x to the right, y down)
	void SetGravity(float gx, float gy) { _gx = gx; _gy = gy; }

	// Advances the simulation by dt seconds, in fixed steps of Settings::PHYSICS_DT
	void Update(float dt);

	const Flake* Snow() const { return _snow; }
	const Flake* Glitter() const { return _glitter; }
	int SnowCount() const { return Settings::SNOW_COUNT; }
	int GlitterCount() const { return Settings::GLITTER_COUNT; }

private:
	void Step();
	void PlaceInside(Flake& f, int minRadius, int maxRadius);
	void CollideSnow();
	void KeepInside(Flake& f);
	void WrapAround(Flake& f);

	Flake _snow[Settings::SNOW_COUNT];
	Flake _glitter[Settings::GLITTER_COUNT];
	float _gx = 0, _gy = 1;
	float _pending = 0;   // time not yet simulated
};
