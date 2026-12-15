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
V number(double n);
V node(void *ptr);
void *object(V v);

#define DESK_READY 1.58
// Animation handles belong to the current UI layer. Audio survives layer changes.
typedef struct {
    void *clerk[3], *dark, *notice, *sign, *receipts[3], *sheet, *highlight;
    void *caption[2], *clock, *late, *badge, *station, *box, *stage, *lamp, *skip;
    void *departing, *arriving, *dialog, *outgoing_dialog, *flash, *mute;
    void *left_guest, *right_guest, *recorder, *ticket, *note, *glint;
    void *front, *back, *book, *closed_book, *far_light, *near_light, *rows, *totals, *subtitle;
    void *written_note, *lamp_off;
    int previous;
    double time;
    bool entering;
} Screen;
typedef struct { void *players[10]; bool muted; int next; } Sound;
void draw(const Game *g, V layer, Screen *s, bool muted);
void animate(const Game *g, Screen *s);
void audio_ready(Sound *sound,V root);
void audio_action(Sound *sound,const Game *g,Action a);
void audio_tick(Sound *sound,const Game *g,double before,double after);
