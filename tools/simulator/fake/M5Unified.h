// Just enough of M5Unified / M5GFX to run the sketch on a PC.
// The display is an RGB565 framebuffer the size of an M5Stack Core2 screen (320x240).
#pragma once

#include "Arduino.h"
#include <algorithm>
#include <vector>

enum : uint16_t { TFT_BLACK = 0x0000, TFT_WHITE = 0xFFFF };

class SimGfx
{
public:
	std::vector<uint16_t> px;

	int32_t width() const { return _w; }
	int32_t height() const { return _h; }

	void drawPixel(int32_t x, int32_t y, uint16_t c)
	{
		if (x >= 0 && y >= 0 && x < _w && y < _h) px[y * _w + x] = c;
	}
	uint16_t readPixel(int32_t x, int32_t y) const { return (x >= 0 && y >= 0 && x < _w && y < _h) ? px[y * _w + x] : 0; }

	void fillScreen(uint16_t c) { std::fill(px.begin(), px.end(), c); }
	void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c)
	{
		for (int32_t j = y; j < y + h; j++) drawPixel(x, j, c);
	}

	// Circles: same midpoint algorithm as Adafruit GFX / TFT_eSPI
	void drawCircle(int32_t x0, int32_t y0, int32_t r, uint16_t c)
	{
		int32_t f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
		drawPixel(x0, y0 + r, c); drawPixel(x0, y0 - r, c);
		drawPixel(x0 + r, y0, c); drawPixel(x0 - r, y0, c);
		while (x < y)
		{
			if (f >= 0) { y--; ddy += 2; f += ddy; }
			x++; ddx += 2; f += ddx;
			drawPixel(x0 + x, y0 + y, c); drawPixel(x0 - x, y0 + y, c);
			drawPixel(x0 + x, y0 - y, c); drawPixel(x0 - x, y0 - y, c);
			drawPixel(x0 + y, y0 + x, c); drawPixel(x0 - y, y0 + x, c);
			drawPixel(x0 + y, y0 - x, c); drawPixel(x0 - y, y0 - x, c);
		}
	}
	void fillCircle(int32_t x0, int32_t y0, int32_t r, uint16_t c)
	{
		drawFastVLine(x0, y0 - r, 2 * r + 1, c);
		int32_t f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
		while (x < y)
		{
			if (f >= 0) { y--; ddy += 2; f += ddy; }
			x++; ddx += 2; f += ddx;
			drawFastVLine(x0 + x, y0 - y, 2 * y + 1, c); drawFastVLine(x0 - x, y0 - y, 2 * y + 1, c);
			drawFastVLine(x0 + y, y0 - x, 2 * x + 1, c); drawFastVLine(x0 - y, y0 - x, 2 * x + 1, c);
		}
	}

	// Native RGB565 image (what pushImage reads with setSwapBytes(true))
	void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t* data)
	{
		for (int32_t j = 0; j < h; j++)
			for (int32_t i = 0; i < w; i++) drawPixel(x + i, y + j, data[j * w + i]);
	}

protected:
	int32_t _w = 0, _h = 0;
	void Resize(int32_t w, int32_t h) { _w = w; _h = h; px.assign(size_t(w) * h, 0); }
};

class SimDisplay : public SimGfx
{
public:
	static constexpr int PANEL_W = 240, PANEL_H = 320;   // M5Stack Core2, portrait at rotation 0
	void setRotation(uint8_t r) { Resize((r & 1) ? PANEL_H : PANEL_W, (r & 1) ? PANEL_W : PANEL_H); }
};

class M5Canvas : public SimGfx
{
public:
	explicit M5Canvas(SimDisplay* parent) : _parent(parent) {}
	void setColorDepth(int) {}
	void setSwapBytes(bool) {}
	void setPsram(bool) {}
	void* createSprite(int32_t w, int32_t h) { Resize(w, h); return px.data(); }
	void pushSprite(int32_t x, int32_t y)
	{
		for (int32_t j = 0; j < _h; j++)
			for (int32_t i = 0; i < _w; i++) _parent->drawPixel(x + i, y + j, px[j * _w + i]);
	}

private:
	SimDisplay* _parent;
};

// Buttons: main.cpp sets `pending`; update() latches it so wasPressed() is true for one frame
struct SimButton
{
	bool pending = false, down = false, prev = false;
	bool wasPressed() const { return down && !prev; }
};

struct SimImu
{
	float ax = 0, ay = 1, az = 0;
	bool getAccel(float* x, float* y, float* z) { *x = ax; *y = ay; *z = az; return true; }
};

struct SimConfig {};

struct SimM5
{
	SimDisplay Display;
	SimImu Imu;
	SimButton BtnA;

	SimConfig config() { return {}; }
	void begin(SimConfig) { Display.setRotation(0); }
	void update() { BtnA.prev = BtnA.down; BtnA.down = BtnA.pending; }
};

inline SimM5 M5;
