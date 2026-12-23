#pragma once

// Pretty much all data is compressed, so there was a trade-off between data size, and code size needed to decode it.

#include <stdint.h>
#include <avr/pgmspace.h>

namespace roomRecords {

struct Surface {
    uint8_t head, geometry, tile;
};

constexpr uint8_t absentSurfaceX = 1;

inline uint8_t surfaceBytes(uint8_t head) {
    return (head & 31) == absentSurfaceX ? 0 : 2;
}

// Pointers refer to flash. Copy this view only when gameplay needs metadata.
struct RoomView {
    const uint8_t *title;
    const uint8_t *tiles;
    const uint8_t *guardians;
    uint8_t guardianCount;
    uint8_t tileBank;

    uint8_t titleLength() const { return (pgm_read_byte(title) >> 3) + 1; }

    uint8_t titleCode(uint8_t index) const {
        const uint16_t bit = 5 * (uint16_t(index) + 1);
        const uint8_t *byte = title + (bit >> 3);
        const uint8_t shift = bit & 7;
        const uint8_t first = pgm_read_byte(byte);
        if (shift <= 3) return (first >> (3 - shift)) & 31;
        return ((first << (shift - 3)) | (pgm_read_byte(byte + 1) >> (11 - shift))) & 31;
    }

    const uint8_t *surfaceData() const { return tiles + 9; }

    // Start at surfaceData() and read the conveyor before the ramp.
    Surface readSurface(uint8_t feature, const uint8_t *&data) const {
        const uint8_t head = pgm_read_byte(tiles + 7 + feature);
        if (!surfaceBytes(head)) return {uint8_t(head & 0xc0), 0, 0};
        const uint8_t geometry = pgm_read_byte(data++);
        const uint8_t tile = pgm_read_byte(data++);
        return {head, geometry, tile};
    }

    bool flashingHazards() const { return pgm_read_byte(tiles + 8) & 0x40; }
    bool hasToilet() const { return pgm_read_byte(tiles + 7) & 0x40; }
    bool hasMaria() const { return pgm_read_byte(tiles + 7) & 0x80; }

    uint8_t exitRoom(uint8_t direction) const {
        const uint8_t *exits = tiles + 4;
        switch (direction) {
        case 0: return pgm_read_byte(exits) >> 2;
        case 1: return ((pgm_read_byte(exits) & 3) << 4) | (pgm_read_byte(exits + 1) >> 4);
        case 2: return ((pgm_read_byte(exits + 1) & 15) << 2) | (pgm_read_byte(exits + 2) >> 6);
        default: return pgm_read_byte(exits + 2) & 63;
        }
    }
};

namespace detail {

struct Bits {
    const uint8_t *next;
    const uint8_t *end;
    uint8_t byte;
    uint8_t remaining;

    bool read(uint8_t width, uint8_t &value) {
        value = 0;
        while (width--) {
            if (!remaining) {
                if (next == end) return false;
                byte = pgm_read_byte(next++);
                remaining = 8;
            }
            value = (value << 1) | (byte >> 7);
            byte <<= 1;
            --remaining;
        }
        return true;
    }
};

constexpr uint8_t wholeLayout = 255;

// Slices 0–31 select a column. Slices 32–47 select a row.
inline bool layout(Bits &bits, uint8_t *destination, uint8_t stride,
                   uint8_t paletteBase, uint8_t slice = wholeLayout) {
    uint8_t width;
    if (!bits.read(3, width)) return false;
    ++width;
    uint16_t sample = 0, limit = 512;
    uint8_t step = 1, destinationStep = 1;
    if (slice < 32) {
        sample = slice;
        step = 32;
        destinationStep = stride;
    } else if (slice != wholeLayout) {
        sample = uint16_t(slice - 32) * 32;
        limit = sample + 32;
    }
    uint16_t position = 0;
    while (position < 512) {
        uint8_t type;
        uint8_t lengthMinusOne = 0;
        if (!bits.read(2, type) || (type != 3 && !bits.read(width, lengthMinusOne))) {
            return false;
        }
        const uint16_t next = position + uint16_t(lengthMinusOne) + 1;
        if (next > 512) return false;
        if (destination && sample < next) {
            const uint8_t slot = paletteBase + type;
            do {
                *destination = slot;
                sample += step;
                if (sample >= limit) return true;
                destination += destinationStep;
                if (stride != 32 && slice == wholeLayout && !(sample & 31)) destination += stride - 32;
            } while (sample < next);
        }
        position = next;
    }
    return true;
}

} // namespace detail

// Pass the first gameplay tile for a full load or the first edge tile for
// a slice. Stride is the distance between rows in the destination tilemap.
template <typename Length, uint8_t Count>
inline bool loadRoom(const uint8_t *bytes, uint16_t byteCount, const Length (&lengths)[Count],
                     const uint8_t *banks, uint8_t id, uint8_t *destination, uint8_t stride,
                     uint8_t rows, uint8_t background, RoomView *view = nullptr,
                     uint8_t slice = detail::wholeLayout) {
    if (id >= Count || !destination || stride < 32 || rows < 16) return false;
    uint16_t start = 0;
    uint16_t length;
    for (uint8_t room = 0; ; ++room) {
        length = sizeof(Length) == 1 ? pgm_read_byte(lengths + room) : pgm_read_word(lengths + room);
        if (!length || length > byteCount - start) return false;
        if (room == id) break;
        start += length;
    }

    const uint8_t *payload = bytes + start;
    const uint8_t *end = payload + length;
    detail::Bits bits{payload, end, 0, 0};
    if (!detail::layout(bits, nullptr, 0, 0) || bits.next == end) return false;

    const uint8_t *title = bits.next;
    const uint8_t titleLength = (pgm_read_byte(title) >> 3) + 1;
    const uint8_t titleBytes = (5 * (titleLength + 1) + 7) >> 3;
    if (end - title < titleBytes + 9) return false;
    const uint8_t *tiles = title + titleBytes;
    const uint8_t surfaceLength = surfaceBytes(pgm_read_byte(tiles + 7)) +
                                  surfaceBytes(pgm_read_byte(tiles + 8));
    const uint8_t *metadata = tiles + 9;
    if (end - metadata < surfaceLength) return false;
    const uint8_t *guardians = metadata + surfaceLength;
    const uint16_t guardianBytes = end - guardians;
    // One of the eight source entries can expand to three rope markers.
    if (guardianBytes > 20 || (guardianBytes & 1)) return false;

    detail::Bits layoutBits{payload, title, 0, 0};
    if (!detail::layout(layoutBits, destination, stride, background, slice)) return false;
    if (view) *view = {title, tiles, guardians, uint8_t(guardianBytes / 2),
                       uint8_t(banks ? (pgm_read_byte(banks + (id >> 3)) >> (id & 7)) & 1
                                     : pgm_read_byte(tiles + 8) >> 7)};
    return true;
}

} // namespace roomRecords
