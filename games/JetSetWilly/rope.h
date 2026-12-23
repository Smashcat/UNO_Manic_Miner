#pragma once

// The rope was tricky to add to a tile+sprite engine! It's actually rendered every frame as a list of up to 32 1-pixel sprites, 
// added to the sprite line data if a dot from the rope appears on that line. The engine is fast enough to draw all 9 sprites on
// the same line, along with the rope dot, with around 20-30 cycles left during the scanline! I could have drawn 2 ropes!

constexpr uint8_t ropeEntity = 254;
constexpr uint8_t ropeHeightEntity = 253;
constexpr uint8_t ropeArrowEntity = 252;
constexpr uint8_t ropeLeftArrowEntity = 251;
constexpr uint8_t ropeAnchorYEntity = 250;
constexpr uint8_t ropeLimit = 54;
constexpr uint8_t defaultRopeAnchorY = 8;
constexpr uint8_t noGrip = 255;
constexpr uint8_t ropeReleaseDelay = 8;
constexpr uint8_t ropeHalfSwingTicks = 103; // 4.12 seconds at 25 gameplay ticks per second.
constexpr int8_t ropeFastSpan = 20;

uint8_t drawnPlayerY();
uint8_t playerGraphic(uint8_t x);
uint16_t spriteRow(uint8_t definition, uint8_t row);

// Each nibble stores X in its low two bits and Y in its high two bits.
// Even entries come first, in the low nibble of each byte.
constexpr uint8_t firstAngledOffset = 32;
const uint8_t ropeOffsets[] PROGMEM = {
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xdc, 0xee, 0xdd, 0xdc, 0xce, 0xce, 0xef, 0xde,
    0xee, 0xda, 0xda, 0xab, 0xab, 0x9a, 0xff, 0xa8, 0xa8, 0xbb, 0xa8, 0xab,
    0xab, 0x9b, 0xbb, 0xa9, 0xab, 0xaf, 0xff,
};
const uint8_t fullRopeAngledOffsets[] PROGMEM = {
    0xed, 0xcd, 0xee, 0xdc, 0xcf, 0xcd, 0xfd, 0xdf, 0xea, 0xca, 0xfe, 0x9f,
    0xba, 0x9a, 0xfa, 0x9a, 0xab, 0x89, 0x9b, 0xa9, 0xa9, 0x9b, 0xba, 0xbf,
    0xbb, 0x9b, 0xbb,
};

// One bit per pose: zero holds for two ticks, one holds for three.
const uint8_t fullRopePoseTicks[] PROGMEM = {0x8c, 0x24, 0xe0, 0x61, 0xa2, 0x04};
constexpr uint8_t fullRopePoseCount = 44;
constexpr uint8_t fullRopeCentrePose = fullRopePoseCount / 2;

uint8_t fullRopeTicks(uint8_t pose) {
    return 2 + ((pgm_read_byte(fullRopePoseTicks + (pose >> 3)) >> (pose & 7)) & 1);
}

uint8_t ropeAnchorX, ropeAnchorY, ropeScreenY, ropeGrip, ropeCooldown, ropeLines;
uint8_t ropeHeight, ropeSegments;
uint8_t ropePoseIndex, ropePoseTicksLeft;
int8_t ropeSwingClock;
int8_t ropePhase, ropeTravel;
int8_t ropeClimbKey;
#ifdef JSW_MOD_DATA
uint8_t ropeGameTick;
void advanceRope();
#endif

struct RopeStep {
    uint8_t x, y;
};

RopeStep ropeStep(uint8_t segment) {
    const uint8_t start = ropePhase < 0 ? -ropePhase : ropePhase;
    const uint8_t index = start + segment;
    const uint8_t byteIndex = index >> 1;
    const uint8_t pair = ropeSegments == maxRopeSegments && index >= firstAngledOffset
        ? pgm_read_byte(fullRopeAngledOffsets + byteIndex - firstAngledOffset / 2)
        : pgm_read_byte(ropeOffsets + byteIndex);
    const uint8_t packed = (index & 1 ? pair >> 4 : pair) & 15;
    uint8_t dy = packed >> 2;
    if (segment + 1 == ropeSegments) {
        const uint8_t limit = ropeHeight - 1 - segment * 3;
        if (dy > limit) dy = limit;
    }
    // A dot can move farther sideways than down now that the raster draws
    // each dot directly. The old per-line path capped that step at dy.
    return {uint8_t(packed & 3), dy};
}

void updateRopeReach() {
    uint8_t rows = 1;
    for (uint8_t segment = 0; segment < ropeSegments; ++segment) rows += ropeStep(segment).y;
    ropeLines = rows;
}

