/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

#include "SnowGlobe.h"

#include <Arduino.h>
#include <math.h>

using namespace Settings;

namespace
{
	float RandomFloat(float min, float max)
	{
		return min + random(10001) * (max - min) / 10000.0f;
	}

	// Moves the stored previous position so the flake has velocity (vx, vy) in px/s
	void SetVelocity(Flake& f, float vx, float vy)
	{
		f.prevX = f.x - vx * PHYSICS_DT;
		f.prevY = f.y - vy * PHYSICS_DT;
	}

	// One Verlet step with gravity (in g) and a linear drag of the liquid
	void Integrate(Flake& f, float gx, float gy, float drag)
	{
		const float vx = (f.x - f.prevX) / PHYSICS_DT;
		const float vy = (f.y - f.prevY) / PHYSICS_DT;
		const float ax = gx * GRAVITY - drag * vx;
		const float ay = gy * GRAVITY - drag * vy;
		f.prevX = f.x;
		f.prevY = f.y;
		f.x += vx * PHYSICS_DT + ax * PHYSICS_DT * PHYSICS_DT / 2;
		f.y += vy * PHYSICS_DT + ay * PHYSICS_DT * PHYSICS_DT / 2;
	}
}

void SnowGlobe::Begin()
{
	_pending = 0;
	Scatter();
}

void SnowGlobe::PlaceInside(Flake& f, int minRadius, int maxRadius)
{
	f.radius = (uint8_t)random(minRadius, maxRadius + 1);
	const float maxDistance = GLOBE_RADIUS - f.radius;
	do   // rejection sampling: uniform over the disc
	{
		f.x = RandomFloat(-maxDistance, maxDistance);
		f.y = RandomFloat(-maxDistance, maxDistance);
	} while (f.x * f.x + f.y * f.y >= maxDistance * maxDistance);
	f.x += GLOBE_CENTER_X;
	f.y += GLOBE_CENTER_Y;
	f.prevX = f.x;
	f.prevY = f.y;
}

void SnowGlobe::Scatter()
{
	for (Flake& f : _snow) PlaceInside(f, SNOW_MIN_RADIUS, SNOW_MAX_RADIUS);
	for (Flake& f : _glitter) PlaceInside(f, GLITTER_MIN_RADIUS, GLITTER_MAX_RADIUS);
}

void SnowGlobe::Stir()
{
	auto kick = [](Flake& f) {
		const float angle = RandomFloat(0, 2 * (float)M_PI);
		const float speed = RandomFloat(0.3f, 1.0f) * SHAKE_SPEED;
		SetVelocity(f, cosf(angle) * speed, sinf(angle) * speed);
	};
	for (Flake& f : _snow) kick(f);
	for (Flake& f : _glitter) kick(f);
}

void SnowGlobe::Update(float dt)
{
	_pending += dt;
	int steps = 0;
	while (_pending >= PHYSICS_DT && steps < MAX_STEPS_PER_FRAME)
	{
		Step();
		_pending -= PHYSICS_DT;
		steps++;
	}
	if (steps == MAX_STEPS_PER_FRAME) _pending = 0;   // too slow: drop time instead of piling it up
}

void SnowGlobe::Step()
{
	for (Flake& f : _snow) Integrate(f, _gx, _gy, DRAG);
	for (Flake& f : _snow) KeepInside(f);
	CollideSnow();

	for (Flake& f : _glitter)
	{
		Integrate(f, _gx * GLITTER_GRAVITY, _gy * GLITTER_GRAVITY, DRAG * GLITTER_DRAG);
		WrapAround(f);
	}
}

// Bounces a snow flake off the glass: reflect the position back inside and the velocity
// towards the wall, keeping WALL_BOUNCE of it and losing WALL_FRICTION of the sliding speed
void SnowGlobe::KeepInside(Flake& f)
{
	const float limit = GLOBE_RADIUS - f.radius;
	const float dx = f.x - GLOBE_CENTER_X, dy = f.y - GLOBE_CENTER_Y;
	const float distance = sqrtf(dx * dx + dy * dy);
	if (distance <= limit || distance == 0) return;

	const float nx = dx / distance, ny = dy / distance;
	float vx = f.x - f.prevX, vy = f.y - f.prevY;
	const float vn = vx * nx + vy * ny;   // speed towards the glass
	if (vn > 0)
	{
		const float tx = vx - vn * nx, ty = vy - vn * ny;   // speed along the glass
		vx = tx * (1 - WALL_FRICTION) - vn * WALL_BOUNCE * nx;
		vy = ty * (1 - WALL_FRICTION) - vn * WALL_BOUNCE * ny;
	}

	const float inside = limit - (distance - limit);
	f.x = GLOBE_CENTER_X + nx * inside;
	f.y = GLOBE_CENTER_Y + ny * inside;
	f.prevX = f.x - vx;
	f.prevY = f.y - vy;
}

// Overlapping flakes push each other apart a little every step. The soft push (instead of a
// hard collision) is what makes the snow settle into a pile that slowly flows when tilted.
void SnowGlobe::CollideSnow()
{
	for (int i = 0; i < SNOW_COUNT; i++)
	{
		Flake& a = _snow[i];
		for (int j = i + 1; j < SNOW_COUNT; j++)
		{
			Flake& b = _snow[j];
			const float minDistance = a.radius + b.radius;
			const float dx = b.x - a.x;
			if (fabsf(dx) > minDistance) continue;
			const float dy = b.y - a.y;
			if (fabsf(dy) > minDistance) continue;
			if (dx * dx + dy * dy > minDistance * minDistance) continue;

			a.x -= PUSH * dx; a.y -= PUSH * dy;
			b.x += PUSH * dx; b.y += PUSH * dy;

			// Lose a little speed on each contact: moves the previous position towards the current one
			a.prevX += (a.x - a.prevX) * COLLISION_DAMPING; a.prevY += (a.y - a.prevY) * COLLISION_DAMPING;
			b.prevX += (b.x - b.prevX) * COLLISION_DAMPING; b.prevY += (b.y - b.prevY) * COLLISION_DAMPING;
		}
	}
}

// Glitter that leaves the globe comes back in from the opposite side with the same velocity
void SnowGlobe::WrapAround(Flake& f)
{
	const float limit = GLOBE_RADIUS - f.radius;
	const float dx = f.x - GLOBE_CENTER_X, dy = f.y - GLOBE_CENTER_Y;
	const float distance = sqrtf(dx * dx + dy * dy);
	if (distance <= limit || distance == 0) return;

	// Opposite point, as far inside the glass as the flake had gone outside it
	// (a plain mirror would leave it outside and it would bounce back next step)
	const float scale = -fmaxf(limit - (distance - limit), 0.0f) / distance;
	const float vx = f.x - f.prevX, vy = f.y - f.prevY;
	f.x = GLOBE_CENTER_X + dx * scale;
	f.y = GLOBE_CENTER_Y + dy * scale;
	f.prevX = f.x - vx;
	f.prevY = f.y - vy;
}
