#pragma once
// The small part of the Arduino and M5Stack APIs that chess.ino needs, on top of retro-go
#include <rg_system.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include "font5x7.h"

using std::max;
using std::min;

typedef bool boolean;
typedef uint8_t byte;

#define PROGMEM
#define F(string) (string)
#define pgm_read_byte(ptr) (*(const uint8_t *)(ptr))
#define pgm_read_word(ptr) (*(ptr))
#define BLACK 0x0000

unsigned long millis(void);
void delay(unsigned long ms);
static inline long random(long from, long to) { return from + rand() % (to - from); }

class String : public std::string
{
public:
    String(const char *s = "") : std::string(s) {}
    String(const std::string &s) : std::string(s) {}
    explicit String(int value) : std::string(std::to_string(value)) {}
    String &operator=(char c) { assign(1, c); return *this; }
};
static inline String operator+(const String &a, const String &b) { return String((const std::string &)a + (const std::string &)b); }
static inline String operator+(const String &a, const char *b) { return a + String(b); }
static inline String operator+(const String &a, char b) { return a + String(std::string(1, b)); }

// The engine is very chatty on the serial port, drop it all
struct SerialStub
{
    template <typename T> void print(T) {}
    template <typename T> void print(T, int) {}
    template <typename T> void println(T) {}
    int available(void) { return 0; }
    int read(void) { return -1; }
};

class Button
{
    bool state = false, changed = false;
public:
    void set(bool pressed) { changed = pressed != state; state = pressed; }
    bool wasPressed(void) { return state && changed; }
};

// Draws to a surface, M5Stack::update() and delay() take care of sending it to the display
class Screen
{
    int cursor_x = 0, cursor_y = 0, text_size = 1;
    int text_color = 0xFFFF, text_background = -1;
    void drawChar(unsigned char c);
public:
    rg_surface_t *surface = NULL;
    bool dirty = false;

    void drawPixel(int x, int y, uint16_t color)
    {
        if (x >= 0 && x < surface->width && y >= 0 && y < surface->height)
            ((uint16_t *)surface->data)[y * surface->width + x] = color;
        dirty = true;
    }
    void fillRect(int x, int y, int w, int h, uint16_t color)
    {
        for (int j = y; j < y + h; j++)
            for (int i = x; i < x + w; i++)
                drawPixel(i, j, color);
    }
    void fillScreen(uint16_t color) { fillRect(0, 0, surface->width, surface->height, color); }
    void drawFastHLine(int x, int y, int w, uint16_t color) { fillRect(x, y, w, 1, color); }
    void drawRect(int x, int y, int w, int h, uint16_t color)
    {
        fillRect(x, y, w, 1, color);
        fillRect(x, y + h - 1, w, 1, color);
        fillRect(x, y, 1, h, color);
        fillRect(x + w - 1, y, 1, h, color);
    }
    void drawLine(int x0, int y0, int x1, int y1, uint16_t color)
    {
        int steps = max(max(abs(x1 - x0), abs(y1 - y0)), 1);
        for (int i = 0; i <= steps; i++)
            drawPixel(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps, color);
    }
    void setRotation(int) {}
    void setTextWrap(bool) {}
    void setTextSize(int size) { text_size = size; }
    void setTextColor(uint16_t color) { text_color = color; text_background = -1; }
    void setTextColor(uint16_t color, uint16_t background) { text_color = color; text_background = background; }
    void setCursor(int x, int y) { cursor_x = x; cursor_y = y; }
    void print(const char *text) { while (*text) drawChar(*text++); }
    void print(const String &text) { print(text.c_str()); }
    void print(char c) { drawChar(c); }
    void print(int value) { print(std::to_string(value).c_str()); }
    void print(unsigned long value) { print(std::to_string(value).c_str()); }
    void print(float value, int decimals)
    {
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
        print(buffer);
    }
};

struct M5Stack
{
    Screen Lcd;
    Button BtnA, BtnB, BtnStart;
    void begin(int, int, int, int) {}
    void update(void);
};

extern SerialStub Serial;
extern M5Stack M5;
