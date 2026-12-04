#include "opcodes.hpp"
#include <cstdlib>
#include <cstring>
#include <raylib.h>

static byte &vf = g_registers[0x0f];

byte getX(word op) {
    word x = op & 0x0f00;
    return x >> 8;
}
byte getY(word op) {
    word x = op & 0x00f0;
    return x >> 4;
}
word getKK(word op) { return op & 0x00ff; }
word getNNN(word op) { return op & 0x0fff; }

void op00E0() { std::memset(g_screen_data, 0, sizeof(g_screen_data)); }
void op00EE() {
    if (g_stack.empty())
        return;
    g_program_counter = g_stack.back();
    g_stack.pop_back();
}

void op1NNN(word op) { g_program_counter = getNNN(op); }

void op2NNN(word op) {
    g_stack.push_back(g_program_counter);
    g_program_counter = getNNN(op);
}

void op3XKK(word op) {
    if (g_registers[getX(op)] == getKK(op))
        g_program_counter += 2;
}

void op4XKK(word op) {
    if (g_registers[getX(op)] != getKK(op))
        g_program_counter += 2;
}

void op5XY0(word op) {
    if (g_registers[getX(op)] == g_registers[getY(op)])
        g_program_counter += 2;
}

void op6XKK(word op) { g_registers[getX(op)] = getKK(op); }

void op7XKK(word op) { g_registers[getX(op)] += getKK(op); }

void op8XY0(word op) { g_registers[getX(op)] = g_registers[getY(op)]; }
void op8XY1(word op) { g_registers[getX(op)] |= g_registers[getY(op)]; }
void op8XY2(word op) { g_registers[getX(op)] &= g_registers[getY(op)]; }
void op8XY3(word op) { g_registers[getX(op)] ^= g_registers[getY(op)]; }
void op8XY4(word op) {
    word result = g_registers[getX(op)] + g_registers[getY(op)];
    g_registers[getX(op)] = result & 0x00ff;
    vf = result > 0x00ff ? 1 : 0;
}
void op8XY5(word op) {
    byte vx = g_registers[getX(op)];
    // vy is not & as vy = vf then vlue change before sub occurs for vy.
    byte vy = g_registers[getY(op)];
    g_registers[getX(op)] -= vy;
    vf = vx >= vy ? 1 : 0;
}
void op8XY6(word op) {
    byte vx = g_registers[getX(op)];
    g_registers[getX(op)] >>= 1;
    vf = vx & 0x01;
}
void op8XY7(word op) {
    byte vx = g_registers[getX(op)];
    byte vy = g_registers[getY(op)];
    g_registers[getX(op)] = vy - vx;
    vf = vy >= vx ? 1 : 0;
}
void op8XYE(word op) {
    byte vx = g_registers[getX(op)];
    byte msb = vx & 0x80;
    g_registers[getX(op)] <<= 1;
    vf = msb >> 7;
}

void op9XY0(word op) {
    if (g_registers[getX(op)] != g_registers[getY(op)])
        g_program_counter += 2;
}

void opANNN(word op) { g_register_I = getNNN(op); }

void opBNNN(word op) {
    // mask pc; v0 = 0xff , pc = 0x10fe, so mask to pc = 0x0fe
    g_program_counter = getNNN(op) + g_registers[0x00];
    g_program_counter &= 0x0fff;
}

void opCXKK(word op) { g_registers[getX(op)] = (rand() % 256) & getKK(op); }

void opDXYN(word op) {
    byte start_x = g_registers[getX(op)] % 64;
    byte start_y = g_registers[getY(op)] % 32;
    byte sprite_height = op & 0x000f;
    vf = 0;
    for (byte yline = 0; yline < sprite_height; ++yline) {
        byte sprite_row = g_game_memory.at(g_register_I + yline);
        int scr_y = start_y + yline; // it can't be greater than 31 so byte
        if (scr_y > 31)
            break;
        for (byte px = 0; px < 8; ++px) {
            int scr_x = start_x + px;
            if (scr_x > 63)
                break;
            if (sprite_row & 0x80) {
                if (g_screen_data[scr_x][scr_y] == 1) // collision detected
                    vf = 1;
                g_screen_data[scr_x][scr_y] ^= 1; // negate with itself
            }
            sprite_row <<= 1;
        }
    }
}

void opEX9E(word op) {
    byte hex_key = g_registers[getX(op)];
    if (hex_key > 0x0f)
        return;
    char key = g_input[hex_key];
    if (IsKeyDown(key))
        g_program_counter += 2;
}
void opEXA1(word op) {
    byte hex_key = g_registers[getX(op)];
    if (hex_key > 0x0f)
        return;
    char key = g_input[hex_key];
    if (!IsKeyDown(key))
        g_program_counter += 2;
}

void opFX07(word op) { g_registers[getX(op)] = g_delay_timer; }
void opFX0A(word op) {
    auto input = GetCharPressed();
    auto it = std::ranges::find(g_char_keys, input);
    // if valid key was not pressed then simply decrement the PC and it will
    // keep looping in this instruction and timers will work naturally
    if (it != g_char_keys.end()) {
        g_registers[getX(op)] = g_hex_keys[it - g_char_keys.begin()];
    } else
        g_program_counter -= 2;
}
void opFX15(word op) { g_delay_timer = g_registers[getX(op)]; }
void opFX18(word op) { g_sound_timer = g_registers[getX(op)]; }
void opFX1E(word op) { g_register_I += g_registers[getX(op)]; }
void opFX29(word op) {
    byte idx = g_registers[getX(op)];
    idx &= 0x0f;
    g_register_I = 0x050 + 5 * idx;
}
void opFX33(word op) {
    byte value = g_registers[getX(op)];
    g_game_memory.at(g_register_I) = value / 100;
    value %= 100;
    g_game_memory.at(g_register_I + 1) = value / 10;
    value %= 10;
    g_game_memory.at(g_register_I + 2) = value;
}
void opFX55(word op) {
    auto x = getX(op);
    for (auto i = 0; i <= x; ++i) {
        g_game_memory.at(g_register_I + i) = g_registers[i];
    }
}
void opFX65(word op) {
    auto x = getX(op);
    for (auto i = 0; i <= x; ++i) {
        g_registers[i] = g_game_memory.at(g_register_I + i);
    }
}
