// Exercise the actual Godot pressed signals in a test-only build.
typedef struct { Action action; int value; } Step;
#define A(a) {a,0}
static const Step common[]={
    A(START), {TALK,1}, A(OPEN), {LOOK,1}, A(PIN),
    {LOOK,2}, A(BACK), {TALK,2}, A(QUOTE), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(BACK), A(FILES), {READ,4}, {ATTACH,1}, A(BACK), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT), A(NEXT),
    A(CARDS), {RECALL,3}, {TALK,2}, A(LEDGER), A(COMPARE_ITEM), {ASSIGN,3}, A(BACK), {ASSIGN,14}, {ASSIGN,18},
    {ASSIGN,4}, {ASSIGN,12}, {ASSIGN,15}, A(CHECK), A(SEAL), A(CONTINUE), A(CONTINUE),
    A(CONTINUE), A(CONTINUE), A(CONTINUE), A(CONTINUE), A(CONTINUE),
};
static const Step listen_path[]={A(LISTEN),A(CONTINUE),A(CONTINUE),A(CONTINUE),A(CONTINUE)};
static const Step direct_path[]={A(LEAVE),A(CONTINUE),A(CONTINUE)};
static const Step note_path[]={A(CONTINUE)};
static const Step preview_path[]={
    // Interrupt the recording, then replay this ending in full.
    {PREVIEW,PREVIEW_LISTEN}, A(QUICK_CLOSE), A(CONTINUE), A(LISTEN),
    A(CONTINUE), A(CONTINUE),
    {PREVIEW,PREVIEW_LISTEN}, A(QUICK_CLOSE), A(CONTINUE), A(LISTEN),
    A(CONTINUE), A(CONTINUE), A(CONTINUE), A(CONTINUE),
    {DETAIL,RECORDER}, {PREVIEW,PREVIEW_LISTEN},
    {PREVIEW,PREVIEW_DIRECT}, A(QUICK_CLOSE), A(CONTINUE), A(LEAVE),
    A(CONTINUE), A(CONTINUE), {DETAIL,RECORDER}, {PREVIEW,PREVIEW_DIRECT},
    {PREVIEW,PREVIEW_HOLD}, A(QUICK_CLOSE), A(CONTINUE), A(CONTINUE),
    {DETAIL,RECORDER}, {PREVIEW,PREVIEW_HOLD}, A(SEAL), {PREVIEW,PREVIEW_HOLD},
    A(BACK), A(START), A(SKIP), A(MUTE), A(MUTE)
};
static const Step finish_path[]={
    {DETAIL,RECORDER},{DETAIL,-1},A(REPLAY),A(START),A(SKIP),A(MUTE),A(MUTE)
};
#undef A
static Step path[80];
static size_t length;
static int route;
#define ADD_STEPS(a) do { memcpy(path+length,(a),sizeof(a)); length+=sizeof(a)/sizeof(Step); } while (0)
static void setup_path(void) {
    const char *arg=getenv("MIDNIGHT_TEST_ROUTE");
    route=arg ? atoi(arg) : 0;
    if (route==4) { ADD_STEPS(preview_path); return; }
    ADD_STEPS(common);
    for (size_t i=0;i<length;i++) {
        if (path[i].action!=ASSIGN) continue;
        if (path[i].value==18 && route>=2) path[i].value=route==2?13:-RECORDER-1;
        if (path[i].value==12 && route==3) path[i].value=6;
    }
    if (route==0) ADD_STEPS(listen_path);
    else if (route==1) ADD_STEPS(direct_path);
    else ADD_STEPS(note_path);
    ADD_STEPS(finish_path);
}
#undef ADD_STEPS
static size_t step;
static void *target;
static void simulate(Counter *c) {
    if (c->game.page==SUMMARY && step<length && path[step].action==DETAIL) {
        Totals n=totals(&c->game);
        int held=route==3 || c->game.preview==PREVIEW_HOLD;
        int rejected=route==2 || route==3;
        if (n.returned!=COUNT-held-rejected || n.held!=held) target=NULL;
    }
    size_t mark=used;
    if (step==length || !target) {
        bool ok=step==length && c->game.page==DESK && c->game.guest==1 && !c->sound.muted;
        printf("Godot smoke %s at step %zu (route %d)\n",ok?"PASS":"FAIL",step,route);
        close_game(c,ok?0:1);
    } else {
        V button=pack(TYPE(OBJECT),&target);
        step++;
        target=NULL;
        CALL(button,"emit_signal",string("pressed"));
        if (step<length && path[step].action==MUTE)
            target=c->screen.mute;
    }
    release(mark);
}
