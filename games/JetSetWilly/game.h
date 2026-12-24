#pragma once

#ifdef JSW_MOD_DATA
constexpr uint8_t roomTop = interfaceRows;
constexpr uint8_t titleRow = gameplayEndRow + 1;
constexpr uint8_t livesRow = titleRow + 3;
#else
constexpr uint8_t roomTop = 7;
constexpr uint8_t titleRow = 1;
#endif
constexpr uint8_t roomHeight = 16;
static_assert(titleStatusRow + 1 < CHARACTER_ROWS, "Title status must fit the tilemap");
constexpr uint8_t playerSlot = NUM_SPRITES - 1;
constexpr uint8_t itemTile = 4;
constexpr uint8_t meterTile = 5;
constexpr uint8_t verticalLabRoom = 6;
constexpr uint8_t guardianLabRoom = 8;
constexpr uint8_t ropeCapacityLabRoom = 10;
constexpr uint8_t rampOverlapLabRoom = 11;
constexpr uint8_t labStartX = 48;
constexpr uint8_t labStartY = 96;
constexpr uint8_t noMask = 255;
constexpr uint8_t rightEntryX = 240;
#ifdef JSW_MOD_DATA
// All four pre-shifted poses fit in the final two tile columns.
constexpr uint8_t maxX = rightEntryX + 6;
#else
constexpr uint8_t maxX = rightEntryX;
#endif
constexpr uint8_t maxY = 112;
#ifdef JSW_MOD_DATA
constexpr uint8_t startRoomId = modStartRoom;
constexpr uint8_t spawnX = modSpawnX;
constexpr uint8_t spawnY = modSpawnY;
#else
constexpr uint8_t startRoomId = 0;
constexpr uint8_t spawnX = 24;
constexpr uint8_t spawnY = 80;
#endif
constexpr uint8_t noJump = 255;
constexpr uint8_t hazardToggleFrames = 25;
#ifdef JSW_MOD_DATA
constexpr uint8_t pickupToggleFrames = 6;
uint8_t pickupClock;
#endif
#ifdef JSW_MOD_DATA
constexpr uint8_t rightArrowGraphic = 8;
#else
constexpr uint8_t rightArrowGraphic = 3;
#endif
constexpr uint8_t leftArrowGraphic = rightArrowGraphic + 1;
constexpr uint8_t arrowShaftRow = 8;

#ifndef JSW_MOD_DATA
#include "pickups.h"
#endif

struct SurfaceFeature {
    uint8_t x, y, length, slot;
    int8_t direction;
};

roomRecords::RoomView activeRoom;
SurfaceFeature conveyor, ramp;
enum : uint8_t { floorSlot = 1, wallSlot, hazardSlot, pickupSlot, beltSlot, rampSlot };
uint8_t picked[itemCapacity ? (itemCapacity + 7) / 8 : 1];
uint8_t roomId, playerX, playerY, itemTotal, gameTick, effectTicks;
uint8_t roomEntryX, roomEntryY;
uint8_t jumpPhase, hazardClock;
constexpr uint8_t ledgeFall = 2;
constexpr uint8_t jumpFall = 6;
constexpr uint8_t fatalFall = 12;
constexpr uint8_t fatalLanding = 255;
uint8_t fallStatus;
uint8_t arrowTick, arrowWarningFrames;
#include "audio.h"
int8_t facing, airDirection;
bool jumpLocked, walkingAgainstBelt;
#ifdef JSW_MOD_DATA
constexpr uint8_t startingLives = 7;
constexpr uint8_t endingPickupGoal = JSW_TEST_ONE_PICKUP ? 1 : itemCapacity;
constexpr uint8_t startHour = 7;
constexpr uint8_t deadlineHour = 12;
constexpr uint8_t bootStartY = (roomTop + 2) * 8;
constexpr uint8_t bootRestY = 15 * 8;
constexpr uint8_t bootX = 15 * 8;
constexpr uint8_t bootSlot = 2;
constexpr uint8_t bedEndX = 6 * 8;
constexpr uint8_t bedStandingY = 11 * 8;
constexpr uint8_t toiletX = 28 * 8;
constexpr uint8_t toiletY = 13 * 8;
enum EndingState : uint8_t { playing, runningToToilet, atToilet };
EndingState endingState;
#if defined(JSW_ENDING_ROUTE) && !defined(JSW_ENDING_STRAIGHT)
uint8_t endingHop;
#endif
uint8_t lives;
uint16_t clockFrames;
uint8_t hours, minutes, livesFrames, livesPose;
#endif
enum RampMode : uint8_t { offRamp, onSlope, offsetLanding, throughRamp };
RampMode rampMode, roomEntryRampMode;
bool ropeJump;

uint8_t *roomTiles() {
    return screenRam + roomTop * BYTES_PER_BUFFER_LINE;
}

uint8_t playerTileX(uint8_t x) { return x & 0xf8; }

#include "rope.h"
#include "guardians.h"

bool pickedUp(uint8_t id) {
    return picked[id >> 3] & (1 << (id & 7));
}

// Advance through stable IDs, including pickups in rooms with interleaved entries.
uint8_t nextRoomPickup(uint8_t &id, uint16_t &cell) {
    while (id < itemCapacity) {
        const uint8_t candidate = id++;
        const uint16_t packed = pgm_read_word(&itemLocations[candidate]);
        if (packed >> 9 == roomId && !pickedUp(candidate)) {
            cell = packed & 0x1ff;
            return candidate;
        }
    }
    return itemCapacity;
}

void copyRoomPattern(uint8_t slot, uint8_t bank, uint8_t pattern) {
    const uint8_t *patterns = roomPatterns0;
#ifdef JSW_SECOND_PATTERN_POOL
    if (bank) patterns = roomPatterns1;
#endif
    const uint8_t *source = patterns + uint16_t(pattern) * 8;
    for (uint8_t row = 0; row < 8; ++row) ramTiles[row][slot] = pgm_read_byte(source++);
}

void loadTerrainPatterns(uint8_t id, const roomRecords::RoomView &view, uint8_t base) {
#ifdef JSW_ROOM_BACKGROUNDS
    const uint8_t background = pgm_read_byte(modBackgrounds + id);
#else
    const uint8_t background = 0;
#endif
    copyRoomPattern(base, view.tileBank, background);
    for (uint8_t kind = 0; kind < 3; ++kind) {
        copyRoomPattern(base + 1 + kind, view.tileBank, pgm_read_byte(view.tiles + kind));
    }
}

