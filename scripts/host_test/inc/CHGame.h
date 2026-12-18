#pragma once
// Host stand-ins for the parts of CHGame and CHGfx this game uses: enough to
// run its logic on a Mac and see its frames (run.sh).
#include <stdint.h>
#include <string.h>

#define A_BUTTON      (1u << 0)
#define B_BUTTON      (1u << 1)
#define UP_BUTTON     (1u << 2)
#define DOWN_BUTTON   (1u << 3)
#define LEFT_BUTTON   (1u << 4)
#define RIGHT_BUTTON  (1u << 5)
#define START_BUTTON  (1u << 6)
#define SELECT_BUTTON (1u << 7)

struct HostChGame {
    uint32_t frameCount = 0;
    uint8_t now = 0, before = 0;
    uint8_t justPressedMask() const { return now & ~before; }
    uint8_t buttons() const { return now; }
    bool pressed(uint8_t b) const { return (now & b) == b; }
    bool everyXFrames(uint8_t n) const { return frameCount % n == 0; }
};
extern HostChGame chgame;

#define GFX_W 128
#define GFX_H 128
#define GFX_FB_STRIDE (GFX_W / 2)
extern uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
void gfx_clear(uint8_t c);
void gfx_pixel(int x, int y, uint8_t c);
void gfx_hline(int x, int y, int w, uint8_t c);
void gfx_vline(int x, int y, int h, uint8_t c);
void gfx_fillRect(int x, int y, int w, int h, uint8_t c);
void gfx_rect(int x, int y, int w, int h, uint8_t c);
inline void gfx_wait() {}
#define SPR_FLIP_V 1
#define SPR_FLIP_H 2
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap = nullptr, int scale = 256, uint8_t flags = 0);

namespace audio {
    struct Step { uint8_t hz, endHz, ms; };
    struct Effect { const Step *steps; uint8_t n, flags; };
    #define AUDIO_EFFECT(steps, flags) { steps, (uint8_t)(sizeof(steps) / sizeof((steps)[0])), (uint8_t)(flags) }
    // As the library: without an effects table, setOn(true) leaves it off.
    extern int blips; extern bool soundOn; extern const Effect *table;
    inline void setOn(bool on) { soundOn = on && table; }
    inline void begin(const Effect *e, uint8_t, bool on = true) { table = e; setOn(on); }
    inline bool on() { return soundOn; }
    inline void blip(uint16_t hz, uint16_t ms, bool = false) { (void)hz; (void)ms; if (soundOn) blips++; }
}

namespace save {
    constexpr uint16_t MAX_DATA = 244;
    constexpr uint32_t magic(const char (&s)[5]) { return (uint32_t)s[0] | ((uint32_t)s[1] << 8) | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24); }
    extern int stores; extern uint8_t data[MAX_DATA]; extern bool have;
    template <class T> bool load(uint32_t, uint8_t, T &t) { if (!have) return false; memcpy(&t, data, sizeof t); return true; }
    template <class T> bool store(uint32_t, uint8_t, const T &t) { stores++; memcpy(data, &t, sizeof t); have = true; return true; }
}
namespace pal {
    extern const uint16_t *current;
    inline void init(const uint16_t *p) { current = p; }
}
inline uint32_t micros() { static uint32_t t = 12345; return t += 25013; }
