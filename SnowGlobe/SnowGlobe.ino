/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

// Digital snow globe for the M5Stack Core2: tilt it and the snow slides inside the glass,
// shake it to stir the snow, button A to scatter it again.

#include <M5Unified.h>
#include <math.h>
#include "Config.h"
#include "SnowGlobe.h"
#include "background.h"

M5Canvas canvas(&M5.Display);
SnowGlobe globe;

uint32_t lastMillis = 0;
uint32_t lastShakeMillis = 0;

// Reads the accelerometer: sets the gravity in the globe and returns true on a strong shake
bool ReadImu()
{
	float ax, ay, az;
	if (!M5.Imu.getAccel(&ax, &ay, &az)) return false;

	float gx = Settings::TILT_SIGN_X * ax;
	float gy = Settings::TILT_SIGN_Y * ay;
	const float g = sqrtf(gx * gx + gy * gy);
	if (g > 1) { gx /= g; gy /= g; }   // a jolt should not slam the snow against the glass
	globe.SetGravity(gx, gy);

	return sqrtf(ax * ax + ay * ay + az * az) > Settings::SHAKE_THRESHOLD_G;
}

void DrawGlobe()
{
	canvas.pushImage(0, 0, BACKGROUND_WIDTH, BACKGROUND_HEIGHT, BACKGROUND);

	// Glass rim
	const int cx = (int)Settings::GLOBE_CENTER_X, cy = (int)Settings::GLOBE_CENTER_Y, r = (int)Settings::GLOBE_RADIUS;
	canvas.drawCircle(cx, cy, r + 1, TFT_WHITE);
	canvas.drawCircle(cx, cy, r + 2, TFT_WHITE);

	// Glitter behind, snow in front
	for (int i = 0; i < globe.GlitterCount(); i++)
	{
		const Flake& f = globe.Glitter()[i];
		canvas.fillCircle((int)roundf(f.x), (int)roundf(f.y), f.radius, Settings::GLITTER_COLOR);
	}
	for (int i = 0; i < globe.SnowCount(); i++)
	{
		const Flake& f = globe.Snow()[i];
		canvas.fillCircle((int)roundf(f.x), (int)roundf(f.y), f.radius, Settings::SNOW_COLOR);
	}
}

void setup()
{
	auto m5Config = M5.config();
	M5.begin(m5Config);

	// Landscape: the background image is 320x240
	if (M5.Display.width() < M5.Display.height()) M5.Display.setRotation(1);
	M5.Display.fillScreen(TFT_BLACK);

	canvas.setColorDepth(16);
	canvas.setSwapBytes(true);   // BACKGROUND holds native RGB565 values
	canvas.setPsram(true);       // 150 KB: PSRAM if the board has it
	canvas.createSprite(BACKGROUND_WIDTH, BACKGROUND_HEIGHT);

	randomSeed(esp_random());
	globe.Begin();
	lastMillis = millis();
}

void loop()
{
	M5.update();

	const uint32_t now = millis();
	const float dt = (now - lastMillis) / 1000.0f;
	lastMillis = now;

	if (M5.BtnA.wasPressed()) globe.Scatter();

	if (ReadImu() && now - lastShakeMillis > Settings::SHAKE_COOLDOWN_MS)
	{
		globe.Stir();
		lastShakeMillis = now;
	}

	globe.Update(dt);

	DrawGlobe();
	canvas.pushSprite((M5.Display.width() - canvas.width()) / 2, (M5.Display.height() - canvas.height()) / 2);
}
