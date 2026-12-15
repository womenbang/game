// Exercise the actual Godot pressed signals in a test-only build.
typedef struct { Action action; int value; } Step;
#define A(a) {a,0}
static const Step path[]={
    A(START), A(HANDOVER), A(EXPLAIN), A(NEXT), {TALK,1}, A(OPEN), {LOOK,1}, A(PIN),
    {LOOK,2}, A(BACK), {TALK,2}, A(QUOTE), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(BACK), A(FILES), {READ,4}, {ATTACH,1}, A(BACK), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(CARDS), {RECALL,3}, {TALK,2}, A(LEDGER), {ASSIGN,3}, {ASSIGN,14}, {ASSIGN,18},
    {ASSIGN,4}, {ASSIGN,12}, {ASSIGN,15}, A(CHECK), A(SEAL), A(CONTINUE), A(CONTINUE),
    A(CONTINUE), A(CONTINUE), A(CONTINUE), A(CONTINUE), A(LISTEN), A(CONTINUE), A(CONTINUE),
    A(CONTINUE), A(CONTINUE), A(CONTINUE), A(REPLAY)
};
#undef A
static size_t step;
static void *target;
static bool checkpoint(Counter *c) {
    const Game *g=&c->game;
    switch (step) {
    case 1: return g->page==INTRO && g->arrived==0;
    case 2: return g->page==INTRO && g->intro==1;
    case 3: return g->page==INTRO && g->intro==2;
    case 4: return g->page==DESK && g->arrived==1 && g->guest==1 &&
                   strcmp(clock_time(g),"23:51")==0;
    case 6: return g->page==INSPECT && g->item==UMBRELLA;
    case 7: return (g->seen[UMBRELLA]&(1u<<1))!=0;
    case 8: return g->pin[UMBRELLA]==1;
    case 9: return (g->seen[UMBRELLA]&6)==6;
    case 12: return g->guest==1 && g->line==2 && g->source[UMBRELLA]==-5;
    case 13: return g->page==DESK && g->arrived==2 && g->guest==2;
    case 17: return g->page==SLIP && g->arrived==6 &&
                    strcmp(clock_time(g),"23:51")==0;
    case 19: return g->page==PAPERS && g->arrived==6;
    case 21: return g->source[CAMERA]==5 && (g->read&(1u<<4))!=0;
    case 22: return g->page==DESK && g->arrived==6;
    case 34: return g->page==DESK && g->arrived==18 && g->guest==18 &&
                    strcmp(clock_time(g),"23:59")==0;
    case 35: return g->page==RECORDS && g->arrived==18;
    case 36: return g->guest==3 && g->arrived==18;
    case 37: return g->guest==3 && g->line==2 && (g->asked[3]&(1u<<2))!=0;
    case 38: return g->page==FORM && g->arrived==18;
    case 44: return matched(g,UMBRELLA) && matched(g,CAMERA) &&
                    matched(g,RECORDER) && matched(g,LUNCHBOX) &&
                    matched(g,KEYS) && matched(g,SCARF);
    case 45: return g->page==CONFIRM && g->arrived==18;
    case 46: return g->page==RESULTS && g->review==0;
    case 52: return g->page==ENDING && g->ending==0;
    case 53: return g->page==ENDING && g->ending==1;
    case 58: return g->page==SUMMARY;
    case 59: return g->page==TITLE && g->arrived==0 && g->guest==0 &&
                    !g->claim[RECORDER] && !g->seen[UMBRELLA];
    default: return true;
    }
}
static void simulate(Counter *c) {
    size_t mark=used;
    if (!checkpoint(c)) {
        printf("Godot smoke FAIL at checkpoint %zu (page=%d, arrived=%d, guest=%d)\n",
               step,c->game.page,c->game.arrived,c->game.guest);
        CALL(CALL(pack(TYPE(OBJECT),&c->root),"get_tree"),"quit",integer(1));
    } else
    if (step==sizeof path/sizeof *path || !target) {
        bool ok=step==sizeof path/sizeof *path && c->game.page==TITLE;
        printf("Godot smoke %s at step %zu\n",ok?"PASS":"FAIL",step);
        CALL(CALL(pack(TYPE(OBJECT),&c->root),"get_tree"),"quit",integer(ok?0:1));
    } else {
        V button=pack(TYPE(OBJECT),&target);
        step++;
        target=NULL;
        CALL(button,"emit_signal",string("pressed"));
    }
    release(mark);
}
