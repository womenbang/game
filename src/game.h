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
               CONFIRM, RESULTS, ENDING, SUMMARY } Page;
typedef enum { START, SKIP, MUTE, NEXT, TALK, BACK, OPEN, LOOK, PIN,
               CARDS, RECALL, FILES, READ, ATTACH, QUOTE, LEDGER, ASSIGN,
               SWAP, CHECK, SEAL, CONTINUE, LISTEN, LEAVE, REPLAY } Action;
typedef struct {
    Page page;
    int arrived, guest, line, item, view, paper, review, ending;
    double elapsed;
    bool skipped;
    int claim[COUNT], tag[COUNT], pin[COUNT], source[COUNT];
    unsigned asked[19], seen[COUNT], read;
} Game;

void play(Game *g, Action action, int value);
bool advance_intro(Game *g, double delta);
const char *clock_time(const Game *g);
bool matched(const Game *g, int item);
int review_item(const Game *g);
// 0 = available, positive = missing inspection, negative = missing document.
int missing_evidence(const Game *g);
