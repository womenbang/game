#pragma once
#include "game.h"
#include <stdint.h>

// Temporary Godot variants are valid for the duration of draw().
typedef struct { uint64_t words[4]; } Variant;
typedef Variant *V;

V integer(int64_t n);
V boolean(bool b);
V string(const char *s);
V vector(float x, float y);
V color(uint32_t rgba);
V singleton(const char *name);
V make(const char *type);
V invoke(V self, const char *method, V *args, int count);
#define CALL(o,m,...) invoke(o,m,((V[]){NULL,__VA_ARGS__})+1, \
    (int)(sizeof((V[]){NULL,__VA_ARGS__})/sizeof(V))-1)
void bind_button(V button, Action a, int value);
void draw(const Game *g, V layer);
