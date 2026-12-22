#pragma once

#ifndef JSW_MOD_DATA
struct TitleNote {
    uint8_t frames, lead, bass;
};

// Test tunes - not used in release - used to test audio playback only. The values are AVR timer TOPs at a /256 clock.
const TitleNote titleMusic[] PROGMEM = {
    {12, 59, 238}, {12, 70, 178}, {12, 53, 212}, {12, 70, 178},
    {12, 79, 238}, {12, 70, 189}, {24, 89, 212}, {8, 0, 0},
};
const uint8_t gameMusic[] PROGMEM = {118, 99, 79, 99, 106, 89, 70, 0};
#endif
uint8_t titleNote, titleFrames, deathFrames;
uint8_t airTone;
bool onTitle;
#ifdef JSW_MOD_DATA
bool musicOn = true;
uint8_t gameMusicStep, gameNoteFrames;

#if defined(modTitleMusicPacked) || defined(modGameMusicPacked)
uint8_t readPackedNote(const uint8_t *notes, const uint8_t *palette, uint8_t index) {
    const uint8_t pair = pgm_read_byte(notes + (index >> 1));
    return pgm_read_byte(palette + ((index & 1 ? pair >> 4 : pair) & 15));
}
#endif
#endif

void updateTitleMusic() {
#ifdef JSW_MOD_DATA
    if (!musicOn) return;
#ifdef modTitleMusicPacked
    const uint8_t lead = readPackedNote(modTitleMusic, modTitleMusicPalette, titleNote);
#else
    const uint8_t lead = pgm_read_byte(modTitleMusic + titleNote);
#endif
    if (!titleFrames) {
        titleFrames = 16;
        setPWMChannelFreq(1, 0);
        setPWMChannelFreq(0, lead);
    } else if (titleFrames == 8) {
        setPWMChannelFreq(0, 0);
        // Timer 2 runs at /1024. Half as many counts produces the lower octave.
        setPWMChannelFreq(1, lead >= 3 ? ((lead + 1) >> 1) - 1 : 0);
    }
    if (--titleFrames == 0 && ++titleNote == modTitleMusicLength) titleNote = 0;
#else
    if (titleFrames == 0) {
        const TitleNote &note = titleMusic[titleNote];
        titleFrames = pgm_read_byte(&note.frames);
        setPWMChannelFreq(0, pgm_read_byte(&note.lead));
        setPWMChannelFreq(1, pgm_read_byte(&note.bass));
        if (++titleNote == sizeof(titleMusic) / sizeof(titleMusic[0])) titleNote = 0;
    }
    --titleFrames;
#endif
}

#ifdef JSW_MOD_DATA
void updateGameMusic(uint8_t livesLost) {
    if (!gameNoteFrames) {
#ifdef modGameMusicPacked
        const uint8_t note = readPackedNote(modGameMusic, modGameMusicPalette, gameMusicStep & 63);
#else
        const uint8_t note = pgm_read_byte(modGameMusic + (gameMusicStep & 63));
#endif
        ++gameMusicStep;
        setPWMChannelFreq(0, musicOn ? note + 3 * livesLost : 0);
        gameNoteFrames = 10;
    }
    --gameNoteFrames;
}
#endif

void updateGameAudio() {
#ifndef JSW_MOD_DATA
    setPWMChannelFreq(0, pgm_read_byte(gameMusic + ((gameTick >> 3) & 7)));
#endif
    uint8_t effect = 0;
#ifndef JSW_MOD_DATA
    if (deathFrames) {
        // Manic Miner's rising timer period, on a single effects channel.
        effect = (22 - deathFrames--) * 12;
    } else
#endif
    if (jumpPhase != noJump) {
        // Half the old timer period raises the jump by one octave.
        const uint8_t ascent = jumpPhase < 8 ? jumpPhase : 16 - min(jumpPhase, uint8_t(16));
        effect = airTone = 63 - 3 * ascent;
    } else if (fallStatus && fallStatus != fatalLanding) {
        // Start a ledge fall at the jump apex. After a jump, continue from its last note.
#ifdef JSW_MOD_DATA
        constexpr uint8_t movementTickMask = 3;
#else
        constexpr uint8_t movementTickMask = 1;
#endif
        if (!airTone) airTone = 39;
        else if (!(gameTick & movementTickMask) && airTone < 123) airTone += 3;
        effect = airTone;
    } else {
        airTone = 0;
        if (effectTicks) effect = 58;
        else if (arrowWarningFrames) effect = 90 + arrowWarningFrames * 8;
    }
    setPWMChannelFreq(1, effect);
}
