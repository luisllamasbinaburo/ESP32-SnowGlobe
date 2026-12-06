// PC simulator for the SnowGlobe sketch.
//
// Compiles the real sketch (SnowGlobe.ino + SnowGlobe.cpp) against fake Arduino / M5Unified
// headers, tilts and shakes the "device" with a fixed script and records the screen inside
// a drawn M5Stack Core2 body:
//   demo.gif    the animation shown at the top of the README
//   states.png  settled, tilted and stirred snow side by side
//
// Usage: snow_sim <output folder>

#include "Arduino.h"
#include "M5Unified.h"
#include "../../SnowGlobe/SnowGlobe.ino"

#include "GifWriter.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------- device frame

static constexpr int SCREEN_W = SimDisplay::PANEL_H, SCREEN_H = SimDisplay::PANEL_W;   // landscape
static constexpr int PAD_X = 22, PAD_TOP = 22, PAD_BOTTOM = 46, BEZEL = 6;
static constexpr int IMG_W = SCREEN_W + 2 * PAD_X, IMG_H = SCREEN_H + PAD_TOP + PAD_BOTTOM;

static constexpr uint32_t TRANSPARENT_KEY = 0x01000000;   // not a real RGB888 colour
static constexpr uint32_t BODY = 0x2C2C30, BODY_EDGE = 0x17171A, BEZEL_COLOR = 0x050506, MARK = 0x5A5A62;

static bool InRoundRect(int x, int y, int x0, int y0, int w, int h, int r)
{
	if (x < x0 || y < y0 || x >= x0 + w || y >= y0 + h) return false;
	int cx = x < x0 + r ? x0 + r : (x >= x0 + w - r ? x0 + w - r - 1 : x);
	int cy = y < y0 + r ? y0 + r : (y >= y0 + h - r ? y0 + h - r - 1 : y);
	return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r;
}

static uint32_t Rgb888(uint16_t c)
{
	uint32_t r = (c >> 11) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
	return (r << 16) | (g << 8) | b;
}

// Screen contents inside a Core2-shaped body (no logos): a dark rounded box with the
// three touch button marks under the screen
static std::vector<uint32_t> ComposeFrame()
{
	std::vector<uint32_t> img(IMG_W * IMG_H, TRANSPARENT_KEY);
	for (int y = 0; y < IMG_H; y++)
		for (int x = 0; x < IMG_W; x++)
		{
			uint32_t c = TRANSPARENT_KEY;
			if (InRoundRect(x, y, 0, 0, IMG_W, IMG_H, 22)) c = BODY_EDGE;
			if (InRoundRect(x, y, 2, 2, IMG_W - 4, IMG_H - 4, 20)) c = BODY;
			if (InRoundRect(x, y, PAD_X - BEZEL, PAD_TOP - BEZEL, SCREEN_W + 2 * BEZEL, SCREEN_H + 2 * BEZEL, 5)) c = BEZEL_COLOR;
			for (int i = 0; i < 3; i++)
			{
				const int bx = PAD_X + SCREEN_W * (2 * i + 1) / 6, by = PAD_TOP + SCREEN_H + BEZEL + 18;
				if ((x - bx) * (x - bx) + (y - by) * (y - by) <= 16) c = MARK;
			}
			img[y * IMG_W + x] = c;
		}
	for (int y = 0; y < SCREEN_H; y++)
		for (int x = 0; x < SCREEN_W; x++)
			img[(y + PAD_TOP) * IMG_W + x + PAD_X] = Rgb888(M5.Display.readPixel(x, y));
	return img;
}

// Several frames side by side, with a transparent gap
static std::vector<uint32_t> SideBySide(const std::vector<std::vector<uint32_t>>& frames, int gap, int& w)
{
	const int n = (int)frames.size();
	w = n * IMG_W + (n - 1) * gap;
	std::vector<uint32_t> img(size_t(w) * IMG_H, TRANSPARENT_KEY);
	for (int i = 0; i < n; i++)
		for (int y = 0; y < IMG_H; y++)
			for (int x = 0; x < IMG_W; x++)
				img[size_t(y) * w + i * (IMG_W + gap) + x] = frames[i][y * IMG_W + x];
	return img;
}

// ---------------------------------------------------------------- PNG (stored deflate, no zlib needed)

static uint32_t Crc32(const uint8_t* data, size_t len, uint32_t crc = 0)
{
	crc = ~crc;
	for (size_t i = 0; i < len; i++)
	{
		crc ^= data[i];
		for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
	}
	return ~crc;
}

