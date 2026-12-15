// Exercise the actual Godot pressed signals in a test-only build.
typedef struct { Action action; int value; } Step;
#define A(a) {a,0}
static const Step path[]={
    A(START), {TALK,1}, A(OPEN), {LOOK,1}, A(PIN),
    {LOOK,2}, A(BACK), {TALK,2}, A(QUOTE), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(BACK), A(FILES), {READ,4}, {ATTACH,1}, A(BACK), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(CARDS), {RECALL,3}, {TALK,2}, A(LEDGER), {ASSIGN,3}, {ASSIGN,14}, {ASSIGN,18},
    {ASSIGN,4}, {ASSIGN,12}, {ASSIGN,15}, A(CHECK), A(SEAL), A(CONTINUE), A(CONTINUE),
    A(CONTINUE), A(CONTINUE), A(CONTINUE), A(CONTINUE), A(LISTEN), A(CONTINUE), A(CONTINUE),
    A(CONTINUE), A(CONTINUE), A(CONTINUE), A(REPLAY), A(START), A(SKIP), A(MUTE), A(MUTE)
};
#undef A
static size_t step;
static void *target;
static void simulate(Counter *c) {
    size_t mark=used;
    if (step==sizeof path/sizeof *path || !target) {
        bool ok=step==sizeof path/sizeof *path && c->game.page==DESK && c->game.guest==1 && !c->sound.muted;
        printf("Godot smoke %s at step %zu\n",ok?"PASS":"FAIL",step);
        close_game(c,ok?0:1);
    } else {
        V button=pack(TYPE(OBJECT),&target);
        step++;
        target=NULL;
        CALL(button,"emit_signal",string("pressed"));
        if (step<sizeof path/sizeof *path && path[step].action==MUTE)
            target=c->screen.mute;
    }
    release(mark);
}
