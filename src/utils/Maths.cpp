#include "Maths.h"

int16_t isin(uint8_t a) {

  uint8_t i = a & 127;

  if (i > 64) {
    i = 128 - i;
  }

  int16_t v = LookupTables::Sin_T[i];
  return (a & 128) ? -v : v;

}

int16_t icos(uint8_t a) {

  return isin(a + 64);

}


// Works out the angle within one 45 degree octant from the ratio of the
// smaller to the larger side, then mirrors it into place (within ~2 units).

uint8_t angleTo(int16_t dx, int16_t dy) {

  uint16_t ax = abs(dx);
  uint16_t ay = abs(dy);

  if (ax == 0 && ay == 0) return 0;

  bool steep = ay > ax;

  uint16_t t = steep ? (ax << 8) / ay : (ay << 8) / ax;                    // 0..256
  uint8_t a = ((uint32_t)t * (8192 + 9 * (256 - t))) >> 16;               // atan(t) in 0..32

  if (steep) {
    a = 64 - a;
  }
  if (dx < 0) {
    a = 128 - a;
  }

  return dy < 0 ? -a : a;

}
