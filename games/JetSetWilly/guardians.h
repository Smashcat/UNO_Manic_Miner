#pragma once

constexpr uint8_t firstActorDefinition = 2;
constexpr uint8_t firstGuardianGraphic = 5;
constexpr uint8_t horizontalGuardian = 1;
constexpr uint8_t movingRight = 0x80;
constexpr uint8_t frameStep = 0x20;

enum ActorField : uint8_t {
    actorFlags, actorFrameMask, actorY, actorYStep, actorMinimum, actorMaximum, actorGraphicsPage
};
constexpr uint8_t actorInitialColumn = actorFrameMask; // Arrows have no frame mask.

// The page and phase select an index in the shared 32-byte sprite atlas.
#ifndef JSW_MOD_DATA
const uint8_t guardianFrames[][8] PROGMEM = {
    {firstGuardianGraphic, firstGuardianGraphic + 1, firstGuardianGraphic + 2, firstGuardianGraphic + 3,
     firstGuardianGraphic + 4, firstGuardianGraphic + 5, firstGuardianGraphic + 6, firstGuardianGraphic + 7},
    {horizontalGuardianGraphics, horizontalGuardianGraphics + 1, horizontalGuardianGraphics + 2,
     horizontalGuardianGraphics + 3, horizontalGuardianGraphics + 4, horizontalGuardianGraphics + 5,
     horizontalGuardianGraphics + 6, horizontalGuardianGraphics + 7},
};
#endif

uint8_t guardianGraphic(const uint8_t *definition, uint8_t flags, uint8_t modifier) {
    const uint8_t bits = flags & pgm_read_byte(definition + actorFrameMask);
    const uint8_t frame = (bits | (modifier & 0xe0)) >> 5;
    const uint8_t page = pgm_read_byte(definition + actorGraphicsPage);
    return pgm_read_byte(&guardianFrames[page][frame]);
}

struct GuardianState {
    uint8_t flags, position;
    int8_t yStep;
};
GuardianState guardianStates[playerSlot];

const uint8_t *actorDefinition(uint8_t id) {
    return id >= firstActorDefinition && id < firstActorDefinition + actorDefinitionCount
        ? actorDefinitions[id - firstActorDefinition] : nullptr;
}

uint8_t actorKind(uint8_t id) {
    const uint8_t *definition = actorDefinition(id);
    return definition ? pgm_read_byte(definition + actorFlags) & 7 : 0;
}

bool isMovingGuardian(uint8_t id) {
    const uint8_t kind = actorKind(id);
    return kind == 1 || kind == 2;
}

void loadGuardians() {
    uint8_t slot = 0;
    for (uint8_t entity = 0; entity < activeRoom.guardianCount; ++entity) {
        const uint8_t *record = activeRoom.guardians + 2 * entity;
        const uint8_t type = pgm_read_byte(record);
        if (type == ropeEntity || type == ropeHeightEntity || type == ropeAnchorYEntity) continue;
        if (!isMovingGuardian(type)) {
            ++slot;
            continue;
        }
        const uint8_t *def = actorDefinition(type);
        const uint8_t flags = pgm_read_byte(def + actorFlags);
        const uint8_t position = (flags & 7) == horizontalGuardian
            ? pgm_read_byte(record + 1) & 31 : pgm_read_byte(def + actorY);
        guardianStates[slot++] = {flags, position, int8_t(pgm_read_byte(def + actorYStep))};
    }
}

void stepGuardian(GuardianState &state, const uint8_t *def, bool move) {
    if ((state.flags & 7) == horizontalGuardian) {
        // Horizontal poses also encode the two-pixel position within the tile.
        if (!move) return;
        const bool right = state.flags & movingRight;
        state.flags = right ? uint8_t(state.flags + frameStep) | movingRight
                            : uint8_t(state.flags - frameStep) & 0x7f;
        const uint8_t phase = (state.flags >> 5) & 3;
        if (phase != (right ? 0 : 3)) return;
        const uint8_t limit = pgm_read_byte(def + (right ? actorMaximum : actorMinimum));
        if (state.position == limit) state.flags = right ? 0x61 : 0x81;
        else state.position = (state.position + (right ? 1 : -1)) & 31;
    } else {
        if (!move) return;
#ifndef JSW_MOD_DATA
        if (!(gameTick & 2))
#endif
        {
            state.flags ^= 8;
            if (state.flags & 0x18) state.flags += frameStep;
        }
        const int16_t next = int16_t(state.position) + state.yStep;
        const uint8_t minimum = pgm_read_byte(def + actorMinimum);
        state.position = next < minimum ? minimum : next;
        if (next <= minimum || next >= pgm_read_byte(def + actorMaximum)) state.yStep = -state.yStep;
    }
}

void placeMovingGuardian(uint8_t slot, uint8_t type, uint8_t modifier, bool advance) {
    GuardianState &state = guardianStates[slot];
    const uint8_t *def = actorDefinition(type);
    if (advance) {
#ifdef JSW_MOD_DATA
        stepGuardian(state, def, !(gameTick & 2));
#else
        stepGuardian(state, def, true);
#endif
    }
    const bool horizontal = (state.flags & 7) == horizontalGuardian;
    const uint8_t x = (horizontal ? state.position : modifier & 31) * 8;
    const uint8_t y = (horizontal ? pgm_read_byte(def + actorY) : state.position) >> 1;
    setSpriteDef(slot, guardianGraphic(def, state.flags, modifier), noMask);
    setSpritePos(slot, x, roomTop * 8 + y);
}
