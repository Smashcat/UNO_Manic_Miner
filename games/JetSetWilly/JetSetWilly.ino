/* 
 * Make sure that you check Tools->JSW Build is set to "Optimize for size" or it won't fit!
 * You can use cheats from the config.h defines, and select between buttons and NES controller input in the engineDefs.h file
 *
 * Currently 400 bytes free!!!
 * Have fun!
 */

#include "config.h"
#ifdef JSW_MOD_DATA
#include "modData.h"
#endif
#include "assets.h"
#include "engine.h"
#include "roomReader.h"
#ifndef JSW_MOD_DATA
#include "rooms.h"
#endif
#include "game.h"

#ifdef JSW_SELF_TEST
#include "selfTest.h"
#endif

void setup() {
#ifdef JSW_SELF_TEST
    runSelfTests();
#else
#ifdef JSW_MOD_DATA
    readMusicSetting();
#endif
    showTitle();
    processFrame();
    engineSetup();
    keyState.current = 0xff;
    setPWMChannelBaseSetting(0, _BV(CS02)); // Timer 0 divides by 256.
#ifdef JSW_MOD_DATA
    setPWMChannelBaseSetting(1, FREQ1024);
#else
    setPWMChannelBaseSetting(1, FREQ256);
#endif
#endif
}

void loop() {
#ifndef JSW_SELF_TEST
    waitFrame();
    readInput();
    updateGame();
    if (!gameOverSprites) processFrame();
#endif
}
