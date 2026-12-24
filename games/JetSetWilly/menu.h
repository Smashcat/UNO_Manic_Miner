#pragma once

extern "C" uint8_t readSaveByte(uint8_t address);
extern "C" void readSaveRecord(void *destination, uint8_t size);
extern "C" void updateSaveByte(uint8_t address, uint8_t value);

constexpr uint8_t musicAddress = 15;
constexpr uint8_t saveAddress = JSW_EEPROM_SAVE_ADDRESS;
struct SaveState {
    uint16_t tag;
    uint8_t room, x, y, lifeCount, mode, elapsedHours, elapsedMinutes;
    uint8_t items[sizeof(picked)];
};
static_assert(saveAddress + sizeof(SaveState) <= 256, "Save record must stay in EEPROM page zero");
uint8_t menuChoice;
bool paused;
bool titleInputLocked;
#ifdef JSW_DEMO_ROUTE_LENGTH
uint8_t demoRouteStep;
#else
uint8_t previousDemoRoom;
uint8_t demoRandom = 0xa5;
#endif
constexpr uint8_t menuStatusRow = livesRow + 3;
SaveState pendingSave;
uint8_t saveStep, savedFrames;

__attribute__((noinline)) void clearSaveStatus() {
    memset(screenRam + menuStatusRow * 32, 0, 64);
}

void readMusicSetting() {
    while (EECR & _BV(EEPE)) {}
    musicOn = readSaveByte(musicAddress) != 0;
}

// If we change this layout the save data will be corrupt, so would need to clear it. Don't want to waste space on that though, so just hope for the best!
void saveRun() {
    pendingSave.tag = modSaveTag;
    pendingSave.room = roomId;
    pendingSave.x = roomEntryX;
    pendingSave.y = roomEntryY;
    pendingSave.lifeCount = lives;
    pendingSave.mode = roomEntryRampMode;
    pendingSave.elapsedHours = hours - startHour;
    pendingSave.elapsedMinutes = minutes;
    memcpy(pendingSave.items, picked, sizeof(picked));
    saveStep = 1;
}

// updateGame runs after waitFrame, when rastering has finished. EEARL and
// EEDR are raster scratch registers, so issue at most one write per blank.
inline __attribute__((always_inline)) bool updateSave() {
    if (EECR & _BV(EEPE)) return false;
    const uint8_t index = saveStep - 1;
    if (index == sizeof(SaveState) + 2) {
        saveStep = 0;
        return true;
    }
    const uint8_t address = index < sizeof(SaveState) ? index : index - sizeof(SaveState);
    const uint8_t value = index < 2 ? 0 : reinterpret_cast<const uint8_t *>(&pendingSave)[address];
    updateSaveByte(saveAddress + address, value);
    ++saveStep;
    return false;
}

bool loadRun() {
    if (EECR & _BV(EEPE)) return false;
    SaveState save;
    readSaveRecord(&save, sizeof(save));
    if (save.tag != modSaveTag || save.room >= roomRecordCount ||
        save.x > maxX || (save.x & 1) || save.y > maxY || !save.lifeCount ||
        save.lifeCount > startingLives || save.mode > throughRamp ||
        save.elapsedHours >= deadlineHour - startHour || save.elapsedMinutes >= 60) return false;
    newGame();
    for (uint8_t i = 0; i < sizeof(picked); ++i) picked[i] = save.items[i];
    for (uint8_t i = 0; i < itemCapacity; ++i) itemTotal += pickedUp(i);
    lives = save.lifeCount;
    hours = startHour + save.elapsedHours;
    minutes = save.elapsedMinutes;
    if (!enterRoom(save.room, save.x, save.y)) return false;
    rampMode = roomEntryRampMode = RampMode(save.mode);
    return true;
}

void drawMenu() {
    // Each entry starts with its tile column, followed by packed text.
    const bool title = onTitle;
    uint8_t *line = screenRam + (title ? titleMenuRow : titleRow) * 32;
    memset(line - 32, 0, 128);
    const uint8_t *label = title ? uiMenuTitle : uiMenuPause;
    for (uint8_t option = 0; option < 3; ++option) {
        uint8_t *const start = line + pgm_read_byte(label++);
        if (title && option == 2 && musicOn) label = uiTextMusicOn;
        const uint8_t width = (pgm_read_byte(label) >> 3) + 1;
        label = drawPackedText(start, label);
        if (option != menuChoice) continue;
        drawCursorBox(start, width);
    }
}

void resumeRun() {
    onTitle = paused = false;
    jumpLocked = true;
    setPWMChannelFreq(1, 0);
    setPWMChannelBaseSetting(1, FREQ64);
    gameNoteFrames = 0;
    drawRoomTitle();
    savedFrames = 0;
    clearSaveStatus();
    placeActors();
}

void drawTitleWalkStrip(uint8_t *strip, uint8_t first, uint8_t width) {
    while (width--) {
        strip[0] = first;
        strip[BYTES_PER_BUFFER_LINE] = first + 2;
        first ^= 1;
        ++strip;
    }
}

void drawWalkingWillys(uint8_t *right, uint8_t *left, uint8_t width) {
    const uint8_t phase = gameTick >> 2;
    const uint8_t reverse = -phase;
    drawTitleWalkStrip(right, uiWillyTiles + 4 * (phase & 3) + ((phase >> 2) & 1), width);
    const uint8_t firstLeft = uiWillyTiles + 16 + 4 * (reverse & 3) + ((reverse >> 2) & 1);
    drawTitleWalkStrip(left, firstLeft ^ (width & 1), width);
}