static void WritePng(const std::string& path, const std::vector<uint32_t>& img, int w, int h)
{
	std::vector<uint8_t> raw;
	for (int y = 0; y < h; y++)
	{
		raw.push_back(0);   // filter: none
		for (int x = 0; x < w; x++)
		{
			uint32_t c = img[size_t(y) * w + x];
			bool clear = c == TRANSPARENT_KEY;
			raw.push_back(clear ? 0 : (c >> 16) & 255);
			raw.push_back(clear ? 0 : (c >> 8) & 255);
			raw.push_back(clear ? 0 : c & 255);
			raw.push_back(clear ? 0 : 255);
		}
	}

	std::vector<uint8_t> z = { 0x78, 0x01 };
	for (size_t pos = 0; pos < raw.size(); pos += 65535)
	{
		size_t n = std::min<size_t>(65535, raw.size() - pos);
		z.push_back(pos + n == raw.size() ? 1 : 0);
		z.push_back(uint8_t(n & 255)); z.push_back(uint8_t(n >> 8));
		z.push_back(uint8_t(~n & 255)); z.push_back(uint8_t((~n >> 8) & 255));
		z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
	}
	uint32_t a = 1, b = 0;
	for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
	uint32_t adler = (b << 16) | a;
	for (int i = 3; i >= 0; i--) z.push_back((adler >> (i * 8)) & 255);

	FILE* f = fopen(path.c_str(), "wb");
	if (!f) { printf("Cannot write %s\n", path.c_str()); return; }
	auto be32 = [&](uint32_t v) { uint8_t t[4] = { uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v) }; fwrite(t, 1, 4, f); };
	auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
		be32((uint32_t)data.size());
		std::vector<uint8_t> td(type, type + 4);
		td.insert(td.end(), data.begin(), data.end());
		fwrite(td.data(), 1, td.size(), f);
		be32(Crc32(td.data(), td.size()));
	};
	fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
	std::vector<uint8_t> ihdr = { uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w),
		uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 6, 0, 0, 0 };
	chunk("IHDR", ihdr);
	chunk("IDAT", z);
	chunk("IEND", {});
	fclose(f);
	printf("Wrote %s\n", path.c_str());
}

// ---------------------------------------------------------------- GIF with a median-cut palette

// The background has thousands of colours: reduce them to 255 (+ transparent) with median cut
static std::vector<uint32_t> MedianCut(const std::vector<std::vector<uint32_t>>& frames, int maxColors)
{
	std::unordered_map<uint32_t, uint32_t> histogram;
	for (auto& f : frames)
		for (uint32_t c : f)
			if (c != TRANSPARENT_KEY) histogram[c]++;

	struct Entry { uint32_t color, count; };
	std::vector<Entry> colors;
	for (auto& kv : histogram) colors.push_back({ kv.first, kv.second });

	auto channel = [](uint32_t c, int ch) { return int((c >> (16 - 8 * ch)) & 255); };
	struct Box { size_t begin, end; };
	std::vector<Box> boxes = { { 0, colors.size() } };

	while ((int)boxes.size() < maxColors)
	{
		// Split the box with the widest channel range (weighted by pixels) at its median
		int best = -1, bestCh = 0;
		long bestScore = 0;
		for (int b = 0; b < (int)boxes.size(); b++)
		{
			if (boxes[b].end - boxes[b].begin < 2) continue;
			long count = 0;
			int lo[3] = { 255, 255, 255 }, hi[3] = { 0, 0, 0 };
			for (size_t i = boxes[b].begin; i < boxes[b].end; i++)
			{
				count += colors[i].count;
				for (int ch = 0; ch < 3; ch++) { lo[ch] = std::min(lo[ch], channel(colors[i].color, ch)); hi[ch] = std::max(hi[ch], channel(colors[i].color, ch)); }
			}
			for (int ch = 0; ch < 3; ch++)
			{
				const long score = (long)(hi[ch] - lo[ch]) * (long)sqrt((double)count);
				if (score > bestScore) { bestScore = score; best = b; bestCh = ch; }
			}
		}
		if (best < 0) break;

		Box box = boxes[best];
		std::sort(colors.begin() + box.begin, colors.begin() + box.end,
			[&](const Entry& a, const Entry& b) { return channel(a.color, bestCh) < channel(b.color, bestCh); });
		long total = 0, half = 0;
		for (size_t i = box.begin; i < box.end; i++) total += colors[i].count;
		size_t split = box.begin + 1;
		for (size_t i = box.begin; i < box.end - 1; i++)
		{
			half += colors[i].count;
			if (half * 2 >= total) { split = i + 1; break; }
		}
		boxes[best] = { box.begin, split };
		boxes.push_back({ split, box.end });
	}

	std::vector<uint32_t> palette;
	for (auto& box : boxes)
	{
		double sum[3] = { 0, 0, 0 }, n = 0;
		for (size_t i = box.begin; i < box.end; i++)
		{
			for (int ch = 0; ch < 3; ch++) sum[ch] += channel(colors[i].color, ch) * (double)colors[i].count;
			n += colors[i].count;
		}
		uint32_t c = 0;
		for (int ch = 0; ch < 3; ch++) c = (c << 8) | (uint32_t)(sum[ch] / n + 0.5);
		palette.push_back(c);
	}
	return palette;
}