void drawRoomPickups() {
    const uint8_t tile = pickupSlot;
#ifdef JSW_MOD_DATA
    const uint8_t background = 0;
#endif
    uint8_t next = 0;
    uint16_t cell;
    while (nextRoomPickup(next, cell) != itemCapacity) {
#ifdef JSW_MOD_DATA
        uint8_t phase = pickupClock + (cell & 3);
        if (phase >= 2 * pickupToggleFrames) phase -= 2 * pickupToggleFrames;
        roomTiles()[cell] = phase >= pickupToggleFrames ? tile : background;
#else
        roomTiles()[cell] = tile;
#endif
    }
}

SurfaceFeature readSurface(uint8_t feature, const uint8_t *&data, const uint8_t *lengths, uint8_t lengthCount) {
    if (!roomRecords::surfaceBytes(pgm_read_byte(activeRoom.tiles + 7 + feature))) return {};
    const roomRecords::Surface surface = activeRoom.readSurface(feature, data);
    const uint8_t x = surface.head & 31;
    const uint8_t y = surface.geometry & 15;
    const uint8_t index = surface.geometry >> 4;
    if (index >= lengthCount) return {};
    const uint8_t length = pgm_read_byte(lengths + index);
    const int8_t direction = (surface.head & 0x20) ? 1 : -1;
    const bool isRamp = feature == 1;
    const uint8_t available = isRamp && direction < 0 ? x + 1 : 32 - x;
    if (!length || length > available || (isRamp && length > y + 1)) return {};
    copyRoomPattern(isRamp ? rampSlot : beltSlot, activeRoom.tileBank, surface.tile);
    return {x, y, length, uint8_t(isRamp ? rampSlot : beltSlot), direction};
}

void rotateConveyor() {
    if (!conveyor.length) return;
    const uint8_t shift = conveyor.direction > 0 ? 2 : 6;
    ramTiles[0][beltSlot] = rotateByte(ramTiles[0][beltSlot], shift);
    ramTiles[2][beltSlot] = rotateByte(ramTiles[2][beltSlot], 8 - shift);
}

void drawHazards(bool) {
    if (!activeRoom.flashingHazards()) return;
    for (uint8_t row = 0; row < 8; ++row) ramTiles[row][hazardSlot] ^= 255;
}

void animateRoomTiles() {
    if (!(gameTick & 1)) rotateConveyor();
    if (++hazardClock == hazardToggleFrames) {
        drawHazards(true);
    } else if (hazardClock == 2 * hazardToggleFrames) {
        hazardClock = 0;
        drawHazards(false);
    }
#ifdef JSW_MOD_DATA
    if (++pickupClock == 2 * pickupToggleFrames) pickupClock = 0;
    drawRoomPickups();
#endif
}

void drawSurfaces() {
    const uint8_t *data = activeRoom.surfaceData();
    conveyor = readSurface(0, data, conveyorLengths, sizeof(conveyorLengths));
    ramp = readSurface(1, data, rampLengths, sizeof(rampLengths));
    for (uint8_t i = 0; i < conveyor.length; ++i) {
        roomTiles()[uint16_t(conveyor.y) * 32 + conveyor.x + i] = beltSlot;
    }
    for (uint8_t i = 0; i < ramp.length; ++i) {
        roomTiles()[uint16_t(ramp.y - i) * 32 + ramp.x + ramp.direction * i] = ramp.slot;
    }
}

#ifdef JSW_MOD_DATA
void drawHudGlyph(uint8_t *tile, uint8_t glyph) {
    *tile = glyph * 2;
    tile[32] = glyph * 2 + 1;
}

const uint8_t *drawPackedText(uint8_t *tile, const uint8_t *text) {
    const uint8_t first = pgm_read_byte(text);
    const uint8_t length = (first >> 3) + 1;
    const uint8_t *end = text + ((5 * (length + 1) + 7) >> 3);
    roomRecords::detail::Bits bits{text + 1, end, uint8_t(first << 5), 3};
    for (uint8_t i = 0; i < length; ++i) {
        uint8_t code;
        bits.read(5, code);
        drawHudGlyph(tile++, code);
    }
    return end;
}

void drawHudNumber(uint8_t *tile, uint8_t value) {
    drawHudGlyph(tile, 31 + value / 10);
    drawHudGlyph(tile + 1, 31 + value % 10);
}

void drawHudStats() {
    uint8_t *line = screenRam;
    memset(line, 0, 64);
    drawPackedText(line + 3, uiTextItems);
    drawHudNumber(line + 9, itemTotal);
    drawPackedText(line + 19, uiTextTime);
    drawHudNumber(line + 24, hours);
    line[26] = uiColon;
    line[58] = uiColon + 1;
    drawHudNumber(line + 27, minutes);
}

void drawLives() {
    uint8_t *tile = screenRam + livesRow * 32;
    const uint8_t frame = uiWillyTiles + 4 * livesPose;
    memset(tile, 0, 64);
    for (uint8_t i = 0; i < lives; ++i, tile += 3) {
        tile[0] = frame;
        tile[1] = frame + 1;
        tile[32] = frame + 2;
        tile[33] = frame + 3;
    }
}

void drawCursorBox(uint8_t *start, uint8_t width) {
    uint8_t *const top = start - 32;
    uint8_t *const bottom = start + 64;
    memset(top, uiCursorTiles + 1, width);
    memset(bottom, uiCursorTiles + 5, width);
    top[-1] = uiCursorTiles;
    top[width] = uiCursorTiles + 2;
    start[-1] = start[31] = start[width] = start[32 + width] = uiCursorTiles + 3;
    bottom[-1] = uiCursorTiles + 4;
    bottom[width] = uiCursorTiles + 6;
}

constexpr uint8_t demoRow = CHARACTER_ROWS - 3;
void drawDemoWalk();

void toggleDemoLabel() {
    uint8_t *tile = screenRam + demoRow * 32 + 14;
    drawPackedText(tile, *tile ? uiTextBlankWord : uiTextDemo);
}

void tickDemoMusic() {
    updateTitleMusic();
    if (++livesFrames == 3 * 16) {
        livesFrames = 0;
        toggleDemoLabel();
    }
    if (!(gameTick & 3)) drawDemoWalk();
}

void tickHud() {
    if (++clockFrames == 60 * 50) {
        clockFrames = 0;
        if (++minutes == 60) {
            minutes = 0;
            ++hours;
        }
        drawHudStats();
    }
    if (++livesFrames == 20) {
        livesFrames = 0;
        livesPose = (livesPose + 1) & 3;
        drawLives();
    }
}
#endif

