#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

#include <raylib.h>

#include "opcodes.hpp"
#include "registers.hpp"

std::array<byte, 0xFFF> g_game_memory;
std::array<byte, 16> g_registers;
word g_program_counter;
word g_register_I;
std::vector<word> g_stack; // vec of return addr of subroutines
byte g_screen_data[64][32];
std::map<byte, char> g_input{
    {0x01, '1'}, {0x02, '2'}, {0x03, '3'}, {0x0C, '4'},
    {0x04, 'Q'}, {0x05, 'W'}, {0x06, 'E'}, {0x0D, 'R'},
    {0x07, 'A'}, {0x08, 'S'}, {0x09, 'D'}, {0x0E, 'F'},
    {0x0A, 'Z'}, {0x00, 'X'}, {0x0B, 'C'}, {0x0F, 'V'}
};

void cpuReset() {
    g_register_I = 0x0000;
    g_program_counter = 0x200;
    for (byte reg : g_registers)
        reg = 0;
}

void loadProgram(std::filesystem::path &p) {
    std::ifstream program{p, program.binary};
    for (uint16_t i = 0x200; i < 0xfff; i++) // since no unit12, using 16
        g_game_memory[i] = program.get();
}

word getNextOpcode() {
    // since opcodes are 2 bytes long
    word res{0};
    res = g_game_memory[g_program_counter++];
    res <<= 8;
    res |= g_game_memory[g_program_counter++];
    return res;
}

int main(int argc, char *argkv[]) {
    if (argc == 1)
        return 0;
    std::filesystem::path p = argkv[1];
    cpuReset();
    loadProgram(p);

    constexpr int scale = 8;
    constexpr int width = 64 * scale;
    constexpr int height = 32 * scale;
    InitWindow(width, height, "Chip-8");
    while (!WindowShouldClose()) {
        word opcode = getNextOpcode();
        // using switch since only 36 opcodes and all are contigious so the
        // compiler will generate jump table and it'll be fast
        BeginDrawing();
        switch (opcode & 0xf000) {
        case 0x0000: {
            switch (opcode & 0x000f) {
            case 0x0000:
                // op00E0();
                ClearBackground(BLACK);
                break;
            case 0x000E:
                op00EE();
                break;
            }
            break;
        }
        case 0x1000:
            op1NNN(opcode);
            break;
        case 0x2000:
            op2NNN(opcode);
            break;
        case 0x3000:
            op3XKK(opcode);
            break;
        case 0x6000:
            op6XKK(opcode);
            break;
        case 0x7000:
            op7XKK(opcode);
            break;
        case 0xA000:
            opANNN(opcode);
            break;
        case 0xD000:
            opDXYN(opcode);
            break;
        default:
            break;
        }

        // ClearBackground(BLACK);
        for (int y = 0; y < 32; ++y) {
            for (int x = 0; x < 64; ++x) {
                if (g_screen_data[x][y] == 1) {
                    DrawRectangle(x * scale, y * scale, scale, scale, WHITE);
                }
            }
        }
        EndDrawing();
    }
    CloseWindow();
}
