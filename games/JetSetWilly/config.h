#pragma once

// Set to 1 to make Willy immune to all damage
#ifndef JSW_TEST_INVULNERABLE
#define JSW_TEST_INVULNERABLE 0
#endif

// Set to 1 to only need to collect 1 pickup to complete the game so Maria disappears from the bedroom, and you can enter
#ifndef JSW_TEST_ONE_PICKUP
#define JSW_TEST_ONE_PICKUP 0
#endif

// Do not change any of these for release build!
#define NUM_SPRITES 9
#define PACMAN_CE_EXTERNAL_ASSETS
#define PACMAN_CE_FIXED_SCREEN
#define JSW_EEPROM_SAVE_ADDRESS 16
#define JSW_MOD_DATA
