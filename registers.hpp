#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <map>

using byte = uint8_t;
using word = uint16_t;

extern std::array<byte, 0xFFF> g_game_memory;
extern std::array<byte, 16> g_registers;
extern word g_program_counter;
extern word g_register_I;
extern std::vector<word> g_stack; // vec of return addr of subroutines
extern byte g_screen_data[64][32];
extern std::map<byte, char> g_input;
