#pragma once

constexpr uint16_t pickup(uint8_t room, uint8_t x, uint8_t y) {
    return (uint16_t(room) << 9) | (uint16_t(y) << 5) | x;
}

// Dummy data, used only for testing
// Each table index is a permanent pickup ID. Rooms 11–60 exercise the full
// room-ID range without adding layouts to the synthetic sketch.
const uint16_t itemLocations[] PROGMEM = {
    pickup(0, 6, 12), pickup(0, 25, 8), pickup(1, 8, 12), pickup(1, 23, 8),
    pickup(2, 5, 12), pickup(2, 27, 8), pickup(3, 10, 12), pickup(3, 24, 8),
    pickup(4, 9, 12), pickup(4, 24, 8), pickup(5, 8, 12), pickup(5, 23, 8),
    pickup(6, 7, 7), pickup(6, 22, 6), pickup(7, 7, 13), pickup(7, 28, 13),
    pickup(8, 9, 12), pickup(8, 27, 11), pickup(9, 9, 12), pickup(9, 27, 11),
    pickup(11, 3, 2), pickup(12, 10, 5), pickup(13, 17, 8), pickup(14, 24, 11),
    pickup(15, 4, 14), pickup(16, 11, 4), pickup(17, 18, 7), pickup(18, 25, 10),
    pickup(19, 5, 13), pickup(20, 12, 3), pickup(21, 19, 6), pickup(22, 26, 9),
    pickup(23, 6, 12), pickup(24, 13, 2), pickup(25, 20, 5), pickup(26, 27, 8),
    pickup(27, 7, 11), pickup(28, 14, 14), pickup(29, 21, 4), pickup(30, 28, 7),
    pickup(31, 8, 10), pickup(32, 15, 13), pickup(33, 22, 3), pickup(34, 29, 6),
    pickup(35, 9, 9), pickup(36, 16, 12), pickup(37, 23, 2), pickup(38, 3, 5),
    pickup(39, 10, 8), pickup(40, 17, 11), pickup(41, 24, 14), pickup(42, 4, 4),
    pickup(43, 11, 7), pickup(44, 18, 10), pickup(45, 25, 13), pickup(46, 5, 3),
    pickup(47, 12, 6), pickup(48, 19, 9), pickup(49, 26, 12), pickup(50, 6, 2),
    pickup(51, 13, 5), pickup(52, 20, 8), pickup(53, 27, 11), pickup(54, 7, 14),
    pickup(55, 14, 4), pickup(56, 21, 7), pickup(57, 28, 10), pickup(58, 8, 13),
    pickup(59, 15, 3), pickup(60, 22, 6), pickup(11, 29, 9), pickup(12, 9, 12),
    pickup(13, 16, 2), pickup(14, 23, 5), pickup(15, 3, 8), pickup(16, 10, 11),
    pickup(17, 17, 14), pickup(18, 24, 4), pickup(19, 4, 7), pickup(20, 11, 10),
    pickup(21, 18, 13), pickup(22, 25, 3), pickup(10, 30, 2),
};
constexpr uint8_t itemCapacity = sizeof(itemLocations) / sizeof(itemLocations[0]);
static_assert(itemCapacity == 83, "Expected 83 pickup IDs");
