#pragma once
#include <stdbool.h>

enum Item { UMBRELLA, CAMERA, RECORDER, LUNCHBOX, KEYS, SCARF, COUNT };
typedef struct {
    int item;
    const char *name, *question[3], *answer[3];
} Visitor;
typedef struct { const char *title, *text; } Document;
typedef struct {
    const char *name, *folder, *detail[2], *action[3], *clue[3];
    int owner;
} Prop;
extern const Visitor visitors[19];
extern const Document documents[5];
extern const Prop props[COUNT];
extern const char *const returns[19], *const mistakes[19];

typedef enum { TITLE, INTRO, DESK, SLIP, INSPECT, RECORDS, PAPERS, FORM,
               COMPARE, CONFIRM, RESULTS, ENDING, SUMMARY, LIGHTS_OUT } Page;
typedef enum {
    HANDOFF, CHOICE, TOGETHER, PERMISSION, PLAYBACK, MEMORY, PROMISE,
    PAIR_EXIT, DIRECT, ANSWER, PLATFORM, TICKET, NOTE, SHUTTER
} Scene;
typedef struct { int returned, rejected, held; } Totals;
typedef enum { NO_PREVIEW, PREVIEW_LISTEN, PREVIEW_DIRECT, PREVIEW_HOLD } Preview;
typedef enum { START, SKIP, MUTE, NEXT, TALK, BACK, OPEN, LOOK, PIN,
               CARDS, RECALL, FILES, READ, ATTACH, QUOTE, LEDGER, ASSIGN,
               SWAP, CHECK, SEAL, CONTINUE, LISTEN, LEAVE, REPLAY, COMPARE_ITEM, DETAIL,
               PREVIEW, QUICK_CLOSE } Action;
typedef struct {
    Page page;
    Preview preview;
    int arrived, guest, line, item, view, paper, review, detail;
    Scene ending;
    double elapsed;
    bool skipped, inspecting_comparison;
    int claim[COUNT], tag[COUNT], pin[COUNT], source[COUNT];
    unsigned asked[19], seen[COUNT], read;
} Game;

void play(Game *g, Action action, int value);
bool advance_intro(Game *g, double delta);
double intro_time(double elapsed);
Totals totals(const Game *g);
bool advance_ending(Game *g,double dt);
bool waiting_for_scene(const Game *g);
const char *tape_caption(double t);
extern const char *const proof[COUNT];
const char *clock_time(const Game *g);
bool matched(const Game *g, int item);
int review_item(const Game *g);
// 0 = available, positive = missing inspection, negative = missing document.
int missing_evidence(const Game *g);
