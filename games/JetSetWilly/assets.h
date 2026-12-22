#pragma once
#include <avr/pgmspace.h>
#include "titleLogo.h"
#ifndef JSW_MOD_DATA
#include "glyphs.h"
#endif

// Each scanline has its own aligned page of character slots.
#define ZERO2 0, 0
#define ZERO4 ZERO2, ZERO2
#define ZERO8 ZERO4, ZERO4
#define ZERO16 ZERO8, ZERO8
#define ZERO32 ZERO16, ZERO16
#define ZERO64 ZERO32, ZERO32
#define ZERO128 ZERO64, ZERO64
constexpr uint8_t rotateByte(uint8_t pixels, uint8_t right) {
    return uint8_t((pixels >> right) | (uint16_t(pixels) << (8 - right)));
}
#define BELT_PHASES(bits, right) bits, rotateByte(bits, right ? 2 : 6), \
    rotateByte(bits, 4), rotateByte(bits, right ? 6 : 2)
#define BELT_STATIC(bits) bits, bits, bits, bits
#define PLANE(row, floor, wall, hazard, item, meter, riseRight, riseLeft, belt) \
    0, floor, wall, 0, item, meter, riseRight, riseLeft, belt, hazard, uint8_t(~(hazard)), \
    ZERO128, ZERO64, ZERO8, ZERO2, HUD_GLYPHS_##row
#ifndef JSW_MOD_DATA
const uint8_t tileData[] __attribute__((aligned(256))) PROGMEM = {
    // Bank 0, striped platforms.
    PLANE(0, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x80, BELT_PHASES(0xe4, true)),
    PLANE(1, 0x81, 0x89, 0x00, 0x18, 0x7e, 0x03, 0xc0, BELT_STATIC(0xff)),
    PLANE(2, 0x81, 0x91, 0x24, 0x24, 0x42, 0x06, 0x60, BELT_PHASES(0x8d, false)),
    PLANE(3, 0xff, 0xa1, 0x24, 0x42, 0x5a, 0x0d, 0xb0, BELT_STATIC(0x00)),
    PLANE(4, 0x81, 0xc1, 0x66, 0x42, 0x5a, 0x1a, 0x58, BELT_STATIC(0xff)),
    PLANE(5, 0x81, 0x81, 0x66, 0x24, 0x42, 0x34, 0x2c, BELT_STATIC(0x81)),
    PLANE(6, 0xff, 0x81, 0xff, 0x18, 0x7e, 0x68, 0x16, BELT_STATIC(0xff)),
    PLANE(7, 0x81, 0xff, 0xff, 0x00, 0x00, 0xd0, 0x0b, BELT_STATIC(0x00)),
    // Bank 1, perforated platforms.
    PLANE(0, 0xdb, 0xff, 0x00, 0x00, 0x00, 0x01, 0x80, BELT_PHASES(0xe4, true)),
    PLANE(1, 0xbd, 0x81, 0x00, 0x18, 0x7e, 0x03, 0xc0, BELT_STATIC(0xff)),
    PLANE(2, 0xe7, 0xa5, 0x24, 0x24, 0x42, 0x06, 0x60, BELT_PHASES(0x8d, false)),
    PLANE(3, 0xe7, 0x99, 0x24, 0x42, 0x5a, 0x0d, 0xb0, BELT_STATIC(0x00)),
    PLANE(4, 0xbd, 0x99, 0x66, 0x42, 0x5a, 0x1a, 0x58, BELT_STATIC(0xff)),
    PLANE(5, 0xdb, 0xa5, 0x66, 0x24, 0x42, 0x34, 0x2c, BELT_STATIC(0x81)),
    PLANE(6, 0xff, 0x81, 0xff, 0x18, 0x7e, 0x68, 0x16, BELT_STATIC(0xff)),
    PLANE(7, 0x00, 0xff, 0xff, 0x00, 0x00, 0xd0, 0x0b, BELT_STATIC(0x00)),
};
#endif
constexpr uint16_t tileBankSize = 8 * 256;
constexpr uint8_t hudLetter = 216;
constexpr uint8_t hudDigit = hudLetter + 26;
constexpr uint8_t hudPunctuation = hudDigit + 10;
static_assert(sizeof(tileData) == 2 * tileBankSize, "Expected two full scanline tile banks");
#undef PLANE
#undef BELT_STATIC
#undef BELT_PHASES
#undef ZERO128
#undef ZERO64
#undef ZERO32
#undef ZERO16
#undef ZERO8
#undef ZERO4
#undef ZERO2

#ifndef JSW_MOD_DATA
const uint8_t conveyorLengths[] PROGMEM = {4, 5};
const uint8_t rampLengths[] PROGMEM = {4, 13};
#endif

#define PIXELS(row) uint8_t((row) >> 8), uint8_t(row)
// Fit the authored ten-pixel artwork into all four offsets of a 16-pixel box.
#define WILLY_ROW(row, phase) PIXELS(uint16_t((uint32_t(row) << 3) >> (phase)))
#define WILLY_POSE(phase, eyes) \
    WILLY_ROW(0x0000, phase), WILLY_ROW(0x03c0, phase), WILLY_ROW(0x07e0, phase), WILLY_ROW(0x0ff0, phase), \
    WILLY_ROW(eyes, phase), WILLY_ROW(0x0ff0, phase), WILLY_ROW(0x07e0, phase), WILLY_ROW(0x03c0, phase), \
    WILLY_ROW(0x07e0, phase), WILLY_ROW(0x0db0, phase), WILLY_ROW(0x1998, phase), WILLY_ROW(0x1998, phase), \
    WILLY_ROW(0x07e0, phase), WILLY_ROW(0x0660, phase), WILLY_ROW(0x0c30, phase), WILLY_ROW(0x0c30, phase)