void drawDemoWalk() {
    uint8_t *line = screenRam + demoRow * 32;
    drawWalkingWillys(line + 19, line, 13);
}

void advanceDemoRoom() {
#ifdef JSW_DEMO_ROUTE_LENGTH
#ifndef JSW_DEMO_ROUTE_LOOP
    if (demoRouteStep == JSW_DEMO_ROUTE_LENGTH) {
        demoRouteStep = 0;
        enterRoom(startRoomId, 0, maxY);
        return;
    }
#endif
    const uint8_t step = demoRouteStep++;
#ifdef JSW_DEMO_ROUTE_LOOP
    if (demoRouteStep == JSW_DEMO_ROUTE_LENGTH) demoRouteStep = 0;
#endif
    const uint8_t packed = pgm_read_byte(modDemoRoute + (step >> 2));
    const uint8_t fallback = (packed >> (2 * (step & 3))) & 3;
    const uint8_t target = activeRoom.exitRoom(fallback);
#else
    demoRandom = (demoRandom >> 1) ^ (demoRandom & 1 ? 0xb8 : 0);
    uint8_t direction = demoRandom & 3;
    uint8_t fallback = 4;
    for (uint8_t i = 0; i < 4; ++i, direction = (direction + 1) & 3) {
        const uint8_t target = activeRoom.exitRoom(direction);
        if (target >= roomRecordCount || target == roomId) continue;
        fallback = direction;
        if (target != previousDemoRoom) break;
    }
    if (fallback == 4) return;
    const uint8_t target = activeRoom.exitRoom(fallback);
    previousDemoRoom = roomId;
#endif
    slideRoom(fallback, target);
    if (NOTHING_PRESSED) enterRoom(target, 0, maxY);
}

bool handleMenu() {
    if (saveStep) {
        if (updateSave()) {
            clearSaveStatus();
            drawPackedText(screenRam + menuStatusRow * 32 + (32 - 5) / 2, uiTextSaved);
            savedFrames = 50;
        }
        return true;
    }
    if (!onTitle && !paused) {
        if (!lives || deathFrames || !PRESSED_OPTION) return false;
        paused = true;
        menuChoice = 0;
        setPWMChannelFreq(0, 0);
        setPWMChannelFreq(1, 0);
        drawMenu();
        return true;
    }
    if (onTitle) {
        if (!titleLogoEnabled) {
            tickDemoMusic();
            if (NOTHING_PRESSED) {
                if (!(gameTick & 1)) {
                    advanceRoomActors();
                    placeActors(true);
                }
                updateRoom();
                // Follow the tune's phrases again from note one after a wrap.
                // Very short custom loops still change rooms every 12 notes played.
                if (modTitleMusicLength <= 12 ? gameTick == 12 * 16 :
                    !titleFrames && (titleNote || modTitleMusicLength % 12 == 0) &&
                    titleNote % 12 == 0) {
                    if (modTitleMusicLength <= 12) gameTick = 0;
                    advanceDemoRoom();
                }
            }
            if (!NOTHING_PRESSED) {
                titleInputLocked = true;
                showTitle(false);
            }
            return true;
        }
        updateTitleMusic();
        if (titleInputLocked) {
            titleInputLocked = !NOTHING_PRESSED;
            keyState.changed = 0;
        }
        if (NOTHING_PRESSED && !titleNote && !titleFrames) {
#ifdef JSW_DEMO_ROUTE_LENGTH
            demoRouteStep = 0;
#else
            previousDemoRoom = 255;
#endif
            newGame();
            resetSprite(playerSlot);
            toggleDemoLabel();
            drawCursorBox(screenRam + demoRow * 32 + 14, 4);
            drawDemoWalk();
            return true;
        }
    }
    if (savedFrames && !--savedFrames) clearSaveStatus();
    if (PRESSED_RIGHT) menuChoice = menuChoice == 2 ? 0 : menuChoice + 1;
    if (PRESSED_LEFT) menuChoice = menuChoice == 0 ? 2 : menuChoice - 1;
    if (onTitle) {
        ++gameTick;
        // Match gameplay's two-pixel step every four video frames.
        // Swap tile columns after each four-pose cycle to wrap at the edges.
        drawWalkingWillys(screenRam + titleWalkRow * BYTES_PER_BUFFER_LINE,
                         screenRam + titleLowerWalkRow * BYTES_PER_BUFFER_LINE, BYTES_PER_RASTER);
    }
    drawMenu();
    if (paused && (PRESSED_B || PRESSED_OPTION)) resumeRun();
    else if (PRESSED_A || (onTitle && PRESSED_START)) {
        if (menuChoice == 0) {
            if (onTitle) {
                newGame();
                resumeRun();
            } else {
                saveRun();
                drawPackedText(screenRam + menuStatusRow * 32 + (32 - 6) / 2, uiTextSaving);
            }
        } else if (menuChoice == 1) {
            if (loadRun()) resumeRun();
            else drawPackedText(screenRam + (onTitle ? titleStatusRow : menuStatusRow) * 32 + 2, uiTextNoSave);
        } else if (onTitle) {
            musicOn = !musicOn;
            if (!(EECR & _BV(EEPE))) updateSaveByte(musicAddress, musicOn);
            titleFrames = 0;
            setPWMChannelFreq(0, 0);
            setPWMChannelFreq(1, 0);
        } else {
            paused = false;
            menuChoice = 0;
            showTitle();
        }
    }
    return true;
}