void drawRoomTitle() {
    uint8_t *line = screenRam + titleRow * BYTES_PER_BUFFER_LINE;
#ifdef JSW_MOD_DATA
    memset(line - 32, 0, 128);
    drawPackedText(line + (32 - activeRoom.titleLength()) / 2, activeRoom.title);
    drawHudStats();
    if (!onTitle) drawLives();
#else
    const uint8_t first = pgm_read_byte(activeRoom.title);
    const uint8_t length = (first >> 3) + 1;
    roomRecords::detail::Bits titleBits{activeRoom.title + 1, activeRoom.tiles, uint8_t(first << 5), 3};
    for (uint8_t column = 0; column < 28; ++column) {
        uint8_t code = 0;
        if (column < length) titleBits.read(5, code);
        if (code == 0 || code == 31) line[column] = 0;
        else if (code <= 26) line[column] = hudLetter + code - 1;
        else line[column] = hudPunctuation + code - 27;
    }
    const uint8_t number = roomId + 1;
    line[29] = hudDigit + number / 10;
    line[30] = hudDigit + number % 10;
#endif
}

#ifdef JSW_MOD_DATA
__attribute__((noinline)) bool loadRoomTerrain(uint8_t id, uint8_t *destination, uint8_t slice,
                                               roomRecords::RoomView &view) {
#ifdef JSW_ROOM_BACKGROUNDS
    if (id >= roomRecordCount) return false;
#endif
    return roomRecords::loadRoom(roomRecordBytes, sizeof(roomRecordBytes),
                                 roomRecordLengths.lengths, nullptr, id, destination,
                                 32, roomHeight, slice == roomRecords::detail::wholeLayout ? 0 : 8, &view, slice);
}
#endif