constexpr uint8_t willyOffsetGraphics = 13;
constexpr uint8_t horizontalGuardianGraphics = 19;
#define GUARDIAN_POSE_AT(phase, eyes, feet1, feet2, feet3) \
    WILLY_ROW(0, phase), WILLY_ROW(0x0180, phase), WILLY_ROW(0x03c0, phase), WILLY_ROW(0x07e0, phase), \
    WILLY_ROW(0x0ff0, phase), WILLY_ROW(eyes, phase), WILLY_ROW(0x1ff8, phase), WILLY_ROW(0x1bd8, phase), \
    WILLY_ROW(0x0ff0, phase), WILLY_ROW(0x07e0, phase), WILLY_ROW(0x03c0, phase), WILLY_ROW(feet1, phase), \
    WILLY_ROW(feet2, phase), WILLY_ROW(feet3, phase), WILLY_ROW(0, phase), WILLY_ROW(0, phase)
#define GUARDIAN_POSE(eyes, feet1, feet2, feet3) GUARDIAN_POSE_AT(3, eyes, feet1, feet2, feet3)
const uint8_t spriteDef[] __attribute__((aligned(32))) PROGMEM = {
#ifdef JSW_MOD_DATA
    JSW_WILLY_0, JSW_WILLY_1, JSW_WILLY_2, JSW_WILLY_3,
    JSW_WILLY_4, JSW_WILLY_5, JSW_WILLY_6, JSW_WILLY_7,
#else
    // Player facing right
    WILLY_POSE(0, 0x0f90),
    // Guardian
    PIXELS(0x0000), PIXELS(0x1008), PIXELS(0x0180), PIXELS(0x27e4),
    PIXELS(0x3ffc), PIXELS(0x7ffe), PIXELS(0x6db6), PIXELS(0x7ffe),
    PIXELS(0x7ffe), PIXELS(0x3ffc), PIXELS(0x1ff8), PIXELS(0x0240),
    PIXELS(0x0660), PIXELS(0x0c30), PIXELS(0x0000), PIXELS(0x0000),
    // Player facing left
    WILLY_POSE(0, 0x09f0),
#endif
    // Right-facing arrow. Only the eight-pixel shaft can hurt Willy.
    PIXELS(0), PIXELS(0), PIXELS(0), PIXELS(0),
    PIXELS(0), PIXELS(0), PIXELS(0), PIXELS(0x2600),
    PIXELS(0xff00), PIXELS(0x2600), PIXELS(0), PIXELS(0),
    PIXELS(0), PIXELS(0), PIXELS(0), PIXELS(0),
    // Left-facing arrow.
    PIXELS(0), PIXELS(0), PIXELS(0), PIXELS(0),
    PIXELS(0), PIXELS(0), PIXELS(0), PIXELS(0x6400),
    PIXELS(0xff00), PIXELS(0x6400), PIXELS(0), PIXELS(0),
    PIXELS(0), PIXELS(0), PIXELS(0), PIXELS(0),
#ifndef JSW_MOD_DATA
    // Authored left- and right-facing cycles for the guardian lab.
    GUARDIAN_POSE(0x19b8, 0x03c0, 0x0660, 0x0c30),
    GUARDIAN_POSE(0x19b8, 0x07c0, 0x18c0, 0x1060),
    GUARDIAN_POSE(0x19b8, 0x03c0, 0x0340, 0x0660),
    GUARDIAN_POSE(0x19b8, 0x03e0, 0x0318, 0x0608),
    GUARDIAN_POSE(0x1d98, 0x03c0, 0x0660, 0x0c30),
    GUARDIAN_POSE(0x1d98, 0x03e0, 0x0318, 0x0608),
    GUARDIAN_POSE(0x1d98, 0x03c0, 0x02c0, 0x0660),
    GUARDIAN_POSE(0x1d98, 0x07c0, 0x18c0, 0x1060),
    WILLY_POSE(2, 0x0f90),
    WILLY_POSE(4, 0x0f90),
    WILLY_POSE(6, 0x0f90),
    WILLY_POSE(2, 0x09f0),
    WILLY_POSE(4, 0x09f0),
    WILLY_POSE(6, 0x09f0),
    GUARDIAN_POSE_AT(0, 0x19b8, 0x03c0, 0x0660, 0x0c30),
    GUARDIAN_POSE_AT(2, 0x19b8, 0x07c0, 0x18c0, 0x1060),
    GUARDIAN_POSE_AT(4, 0x19b8, 0x03c0, 0x0340, 0x0660),
    GUARDIAN_POSE_AT(6, 0x19b8, 0x03e0, 0x0318, 0x0608),
    GUARDIAN_POSE_AT(0, 0x1d98, 0x03c0, 0x0660, 0x0c30),
    GUARDIAN_POSE_AT(2, 0x1d98, 0x03e0, 0x0318, 0x0608),
    GUARDIAN_POSE_AT(4, 0x1d98, 0x03c0, 0x02c0, 0x0660),
    GUARDIAN_POSE_AT(6, 0x1d98, 0x07c0, 0x18c0, 0x1060),
#else
    JSW_MOD_SPRITE_BYTES
#endif
};
#undef GUARDIAN_POSE
#undef GUARDIAN_POSE_AT
#undef WILLY_POSE
#undef WILLY_ROW
#undef PIXELS
