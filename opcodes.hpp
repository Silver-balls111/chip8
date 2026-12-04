#pragma once
#include "globals.hpp"
#include <raylib.h>

byte getX(word op);
byte getY(word op);
word getKK(word op);
word getNNN(word op);

void op00E0();
void op00EE();

void op1NNN(word op);

void op2NNN(word op);

void op3XKK(word op);

void op4XKK(word op);

void op5XY0(word op);

void op6XKK(word op);

void op7XKK(word op);

void op8XY0(word op);
void op8XY1(word op);
void op8XY2(word op);
void op8XY3(word op);
void op8XY4(word op);
void op8XY5(word op);
void op8XY6(word op);
void op8XY7(word op);
void op8XYE(word op);

void op9XY0(word op);

void opANNN(word op);

void opBNNN(word op);

void opCXKK(word op);

void opDXYN(word op);

void opEX9E(word op);
void opEXA1(word op);

void opFX07(word op);
void opFX0A(word op);
void opFX15(word op);
void opFX18(word op);
void opFX1E(word op);
void opFX29(word op);
void opFX33(word op);
void opFX55(word op);
void opFX65(word op);