static void WriteGif(const std::string& path, const std::vector<std::vector<uint32_t>>& frames, int delayCs)
{
	std::vector<uint32_t> palette = { 0 };   // index 0: transparent
	for (uint32_t c : MedianCut(frames, 255)) palette.push_back(c);

	std::unordered_map<uint32_t, uint8_t> nearest = { { TRANSPARENT_KEY, 0 } };
	auto indexOf = [&](uint32_t c) {
		auto it = nearest.find(c);
		if (it != nearest.end()) return it->second;
		int best = 1;
		long bestD = -1;
		for (int i = 1; i < (int)palette.size(); i++)
		{
			long d = 0;
			for (int s = 0; s <= 16; s += 8)
			{
				long diff = long((c >> s) & 255) - long((palette[i] >> s) & 255);
				d += diff * diff;
			}
			if (bestD < 0 || d < bestD) { bestD = d; best = i; }
		}
		nearest[c] = (uint8_t)best;
		return (uint8_t)best;
	};

	GifWriter gif;
	if (!gif.Open(path.c_str(), IMG_W, IMG_H, 1, palette)) { printf("Cannot write %s\n", path.c_str()); return; }
	gif.SetTransparent(0);
	std::vector<uint8_t> idx(IMG_W * IMG_H);
	for (auto& f : frames)
	{
		for (size_t i = 0; i < f.size(); i++) idx[i] = indexOf(f[i]);
		gif.AddFrame(idx, delayCs);
	}
	gif.Close();
	printf("Wrote %s (%zu frames)\n", path.c_str(), frames.size());
}

// ---------------------------------------------------------------- script

static constexpr uint32_t FRAME_MS = 40;   // 25 fps

// Points gravity along the screen direction (sx, sy) by setting what the IMU reads.
// `g` above SHAKE_THRESHOLD_G simulates a shake.
static void Tilt(float sx, float sy, float g = 1)
{
	const float len = sqrtf(sx * sx + sy * sy);
	sx /= len; sy /= len;
	M5.Imu.ax = g * sx / Settings::TILT_SIGN_X;
	M5.Imu.ay = g * sy / Settings::TILT_SIGN_Y;
	M5.Imu.az = 0;
}

static void Frame(bool pressA = false)
{
	M5.BtnA.pending = pressA;
	SimAdvance(FRAME_MS);
	loop();
}

// Gravity turns smoothly from one direction to another over `frames`
static void Turn(float fromDeg, float toDeg, int frames, std::vector<std::vector<uint32_t>>& out)
{
	for (int i = 1; i <= frames; i++)
	{
		const float t = (float)i / frames, s = t * t * (3 - 2 * t);   // ease in-out
		const float a = (fromDeg + (toDeg - fromDeg) * s) * (float)M_PI / 180;
		Tilt(sinf(a), cosf(a));   // 0 deg = straight down
		Frame();
		out.push_back(ComposeFrame());
	}
}

static void Hold(int frames, std::vector<std::vector<uint32_t>>& out)
{
	for (int i = 0; i < frames; i++) { Frame(); out.push_back(ComposeFrame()); }
}

int main(int argc, char** argv)
{
	std::string out = argc > 1 ? argv[1] : ".";
	if (!out.empty() && out.back() != '/' && out.back() != '\\') out += '/';

	Tilt(0, 1);
	setup();

	// Let the snow settle before recording
	for (int i = 0; i < 150; i++) Frame();

	std::vector<std::vector<uint32_t>> frames, shots;
	Hold(15, frames);
	shots.push_back(frames.back());                // settled

	Turn(0, -55, 25, frames);                      // tilt to the left...
	Hold(30, frames);
	shots.push_back(frames.back());                // tilted
	Turn(-55, 50, 40, frames);                     // ...and to the right
	Hold(25, frames);
	Turn(50, 0, 20, frames);                       // back upright

	Tilt(0.3f, 1, 3.2f);                            // shake!
	Frame();
	frames.push_back(ComposeFrame());
	Tilt(0, 1);
	Hold(4, frames);
	shots.push_back(frames.back());                // stirred
	Hold(114, frames);                             // and it snows again

	WriteGif(out + "demo.gif", frames, FRAME_MS / 10);

	int w;
	auto img = SideBySide(shots, 24, w);
	WritePng(out + "states.png", img, w, IMG_H);
	return 0;
}
