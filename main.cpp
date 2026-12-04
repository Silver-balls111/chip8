#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#include <raylib.h>

#include "globals.hpp"
#include "opcodes.hpp"

void initKeysVec() {
    for (const auto &[key, value] : g_input) {
        g_hex_keys.push_back(key);
        g_char_keys.push_back(std::tolower(value));
    }
}
void initFont() {
    int addr{0x50};
    for (int i = 0; i < 80; ++i) {
        g_game_memory[addr] = g_font[i];
        ++addr;
    }
}

Sound makeBeepSound() {
    constexpr int sampleRate = 44100;
    constexpr float toneHz = 440.0f;
    // max sound timer is 255 ticks at 60 Hz (~4.25 s), so 5 s never loops
    // mid-beep
    constexpr float seconds = 5.0f;
    const int frames = static_cast<int>(sampleRate * seconds);

    short *samples = static_cast<short *>(MemAlloc(frames * sizeof(short)));
    if (samples == nullptr)
        return Sound{};

    for (int i = 0; i < frames; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        // square wave: high for the first half of each period, low for the
        // second
        samples[i] = (std::fmod(t * toneHz, 1.0f) < 0.5f) ? 3000 : -3000;
    }

    Wave wave{};
    wave.frameCount = frames;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound beep = LoadSoundFromWave(wave);
    UnloadWave(wave); // frees `samples`; LoadSoundFromWave kept its own copy
    return beep;
}

void cpuReset() {
    g_register_I = 0x0000;
    g_program_counter = 0x200;
    g_registers.fill(0);
}

int loadProgram(std::filesystem::path &p) {
    std::ifstream program{p, program.binary};
    if (!program.is_open())
        return 1;
    for (uint16_t i = 0x200; i < 0x1000; i++) { // since no unit12, using 16
        auto p_byte = program.get();
        if (p_byte == -1)
            break;
        g_game_memory[i] = p_byte;
    }
    return 0;
}

word getNextOpcode() {
    // since opcodes are 2 bytes long
    word res{0};
    res = g_game_memory.at(g_program_counter++);
    res <<= 8;
    res |= g_game_memory.at(g_program_counter++);
    return res;
}

int main(int argc, char *argkv[]) {
    if (argc == 1)
        return 0;
    std::filesystem::path p = argkv[1];
    if (!std::filesystem::exists(p)) {
        std::cerr << "File does not exist at given path.";
        return 1;
    }

    unsigned int ips{600};
    if (argc == 3) {
        std::string s = argkv[2];
        try{
        ips = std::stoi(s);
        }catch(...){
            std::cerr<<"Invalid ips value. Valid range is [60, 10000]";
            return 1;
        }
        if(ips < 60 || ips > 10'000){
            std::cerr<<"Invalid ips value. Valid range is [60, 10000]";
            return 1;
        }
    }
    cpuReset();
    if (loadProgram(p)) {
        std::cerr << "Failed to open program: " << strerror(errno);
        return 1;
    }

    initKeysVec();
    initFont();

    constexpr int scale{16};
    constexpr int width = 64 * scale;
    constexpr int height = 32 * scale;
    constexpr int fps{60};
    InitWindow(width, height, "Chip-8");
    SetTargetFPS(fps);

    InitAudioDevice();
    Sound beep{};
    if (IsAudioDeviceReady())
        beep = makeBeepSound();

    while (!WindowShouldClose()) {
        // using switch since only 36 opcodes and all are contigious so the
        // compiler will generate jump table and it'll be fast
        BeginDrawing();
        // each frame 10 instr should execute
        for (unsigned in = 0; in < ips / fps; ++in) {
            word opcode = getNextOpcode();
            switch (opcode & 0xf000) {
            case 0x0000: {
                switch (opcode & 0x000f) {
                case 0x0000:
                    op00E0();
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
            case 0x4000:
                op4XKK(opcode);
                break;
            case 0x5000:
                op5XY0(opcode);
                break;
            case 0x6000:
                op6XKK(opcode);
                break;
            case 0x7000:
                op7XKK(opcode);
                break;
            case 0x8000: {
                switch (opcode & 0x000f) {
                case 0x0000:
                    op8XY0(opcode);
                    break;
                case 0x0001:
                    op8XY1(opcode);
                    break;
                case 0x0002:
                    op8XY2(opcode);
                    break;
                case 0x0003:
                    op8XY3(opcode);
                    break;
                case 0x0004:
                    op8XY4(opcode);
                    break;
                case 0x0005:
                    op8XY5(opcode);
                    break;
                case 0x0006:
                    op8XY6(opcode);
                    break;
                case 0x0007:
                    op8XY7(opcode);
                    break;
                case 0x000E:
                    op8XYE(opcode);
                    break;
                default:
                    break;
                }
                break;
            }
            case 0x9000:
                op9XY0(opcode);
                break;
            case 0xA000:
                opANNN(opcode);
                break;
            case 0xB000:
                opBNNN(opcode);
                break;
            case 0xC000:
                opCXKK(opcode);
                break;
            case 0xD000:
                opDXYN(opcode);
                break;
            case 0xE000: {
                switch (opcode & 0x000f) {
                case 0x000E:
                    opEX9E(opcode);
                    break;
                case 0x0001:
                    opEXA1(opcode);
                    break;
                }
                break;
            }
            case 0xF000: {
                switch (opcode & 0x00ff) {
                case 0x0007:
                    opFX07(opcode);
                    break;
                case 0x000A:
                    opFX0A(opcode);
                    break;
                case 0x0015:
                    opFX15(opcode);
                    break;
                case 0x0018:
                    opFX18(opcode);
                    break;
                case 0x001E:
                    opFX1E(opcode);
                    break;
                case 0x0025:
                    opFX29(opcode);
                    break;
                case 0x0033:
                    opFX33(opcode);
                    break;
                case 0x0055:
                    opFX55(opcode);
                    break;
                case 0x0065:
                    opFX65(opcode);
                    break;
                }
                break;
            }
            default:
                break;
            }
        }

        ClearBackground(BLACK);
        for (int y = 0; y < 32; ++y) {
            for (int x = 0; x < 64; ++x) {
                if (g_screen_data[x][y] == 1) {
                    DrawRectangle(x * scale, y * scale, scale, scale, WHITE);
                }
            }
        }
        EndDrawing();

        if (g_delay_timer > 0)
            --g_delay_timer;
        if (g_sound_timer > 0)
            --g_sound_timer;

        // beep for as long as the sound timer is non-zero
        if (IsAudioDeviceReady()) {
            if (g_sound_timer > 0) {
                if (!IsSoundPlaying(beep))
                    PlaySound(beep);
            } else {
                StopSound(beep);
            }
        }
    }

    if (IsAudioDeviceReady()) {
        UnloadSound(beep);
        CloseAudioDevice();
    }
    CloseWindow();
}