void loadRope() {
    ropeLines = 0;
    ropeHeight = 0;
    ropePhase = 0;
    ropeSwingClock = 0;
    ropeTravel = 1;
    ropeGrip = noGrip;
    ropeCooldown = 0;
    ropeClimbKey = 0;
    ropeAnchorY = defaultRopeAnchorY;
    uint8_t anchor = 0;
    for (uint8_t entity = 0; entity < activeRoom.guardianCount; ++entity) {
        const uint8_t *record = activeRoom.guardians + 2 * entity;
        const uint8_t type = pgm_read_byte(record);
        if (type == ropeEntity) anchor = pgm_read_byte(record + 1);
        else if (type == ropeHeightEntity) ropeHeight = pgm_read_byte(record + 1);
        else if (type == ropeAnchorYEntity) ropeAnchorY = pgm_read_byte(record + 1);
    }
    if (ropeHeight < 2 || ropeHeight > maxRopeSegments * 3 + 1 ||
        uint16_t(ropeAnchorY) + ropeHeight > roomHeight * 8) return;
    const uint8_t segments = (ropeHeight + 1) / 3;
    const uint8_t margin = 2 * segments + 8;
    if (anchor < margin || anchor > 255 - margin) return;
    ropeAnchorX = anchor;
    ropeScreenY = roomTop * 8 + ropeAnchorY;
    ropeSegments = segments;
    ropePoseIndex = fullRopeCentrePose;
    ropePoseTicksLeft = fullRopeTicks(ropePoseIndex);
#ifdef JSW_MOD_DATA
    // Catch up to the shared swing clock. Compute the geometry only at the final pose.
    for (uint8_t tick = ropeGameTick; tick; --tick) advanceRope();
#endif
    updateRopeReach();
}

void prepareRopeDots() {
    RopeDot *dot = ropeDots;
    if (ropeLines) {
        uint8_t x = ropeAnchorX;
        uint8_t y = ropeScreenY;
        for (uint8_t segment = 0; ; ++segment) {
            const uint8_t column = x >> 3;
            const uint8_t tile = screenRam[uint16_t(y >> 3) * BYTES_PER_BUFFER_LINE + column];
            const uint8_t background = ramTiles[y & 7][tile];
            *dot++ = {y, column, uint8_t(background | (0x80 >> (x & 7)))};
            if (segment == ropeSegments) break;
            const RopeStep step = ropeStep(segment);
            x += ropePhase < 0 ? -step.x : step.x;
            y += step.y;
        }
    }
    dot->y = 255;
}

RopeStep ropePoint(uint8_t grip) {
    RopeStep point{ropeAnchorX, ropeAnchorY};
    for (uint8_t segment = 0; segment < grip; ++segment) {
        const RopeStep step = ropeStep(segment);
        point.x += ropePhase < 0 ? -step.x : step.x;
        point.y += step.y;
    }
    return point;
}

void placeRopeRider() {
    const RopeStep point = ropePoint(ropeGrip);
    const uint8_t targetX = (point.x - 8) & 0xfe;
    if (targetX != playerX) playerX += targetX > playerX ? 2 : -2;
    playerY = point.y < 8 ? 0 : point.y - 8;
}

void grabRope() {
    if (ropeCooldown) return;
    const uint8_t top = drawnPlayerY();
    const uint8_t graphic = playerGraphic(playerX);
    const uint8_t left = playerTileX(playerX);
    RopeStep point{ropeAnchorX, ropeAnchorY};
    for (uint8_t segment = 0; ; ++segment) {
        if (point.y >= top + 16) return;
        const uint8_t dx = point.x - left;
        if (point.y >= top && dx < 16 &&
            (spriteRow(graphic, point.y - top) & (uint16_t(0x8000) >> dx))) {
            ropeGrip = segment;
            ropeClimbKey = 0;
            ropeJump = false;
            jumpPhase = noJump;
            airDirection = 0;
            rampMode = offRamp;
            placeRopeRider();
            return;
        }
        if (segment == ropeSegments) return;
        const RopeStep step = ropeStep(segment);
        point.x += ropePhase < 0 ? -step.x : step.x;
        point.y += step.y;
    }
}

void stepRopeSwing() {
    if (ropePhase == ropeLimit || ropePhase == -ropeLimit) {
        ropeTravel = -ropeTravel;
        if (ropeGrip != noGrip) facing = ropePhase > 0 ? -1 : 1;
    }
    const int8_t verticalPhases = (firstAngledOffset - ropeSegments) & ~1;
    const int8_t distance = abs(ropePhase) - verticalPhases;
    // Use bigger table steps around the centre and skip the identical
    // vertical windows caused by using fewer than 32 segments.
    if (ropePhase == 0) ropePhase = ropeTravel * (verticalPhases + 4);
    else if (ropePhase == -ropeTravel * (verticalPhases + 4)) ropePhase = 0;
    else {
        const bool outward = (ropePhase > 0) == (ropeTravel > 0);
        ropePhase += ropeTravel * ((outward ? distance < ropeFastSpan : distance <= ropeFastSpan) ? 4 : 2);
    }
    if (ropeLines) updateRopeReach();
}

void advanceRope() {
    if (ropeCooldown) --ropeCooldown;
    if (ropeSegments == maxRopeSegments) {
        if (--ropePoseTicksLeft == 0) {
            if (++ropePoseIndex == fullRopePoseCount) ropePoseIndex = 0;
            ropePoseTicksLeft = fullRopeTicks(ropePoseIndex);
            stepRopeSwing();
        }
        return;
    }
    // Keep the same period for either rope length, with each pose held for
    // an integral number of gameplay ticks.
    const uint8_t verticalPhases = (firstAngledOffset - ropeSegments) & ~1;
    // Each 4-index step replaces two 2-index steps near the centre.
    const uint8_t rate = ropeLimit - verticalPhases - ropeFastSpan / 2;
    int16_t clock = ropeSwingClock + rate;
    const bool approachingCentre = ropePhase == -ropeTravel * (verticalPhases + 4);
    // Match the replay's earlier centre crossings without advancing the
    // next pose or changing the reversal-to-reversal period.
    if (clock >= ropeHalfSwingTicks - (approachingCentre ? rate : 0)) {
        clock -= ropeHalfSwingTicks;
        stepRopeSwing();
    }
    ropeSwingClock = clock;
}