bool enterRoom(uint8_t id, uint8_t x, uint8_t y) {
#ifdef JSW_MOD_DATA
    if (!loadRoomTerrain(id, roomTiles(), roomRecords::detail::wholeLayout, activeRoom)) {
#else
    if (!roomRecords::loadRoom(roomRecordBytes, sizeof(roomRecordBytes), roomRecordLengths,
                               roomTileBanks, id, roomTiles(), 32, roomHeight, 0, &activeRoom)) {
#endif
        return false;
    }
    titleLogoEnabled = gameOverSprites = false;
    loadTerrainPatterns(id, activeRoom, 0);
    copyRoomPattern(pickupSlot, activeRoom.tileBank, pgm_read_byte(activeRoom.tiles + 3));
    roomId = id;
    drawRoomTitle();
    playerX = roomEntryX = x;
    playerY = roomEntryY = y;
    jumpPhase = noJump;
    fallStatus = 0;
    airDirection = 0;
    rampMode = roomEntryRampMode = offRamp;
    ropeJump = false;
    walkingAgainstBelt = false;
    arrowTick = arrowWarningFrames = 0;
    loadRope();
    loadGuardians();
    drawSurfaces();
    if (hazardClock >= hazardToggleFrames) drawHazards(true);
    drawRoomPickups();
    return true;
}

#ifdef JSW_MOD_DATA
void slideRoom(uint8_t direction, uint8_t target) {
    const bool vertical = direction & 2;
    if (vertical && !onTitle) {
        airTone = 0;
        setPWMChannelFreq(1, 0);
    }
    const bool positive = !(direction & 1);
    const uint8_t steps = vertical ? 16 : 32;
    const uint8_t delta = vertical ? 32 : 1;
    uint8_t *const map = roomTiles();
    uint8_t *const shiftTo = map + (positive ? delta : 0);
    const uint8_t *const shiftFrom = map + (positive ? 0 : delta);
    uint8_t *const edge = map + (positive ? 0 : vertical ? 480 : 31);
    ropeLines = 0;
    resetSprites();
    processFrame();
    roomRecords::RoomView incoming;
    for (uint8_t step = 0; step < steps; ++step) {
        memmove(shiftTo, shiftFrom, 512 - delta);
        const uint8_t slice = (positive ? steps - 1 - step : step) + (vertical ? 32 : 0);
        if (!loadRoomTerrain(target, edge, slice, incoming)) return;
        if (!step) loadTerrainPatterns(target, incoming, 8);
        if (!onTitle) updateGameMusic(startingLives - lives);
        waitFrame();
        if (onTitle) {
            tickDemoMusic();
            ++gameTick;
            readInput();
            if (!NOTHING_PRESSED) return;
        }
    }
}
#endif

void settleUpwardEntry();

// A self-exit in these fixtures marks a closed edge.
bool takeExit(uint8_t direction, uint8_t exitX) {
    const uint8_t target = activeRoom.exitRoom(direction);
    if (target == roomId) return false;
    const uint8_t x = direction == 0 ? rightEntryX : direction == 1 ? 0 : exitX;
    const uint8_t y = direction == 2 ? maxY : direction == 3 ? 0 : playerY;
#ifdef JSW_MOD_DATA
    if (target >= roomRecordCount) return false;
    slideRoom(direction, target);
#endif
    if (!enterRoom(target, x, y)) return false;
    if (direction == 2) {
        settleUpwardEntry();
        roomEntryY = playerY;
        roomEntryRampMode = rampMode;
    }
    return true;
}

bool takeExit(uint8_t direction) {
    return takeExit(direction, playerX);
}

void newGame() {
#ifdef JSW_MOD_DATA
    lives = startingLives;
    endingState = playing;
    gameMusicStep = gameNoteFrames = pickupClock = ropeGameTick = 0;
    hours = startHour;
    minutes = clockFrames = livesFrames = livesPose = 0;
#endif
    for (uint8_t &byte : picked) byte = 0;
    itemTotal = gameTick = effectTicks = hazardClock = deathFrames = 0;
    facing = 1;
    jumpLocked = false;
    clearTileMap(0);
    resetSprites();
    enterRoom(startRoomId, spawnX, spawnY);
#ifndef JSW_MOD_DATA
    for (uint8_t slot = 0; slot < playerSlot; ++slot) setSpriteDef(slot, 1, noMask);
#endif
    setSpriteDef(playerSlot, 0, noMask);
}

#ifndef JSW_MOD_DATA
void drawTitleText(uint8_t *tile, const char *text) {
    while (const uint8_t letter = pgm_read_byte(text++)) {
        *tile++ = letter == ' ' ? 0 : hudLetter + letter - 'A';
    }
}
#endif

void showTitle(bool restartMusic = true) {
    onTitle = true;
    gameOverSprites = false;
#ifdef JSW_MOD_DATA
    ropeLines = 0;
    if (restartMusic) {
        titleNote = titleFrames = 0;
        setPWMChannelBaseSetting(1, FREQ1024);
    }
#endif
    clearTileMap(0);
    resetSprites();
    const uint8_t *source = titleLogoEarlyMap;
    constexpr uint8_t left = (BYTES_PER_RASTER - titleLogoColumns) / 2;
    uint8_t *line = screenRam + titleLogoTopRow * BYTES_PER_BUFFER_LINE + left;
    for (uint8_t row = 0; row < titleLogoRows; ++row) {
        if (row == titleLogoEarlyRows) {
#ifdef JSW_MOD_DATA
            source = roomRecordLengths.titleMap;
#else
            source = titleLogoLateMap;
#endif
        }
        uint8_t column = 0;
        while (column < titleLogoColumns) {
            const uint8_t code = pgm_read_byte(source++);
            if (code & 128) column += code & 127;
            else line[column++] = code;
        }
        line += BYTES_PER_BUFFER_LINE;
    }
    titleLogoEnabled = true;
#ifndef JSW_MOD_DATA
    drawTitleText(screenRam + titleMenuRow * BYTES_PER_BUFFER_LINE + 10, PSTR("PRESS START"));
#endif
}

#ifdef JSW_MOD_DATA
void placeActors(bool advance);

constexpr uint8_t gameOverTextY = (roomTop + 7) * 8;
constexpr uint8_t legSlot = 1;

void drawGameOverLegRow(uint8_t row) {
    uint8_t *tile = screenRam + uint16_t(row) * 32 + (bootX >> 3);
    tile[0] = legSlot;
    tile[1] = legSlot + 1;
}

void drawGameOverWords(bool showGame, bool showOver) {
    for (uint8_t i = 0; i < 4; ++i) {
        processedSprite[3 + i].xByte = (i < 2 ? showGame : showOver)
            ? 10 + 2 * i + (i >= 2 ? 4 : 0) : 32;
    }
}

void positionGameOverBoot(uint8_t y) {
    drawGameOverLegRow(y >> 3);
    spriteData[bootSlot].y = y;
    processedSprite[bootSlot].yLine = y;
    if (y + 16 > bootRestY) {
        const uint8_t hidden = y + 16 - bootRestY;
        memset(processedSprite[1].sData, 0, hidden);
        memset(processedSprite[1].sData + 16, 0, hidden);
    }
}

void showGameOver() {
    gameOverSprites = true;
    ropeLines = 0;
    resetSprites();
    memset(roomTiles(), 0, roomHeight * 32);
    for (auto &slice : ramTiles) {
        slice[0] = 0;
        slice[legSlot] = modLegLeft;
        slice[legSlot + 1] = modLegRight;
    }
    drawGameOverLegRow(roomTop);
    drawGameOverLegRow(roomTop + 1);
    setSpriteDef(0, modBarrelSprite, noMask);
    setSpritePos(0, bootX, bootRestY + 16);
    setSpriteDef(1, 0, noMask);
    setSpritePos(1, bootX, bootRestY);
    setSpriteDef(bootSlot, modBootSprite, noMask);
    setSpritePos(bootSlot, bootX, bootStartY);
    prepareRopeDots();
    processSprites();
    const char *letters = PSTR("GAMEOVER");
    for (uint8_t i = 0; i < 4; ++i) {
        ProcessedSprite &sprite = processedSprite[3 + i];
        sprite.yLine = gameOverTextY;
        for (uint8_t column = 0; column < 2; ++column) {
            const uint8_t tile = 2 * (pgm_read_byte(letters++) - 'A' + 1);
            for (uint8_t y = 0; y < 16; ++y) {
                sprite.sData[column * 16 + y] =
                    pgm_read_byte(tileData + uint16_t(y & 7) * uiTileStride + tile + (y >> 3));
            }
        }
    }
    drawGameOverWords(true, false);
    positionGameOverBoot(bootStartY);
    gameTick = 0;
    setPWMChannelFreq(0, 0);
    setPWMChannelFreq(1, 240);
}

void collapseRoom() {
    uint8_t *row = roomTiles();
    for (uint8_t y = 0; y < roomHeight; ++y, row += 32) {
        memmove(row + 1, row, 15);
        memmove(row + 16, row + 17, 15);
        row[0] = row[31] = 0;
    }
}

void updateDeath() {
    if (deathFrames > 5) collapseRoom();
    setPWMChannelFreq(1, (22 - deathFrames) * 12);
    if (--deathFrames) return;
    if (!lives) {
        showGameOver();
        return;
    }
    const RampMode entryMode = roomEntryRampMode;
    enterRoom(roomId, roomEntryX, roomEntryY);
    rampMode = roomEntryRampMode = entryMode;
    placeActors(false);
}
#endif

uint8_t tileAt(uint8_t x, uint8_t y) {
    return roomTiles()[uint16_t(y >> 3) * 32 + (x >> 3)];
}

bool wallColumn(uint8_t x, uint8_t y) {
    const uint8_t wall = wallSlot;
    return wall && (tileAt(x, y) == wall || tileAt(x, y + 7) == wall ||
                    tileAt(x, y + 8) == wall || tileAt(x, y + 15) == wall);
}

bool rowHasTile(uint8_t x, uint8_t y, uint8_t tile) {
#ifdef JSW_MOD_DATA
    const uint8_t left = playerTileX(x);
    return tile && (tileAt(left, y) == tile || tileAt(left + 8, y) == tile);
#else
    return tileAt(x, y) == tile || tileAt(x + 7, y) == tile ||
           tileAt(x + 8, y) == tile || tileAt(x + 15, y) == tile;
#endif
}

bool onConveyor(uint8_t x, uint8_t feetY) {
    const uint8_t column = x >> 3;
    return conveyor.length && feetY == conveyor.y * 8 &&
           column + 1 >= conveyor.x && column < conveyor.x + conveyor.length;
}

int16_t rampTop(uint8_t centerX) {
    int8_t step = int8_t(centerX >> 3) - ramp.x;
    if (ramp.direction < 0) step = -step;
    if (uint8_t(step) >= ramp.length) return -1;
    return uint8_t((ramp.y - step) * 8);
}

uint8_t rampFootX(uint8_t x) {
#ifdef JSW_MOD_DATA
    return ramp.direction < 0 ? x : x + 8;
#else
    return x + 8;
#endif
}

bool rampSupport(uint8_t x, uint8_t feetY);

uint8_t slopeOffset(uint8_t x) {
    const uint8_t phase = x & 6;
    return ramp.direction > 0 ? 6 - phase : phase;
}

uint8_t drawnPlayerY() {
    return rampMode == onSlope ? playerY + slopeOffset(playerX) : playerY;
}

bool solidFootRow(uint8_t x, uint8_t y) {
    if (y >= 128) return false;
    if (onConveyor(x, y & 0xf8)) return true;
    const uint8_t floor = floorSlot;
    const uint8_t wall = wallSlot;
    const uint8_t left = tileAt(playerTileX(x), y);
    const uint8_t right = tileAt(playerTileX(x) + 8, y);
    return (left && (left == floor || left == wall)) ||
           (right && (right == floor || right == wall));
}

bool flatSupport(uint8_t x, uint8_t feetY) {
    return !(feetY & 7) && solidFootRow(x, feetY);
}

bool rampSupport(uint8_t x, uint8_t feetY) {
    const int8_t step = int8_t(ramp.y) - int8_t(feetY >> 3);
    if (uint8_t(step) >= ramp.length) return false;
    const uint8_t column = ramp.x + ramp.direction * step;
    return uint8_t(column - (x >> 3)) <= 1;
}

bool supported() {
    const uint8_t feetY = playerY + 16;
    return flatSupport(playerX, feetY) ||
           ((rampMode == throughRamp || !(feetY & 7)) && rampSupport(playerX, feetY));
}

bool moveHorizontal(int8_t direction, bool followSlope) {
    if (!direction) return false;
    const int16_t nextX = int16_t(playerX) + 2 * direction;
    if (nextX < 0 || nextX > maxX) {
        const uint8_t phase = jumpPhase;
        const int8_t momentum = airDirection;
        const bool fromRope = ropeJump;
        if (!takeExit(direction < 0 ? 0 : 1)) return false;
        jumpPhase = phase;
        airDirection = momentum;
        ropeJump = fromRope;
        walkingAgainstBelt = direction == -conveyor.direction &&
                             (direction < 0 ? PRESSING_LEFT : PRESSING_RIGHT) &&
                             onConveyor(playerX, playerY + 16);
        return true;
    }
    uint8_t nextY = playerY;
    const uint8_t feetY = playerY + 16;
    // An uphill step from an offset landing keeps the current foot row
    // until both feet clear that ramp tile or meet the slope at the same height.
    const bool walkThrough = rampMode >= offsetLanding;
    const bool ridingRamp = rampMode == onSlope;
    const bool flatAhead = followSlope && rampMode == offRamp && flatSupport(nextX, feetY);
    const int16_t nextRamp = followSlope ? rampTop(rampFootX(nextX)) : -1;
    if (followSlope && !walkThrough) {
        if (playerY == 0 && nextRamp == 8 && rampMode == onSlope) return takeExit(2, nextX);
        const int16_t rise = nextRamp - (playerY + 16);
        if (nextRamp >= 16 && rise >= -8 && rise <= 8 && (rise < 0 || !flatAhead) &&
            (direction == ramp.direction || rise >= 0)) {
            nextY = nextRamp - 16;
        } else if (nextRamp < 0 && ridingRamp && direction == -ramp.direction &&
                   (feetY == maxY + 8 ||
                    (!flatSupport(nextX, feetY) && flatSupport(nextX, feetY + 8)))) {
            // The last ramp tile can pierce the bottom floor. Walk below
            // that row so a neighbouring floor tile cannot catch Willy.
            nextY += 8;
        }
    }
    const uint8_t wall = wallSlot;
#ifdef JSW_MOD_DATA
    const uint8_t lead = playerTileX(nextX) + (direction > 0 ? 8 : 0);
#else
    const uint8_t lead = nextX + (direction > 0 ? 15 : 0);
#endif
    if (wallColumn(lead, nextY) ||
        (nextY < playerY && rowHasTile(nextX, nextY, wall)) ||
        (nextY > playerY && rowHasTile(nextX, nextY + 15, wall))) {
        return false;
    }
    if (followSlope && !onConveyor(playerX, feetY)) {
        walkingAgainstBelt = direction == -conveyor.direction && onConveyor(nextX, nextY + 16);
    }
    playerX = nextX;
    playerY = nextY;
    rampMode = offRamp;
    if (followSlope && (!flatAhead || playerY + 16 < feetY) && rampSupport(playerX, playerY + 16)) {
        // At the crest the trailing foot can still overlap the last ramp
        // tile, even though the leading foot has reached the platform.
        if (!(ridingRamp && direction == ramp.direction && nextRamp < 0 &&
              flatSupport(playerX, playerY + 16))) {
            rampMode = onSlope;
            if (walkThrough) {
                // A trailing foot can keep Willy supported, but cannot put
                // him back on the diagonal after his leading foot clears it.
                const uint8_t alignedFeetY = feetY & 0xf8;
                if (nextRamp == alignedFeetY && (feetY & 7) == slopeOffset(nextX)) {
                    playerY = alignedFeetY - 16;
                } else {
                    rampMode = throughRamp;
                }
            }
        }
    }
    return false;
}

bool landOnSupport() {
    const uint8_t feetY = playerY + 16;
    const bool rampBeneath = (!airDirection || jumpPhase == noJump) &&
                             !(feetY & 7) && rampSupport(playerX, feetY);
    const bool flatBeneath = flatSupport(playerX, feetY);
    if (!rampBeneath && !flatBeneath) return false;
    fallStatus = !JSW_TEST_INVULNERABLE && fallStatus >= fatalFall ? fatalLanding : 0;
    rampMode = rampBeneath && !flatBeneath ? onSlope : offRamp;
    jumpPhase = noJump;
    walkingAgainstBelt = airDirection && airDirection == -conveyor.direction &&
                         onConveyor(playerX, feetY);
    airDirection = 0;
    ropeJump = false;
    return true;
}

void settleUpwardEntry() {
    // Start with the two rows at the bottom edge. Follow a continuous
    // floor up to its surface without snapping to a separate platform.
    uint8_t floorY = maxY + 8;
    if (!flatSupport(playerX, floorY) && !rampSupport(playerX, floorY)) floorY -= 8;
    if (!flatSupport(playerX, floorY) && !rampSupport(playerX, floorY)) return;
    while (floorY > 16 &&
           (flatSupport(playerX, floorY - 8) || rampSupport(playerX, floorY - 8))) floorY -= 8;
    playerY = floorY - 16;
    landOnSupport();
}

bool leaveRopeAtCeiling() {
    if (takeExit(2)) return true;
    playerY = maxY;
    while (playerY >= 8 && flatSupport(playerX, playerY + 8)) playerY -= 8;
    ropeGrip = noGrip;
    ropeCooldown = ropeReleaseDelay;
    ropeJump = false;
    jumpPhase = noJump;
    airDirection = 0;
    return true;
}

bool moveVertical(int8_t speed) {
    const int8_t direction = speed < 0 ? -1 : 1;
    uint8_t steps = speed < 0 ? -speed : speed;
    while (steps--) {
        const int16_t next = int16_t(playerY) + direction;
        if (next < 0 || next > maxY) {
            if (direction < 0 && ropeJump) return leaveRopeAtCeiling();
            const uint8_t falling = fallStatus;
            if (takeExit(direction < 0 ? 2 : 3)) {
                if (direction > 0) fallStatus = falling;
                return true;
            }
            jumpPhase = noJump;
            ropeJump = false;
            break;
        }
        if (direction > 0) {
            if (landOnSupport()) return false;
        } else if (rowHasTile(playerX, next, wallSlot)) {
#ifdef JSW_MOD_DATA
            // A diagonal jump can still clear the obstruction sideways.
            if (airDirection) break;
#endif
            jumpPhase = noJump;
            airDirection = 0;
            ropeJump = false;
            fallStatus = ledgeFall;
            break;
        }
        playerY = next;
    }
    if (speed > 0) landOnSupport();
    return false;
}

void beginJump(int8_t direction) {
    playerY &= 0xf8;
    jumpLocked = true;
    jumpPhase = 0;
    fallStatus = 0;
    airDirection = direction;
    rampMode = offRamp;
}

void fallStep() {
    if (!fallStatus) fallStatus = ledgeFall;
    if (++fallStatus == 16) fallStatus = fatalFall;
    moveVertical(4);
}

bool jumpHeadroom() {
    return playerY == 0 || !rowHasTile(playerX, playerY - 1, wallSlot);
}

void movePlayer(int8_t horizontal, bool jump) {
    bool walkedIntoJump = false;
    if (!jump) jumpLocked = false;
    if (jumpPhase == noJump && supported()) {
        if (fallStatus) {
            landOnSupport();
            if (fallStatus == fatalLanding) return;
        }
        if (rampMode == offRamp && rampTop(rampFootX(playerX)) == playerY + 16 &&
            !flatSupport(playerX, playerY + 16)) rampMode = onSlope;
        const int8_t belt = onConveyor(playerX, playerY + 16) ? conveyor.direction : 0;
        int8_t step = 0;
        if (belt) {
            if (walkingAgainstBelt && horizontal == -belt) {
                step = facing = horizontal;
            } else if (walkingAgainstBelt || facing == belt) {
                walkingAgainstBelt = false;
                step = facing = belt;
            } else if (horizontal != -belt) {
                facing = belt;
            }
        } else {
            walkingAgainstBelt = false;
            if (horizontal) {
                if (facing == horizontal) step = horizontal;
                else facing = horizontal;
            }
        }

        const bool wantsJump = jump && !jumpLocked;
        bool launch = wantsJump && jumpHeadroom();
        if (!launch) {
            if (moveHorizontal(step, true)) return;
            launch = walkedIntoJump = wantsJump && step && jumpHeadroom();
            if (!launch && supported()) return;
        }
        if (launch) {
#ifdef JSW_MOD_DATA
            beginJump(belt ? step : horizontal);
#else
            beginJump(step);
#endif
        }
    }

    if (jumpPhase == noJump) {
        fallStep();
        return;
    }
#ifdef JSW_MOD_DATA
    const int8_t speed = -4 + (jumpPhase >> 1);
#else
    // Manic Miner's first tick includes a one-pixel lift plus velocity -4.
    const int8_t speed = jumpPhase == 0 ? -5 : -4 + (jumpPhase >> 1);
#endif
    ++jumpPhase;
    if (moveVertical(speed) || jumpPhase == noJump) return;
    if (!walkedIntoJump) moveHorizontal(airDirection, false);
    // Judge the ramp at the final position of this jump tick. At exact
    // contact, the draw offset replaces the fractional Y without moving Willy.
    if (speed >= 0 && airDirection && rampSupport(playerX, playerY + 16)) {
        const uint8_t offset = playerY & 7;
        const uint8_t diagonal = slopeOffset(playerX);
        if (offset >= diagonal) {
            rampMode = throughRamp;
            if (offset == diagonal && rampTop(rampFootX(playerX)) == ((playerY + 16) & 0xf8)) {
                playerY &= 0xf8;
                rampMode = onSlope;
            }
            airDirection = 0;
            jumpPhase = noJump;
            return;
        }
    }
    if (jumpPhase == 18) {
        jumpPhase = noJump;
        fallStatus = jumpFall;
    }
}

void moveOnRope(int8_t horizontal, bool jump) {
    if (jump && !jumpLocked) {
        // The jump itself owns this tick's horizontal step.
        ropeGrip = noGrip;
        ropeCooldown = ropeReleaseDelay;
        ropeJump = true;
        beginJump(facing);
        movePlayer(0, true);
        return;
    }
    if (horizontal != ropeClimbKey) {
        ropeClimbKey = horizontal;
        if (horizontal) facing = horizontal;
    }
    if (horizontal == -ropeTravel) {
        if (ropeGrip == 0) {
            leaveRopeAtCeiling();
            return;
        }
        --ropeGrip;
    } else if (horizontal == ropeTravel) {
        if (ropeGrip == ropeSegments) {
            placeRopeRider();
            ropeGrip = noGrip;
            ropeCooldown = ropeReleaseDelay;
            fallStep();
            return;
        }
        ++ropeGrip;
    }
    placeRopeRider();
}

uint16_t spriteRow(uint8_t definition, uint8_t row) {
    const uint8_t *data = spriteDef + uint16_t(definition) * 32 + row * 2;
    return (uint16_t(pgm_read_byte(data)) << 8) | pgm_read_byte(data + 1);
}

uint8_t playerGraphic(uint8_t x) {
    const uint8_t phase = (x & 6) >> 1;
#ifdef JSW_MOD_DATA
    const uint8_t frame = phase + (facing < 0 ? 4 : 0);
#ifdef JSW_PIG_ROOM
    if (roomId == JSW_PIG_ROOM) return pgm_read_byte(&guardianFrames[JSW_PIG_PAGE][frame]);
#endif
    return frame;
#else
    if (!phase) return facing < 0 ? 2 : 0;
    return willyOffsetGraphics + phase - 1 + (facing < 0 ? 3 : 0);
#endif
}

// Use the original opaque bits before the engine composites sprite backgrounds.
bool spritesTouch(const SpriteData &first, const SpriteData &second) {
    if (first.defIX == 255 || second.defIX == 255) return false;
    const int16_t dx = int16_t(second.x) - first.x;
    const int16_t dy = int16_t(second.y) - first.y;
    if (dx <= -16 || dx >= 16 || dy <= -16 || dy >= 16) return false;
    const int8_t top = dy > 0 ? dy : 0;
    const int8_t bottom = dy < 0 ? 16 + dy : 16;
    for (int8_t row = top; row < bottom; ++row) {
        const uint16_t other = spriteRow(second.defIX, row - dy);
        const uint16_t aligned = dx >= 0 ? other >> dx : uint16_t(other << -dx);
        if (spriteRow(first.defIX, row) & aligned) return true;
    }
    return false;
}

bool arrowTouchesWilly(const SpriteData &willy, const SpriteData &arrow) {
    const int16_t dx = int16_t(arrow.x) - willy.x;
    const int16_t row = int16_t(arrow.y) + arrowShaftRow - willy.y;
    if (dx <= -8 || dx >= 16 || row < 0 || row >= 16) return false;
    const uint16_t shaft = dx >= 0 ? (uint16_t(0xff00) >> dx) : uint16_t(0xff00 << -dx);
    return (spriteRow(willy.defIX, row) & shaft) != 0;
}

bool isArrowEntity(uint8_t type) {
    return type == ropeArrowEntity || type == ropeLeftArrowEntity || actorKind(type) == 4;
}

bool leftwardArrow(uint8_t type) {
    const uint8_t *definition = actorDefinition(type);
    return definition ? !(pgm_read_byte(definition + actorFlags) & movingRight)
                      : type == ropeLeftArrowEntity;
}

uint8_t arrowColumn(uint8_t type) {
    const uint8_t *definition = actorDefinition(type);
    const bool left = leftwardArrow(type);
    const uint8_t initial = definition ? pgm_read_byte(definition + actorInitialColumn) : (left ? 28 : 208);
    return left ? initial - arrowTick : initial + arrowTick;
}

void advanceArrows() {
    ++arrowTick;
    for (uint8_t entity = 0; entity < activeRoom.guardianCount; ++entity) {
        const uint8_t type = pgm_read_byte(activeRoom.guardians + 2 * entity);
        if (isArrowEntity(type) && arrowColumn(type) == (leftwardArrow(type) ? 44 : 244)) {
            arrowWarningFrames = 8;
        }
    }
}

bool touchesHazard(uint8_t x, uint8_t y) {
    const uint8_t column = x >> 3;
    const uint8_t graphic = playerGraphic(x);
    const uint8_t hazard = hazardSlot;
    if (!hazard) return false;
    // Flash is cosmetic. Keep the same opaque collision mask in both phases.
    const uint8_t visibleHazard = hazard;
    if (y < maxY && !(y & 7) && rowHasTile(x, y + 16, visibleHazard)) return true;
    for (uint8_t row = 0; row < 16; ++row) {
        const uint8_t py = y + row;
        const uint8_t *tiles = roomTiles() + uint16_t(py >> 3) * 32 + column;
        if (tiles[0] != visibleHazard && tiles[1] != visibleHazard) continue;
        const uint8_t mask = ramTiles[py & 7][hazard];
        const uint16_t hazardRow = (tiles[0] == visibleHazard ? uint16_t(mask) << 8 : 0) |
                                   (tiles[1] == visibleHazard ? mask : 0);
        if (spriteRow(graphic, row) & hazardRow) return true;
    }
    return false;
}

void collectItems() {
    uint8_t next = 0;
    uint16_t cell;
    for (uint8_t id; (id = nextRoomPickup(next, cell)) != itemCapacity;) {
        const uint16_t x = (cell & 31) * 8, y = (cell >> 5) * 8;
        if (uint16_t(playerX) + 16 <= x || x + 8 <= playerX ||
            playerY + 16 <= y || y + 8 <= playerY) continue;
        picked[id >> 3] |= 1 << (id & 7);
#ifdef JSW_MOD_DATA
        roomTiles()[cell] = 0;
#else
        roomTiles()[cell] = 0;
#endif
#ifdef JSW_MOD_DATA
        ++itemTotal;
        drawHudStats();
#else
        screenRam[3 * BYTES_PER_BUFFER_LINE + 12 + itemTotal++] = meterTile;
#endif
        effectTicks = 6;
    }
}

void placeActors(bool advance = false) {
    for (uint8_t slot = 0; slot < playerSlot; ++slot) {
#ifdef JSW_MOD_DATA
        resetSprite(slot);
#else
        if (activeRoom.guardianCount || roomId >= verticalLabRoom) {
            resetSprite(slot);
            continue;
        }
        const uint8_t phase = ((gameTick >> 3) + slot * 7 + roomId * 5) & 31;
        const uint8_t travel = phase < 16 ? phase : 31 - phase;
        const uint8_t x = 9 + (slot & 3) * 64 + travel * 2;
        const uint8_t y = roomTop * 8 + 16 + (slot >> 2) * 48;
        setSpriteDef(slot, horizontalGuardianGraphics + ((x & 6) >> 1) + (phase < 16 ? 4 : 0), noMask);
        setSpritePos(slot, x & 0xf8, y);
#endif
    }
    uint8_t slot = 0;
    if (activeRoom.guardianCount) {
        for (uint8_t entity = 0; entity < activeRoom.guardianCount; ++entity) {
            const uint8_t *record = activeRoom.guardians + 2 * entity;
            const uint8_t type = pgm_read_byte(record);
            const uint8_t parameter = pgm_read_byte(record + 1);
            if (type == ropeEntity || type == ropeHeightEntity || type == ropeAnchorYEntity) continue;
            if (isArrowEntity(type)) {
                const uint8_t column = arrowColumn(type);
                if (column < 32) {
                    const uint8_t shaftY = actorDefinition(type) ? roomTop * 8 + (parameter >> 1) : ropeScreenY + parameter;
                    setSpritePos(slot, column * 8, shaftY - arrowShaftRow);
                    setSpriteDef(slot, leftwardArrow(type) ? leftArrowGraphic : rightArrowGraphic, noMask);
                }
            } else if (isMovingGuardian(type)) {
                placeMovingGuardian(slot, type, parameter, advance);
            }
#ifndef JSW_MOD_DATA
            else {
                const uint8_t phase = (gameTick >> 3) & 15;
                const uint8_t travel = phase < 8 ? phase : 15 - phase;
                setSpritePos(slot, (parameter + travel) & 0xf8, roomTop * 8 + 16);
                setSpriteDef(slot, 1, noMask);
            }
#endif
            ++slot;
        }
    }
#ifdef JSW_MOD_DATA
    if (activeRoom.hasMaria() && itemTotal < endingPickupGoal) {
        const int16_t height = int16_t(modMariaFloorY) - playerY;
        const uint8_t pose = height >= 16 ? 2 : height >= 8 ? 1 : 0;
        setSpriteDef(slot, modMariaGraphic + pose, noMask);
        setSpritePos(slot, 14 * 8, (roomTop + 11) * 8);
    } else if (activeRoom.hasToilet()) {
        const uint8_t pair = endingState == atToilet ? 2 : 0;
        setSpriteDef(slot, modToiletGraphic + pair + ((gameTick >> 4) & 1), noMask);
        setSpritePos(slot, toiletX, roomTop * 8 + toiletY);
    }
    if (onTitle || endingState == atToilet) {
        resetSprite(playerSlot);
        return;
    }
#endif
    setSpriteDef(playerSlot, playerGraphic(playerX), noMask);
    setSpritePos(playerSlot, playerTileX(playerX), roomTop * 8 + drawnPlayerY());
}

void advanceRoomActors() {
    if (ropeLines) {
        advanceRope();
#ifdef JSW_MOD_DATA
        if (++ropeGameTick == 2 * ropeHalfSwingTicks) ropeGameTick = 0;
#endif
    }
    if (activeRoom.guardianCount) advanceArrows();
}

void updateRoom() {
    ++gameTick;
    animateRoomTiles();
}

void updateActors() {
    const uint8_t startRoom = roomId;
    advanceRoomActors();
#ifdef JSW_MOD_DATA
    const bool moveWilly = !(gameTick & 2);
#ifdef JSW_ENDING_ROUTE
    if (endingState == playing && activeRoom.hasMaria() && itemTotal >= endingPickupGoal &&
        playerX < bedEndX && playerY == bedStandingY && supported() && ropeGrip == noGrip) {
        endingState = runningToToilet;
#ifndef JSW_ENDING_STRAIGHT
        endingHop = 0;
#endif
    }
    if (endingState != playing) {
        if (endingState == runningToToilet && moveWilly) {
            int8_t direction = 0;
            if (activeRoom.hasToilet()) {
                direction = int8_t(playerX < toiletX) - int8_t(playerX > toiletX);
#ifdef JSW_ENDING_STRAIGHT
            } else {
                direction = JSW_ENDING_STRAIGHT;
#else
            } else if (endingHop < modEndingHops) {
                const uint8_t directions = pgm_read_byte(modEndingDirections + (endingHop >> 3));
                direction = (directions >> (endingHop & 7)) & 1 ? 1 : -1;
#endif
            }
            if (direction) facing = direction;
            movePlayer(direction, false);
#ifndef JSW_ENDING_STRAIGHT
            if (roomId != startRoom) ++endingHop;
#endif
            if (fallStatus == fatalLanding) fallStatus = 0;
            if (activeRoom.hasToilet() && playerX == toiletX &&
                playerY + 16 > toiletY && playerY < toiletY + 16) {
                endingState = atToilet;
                gameTick = 0;
            }
        }
        placeActors(roomId == startRoom);
        return;
    }
#endif
#else
    constexpr bool moveWilly = true;
#endif
    const int8_t horizontal = int8_t(PRESSING_RIGHT) - int8_t(PRESSING_LEFT);
    if (ropeGrip != noGrip) {
        if (moveWilly) moveOnRope(horizontal, PRESSING_A);
        else placeRopeRider();
    } else {
        if (moveWilly) movePlayer(horizontal, PRESSING_A);
        if (ropeLines && fallStatus != fatalLanding) {
            grabRope();
            if (ropeGrip != noGrip) fallStatus = 0;
        }
    }
    placeActors(roomId == startRoom);
#if !JSW_TEST_INVULNERABLE
    bool died = fallStatus == fatalLanding || touchesHazard(playerX, drawnPlayerY());
    for (uint8_t slot = 0; slot < playerSlot && !died; ++slot) {
        const SpriteData &actor = spriteData[slot];
#ifdef JSW_MOD_DATA
        if (actor.defIX == modToiletGraphic || actor.defIX == modToiletGraphic + 1) continue;
#endif
        if (actor.defIX == rightArrowGraphic || actor.defIX == leftArrowGraphic) {
            died = arrowTouchesWilly(spriteData[playerSlot], actor);
        } else {
            died = spritesTouch(spriteData[playerSlot], actor);
        }
    }
    if (died) {
#ifdef JSW_MOD_DATA
        --lives;
        deathFrames = 21;
        effectTicks = arrowWarningFrames = ropeLines = 0;
        resetSprites();
        drawLives();
        setPWMChannelFreq(0, 0);
#else
        const RampMode entryMode = roomEntryRampMode;
        enterRoom(roomId, roomEntryX, roomEntryY);
        rampMode = roomEntryRampMode = entryMode;
        effectTicks = 0;
        deathFrames = 21;
        placeActors();
#endif
    } else
#endif
    {
        collectItems();
    }

}

#ifdef JSW_MOD_DATA
#include "menu.h"
#endif

void updateGame() {
#ifdef JSW_MOD_DATA
    if (handleMenu()) return;
#else
    if (onTitle) {
        if (!(PRESSED_START || PRESSED_OPTION || PRESSED_B || PRESSED_UP || PRESSED_DOWN)) {
            updateTitleMusic();
            return;
        }
        onTitle = false;
        setPWMChannelFreq(1, 0);
        setPWMChannelBaseSetting(1, FREQ64);
        if (!PRESSED_START) newGame();
    }
#endif
    if (PRESSED_START) newGame();
#ifdef JSW_MOD_DATA
    if (deathFrames) {
        updateDeath();
        return;
    }
    if (!lives) {
        const uint8_t y = spriteData[bootSlot].y;
        if (y < bootRestY) {
            const uint8_t next = y + 2;
            positionGameOverBoot(next);
            setPWMChannelFreq(1, next < bootRestY ? 240 - 2 * (next - bootStartY) : 0);
            if (next == bootRestY) {
                drawGameOverWords(true, true);
                gameTick = 0;
            } else if (++gameTick % 5 == 0) {
                const bool gameVisible = processedSprite[3].xByte != 32;
                drawGameOverWords(!gameVisible, gameVisible);
            }
        } else if (++gameTick == 250) {
            menuChoice = 0;
            showTitle();
        }
        return;
    }
#endif
#ifndef JSW_MOD_DATA
    if (PRESSED_OPTION) enterRoom(verticalLabRoom, labStartX, labStartY);
    if (PRESSED_B) enterRoom(guardianLabRoom, labStartX, labStartY);
    if (PRESSED_UP) enterRoom(ropeCapacityLabRoom, labStartX, labStartY);
    if (PRESSED_DOWN) {
        enterRoom(rampOverlapLabRoom, 80, 40);
        facing = 1;
    }
#endif
    if (!PRESSING_A) jumpLocked = false;
    if (!(gameTick & 1)) updateActors();
#ifdef JSW_MOD_DATA
    if (deathFrames) return;
    tickHud();
    if (hours == deadlineHour) {
        lives = ropeLines = 0;
        resetSprites();
        memset(roomTiles(), 0, roomHeight * BYTES_PER_BUFFER_LINE);
        drawLives();
        showGameOver();
        return;
    }
    updateGameMusic(startingLives - lives);
#endif
    updateGameAudio();

    if (effectTicks) --effectTicks;
    if (arrowWarningFrames) --arrowWarningFrames;
    updateRoom();
}
