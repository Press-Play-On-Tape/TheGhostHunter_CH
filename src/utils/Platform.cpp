#include "Platform.h"

Platform platform;

uint16_t Platform::random(uint16_t n) {

  // xorshift32
  uint32_t r = rnd;
  r ^= r << 13;
  r ^= r >> 17;
  r ^= r << 5;
  rnd = r;

  return n ? (uint16_t)((r >> 8) % n) : 0;

}

void Platform::seed(uint32_t s) {

  rnd ^= s * 2654435761u;
  if (!rnd) rnd = 0x2545F491;

}
