// Exercise the actual Godot pressed signals in a test-only build.
typedef struct { Action action; int value; } Step;
#define A(a) {a,0}
static const Step common[]={
    A(START), {OPEN,CAMERA}, {SWAP,23}, A(BACK), {OPEN,LUNCHBOX}, {SWAP,22},
    A(BACK), {OPEN,RECORDER}, {SWAP,22}, A(BACK), {TALK,1}, A(OPEN), {LOOK,1}, A(PIN),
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
static float dialog_alpha(void *panel) {
    if (!panel) return 0;
    // Catch a regression where only the text fades and the paper stays on the desk.
    V paper=CALL(node(panel),"get_child",integer(0));
    if (!variant_booleanize(CALL(paper,"is_class",string("TextureRect")))) return -1;
    float rgba[4];
    get_variant_to_type_constructor(TYPE(COLOR))(rgba,CALL(node(panel),"get_modulate"));
    return rgba[3];
}
static void check_dialogue(Counter *c) {
    Screen *s=&c->screen;
    float old=dialog_alpha(s->outgoing_dialog),next=dialog_alpha(s->dialog);
    double t=s->time;
    if ((t<.3 && !(old>0 && old<1)) || (t>=.5 && s->outgoing_dialog)
        || (t<1.1 && next>0) || (t>1.32 && t<1.48 && !(next>0 && next<1))
        || (t>=DESK_READY && next<1)) {
        fprintf(stderr,"midnight: unexpected dialogue opacity at %.2f (%.2f -> %.2f)\n",t,old,next);
        close_game(c,1);
    }
}
static bool checkpoint(const Game *g) {
    if (step>0 && path[step-1].action==REPLAY)
        return g->page==TITLE && g->arrived==0 && g->guest==0 &&
               !g->claim[RECORDER] && !g->seen[UMBRELLA];
    switch (step) {
    case 1: return g->page==DESK && g->arrived==1 && g->guest==1 &&
                   strcmp(clock_time(g),"23:51")==0;
    case 12: return g->page==INSPECT && g->item==UMBRELLA;
    case 13: return (g->seen[UMBRELLA]&(1u<<1))!=0;
    case 14: return g->pin[UMBRELLA]==1;
    case 15: return (g->seen[UMBRELLA]&6)==6;
    case 18: return g->guest==1 && g->line==2 && g->source[UMBRELLA]==-5;
    case 19: return g->page==DESK && g->arrived==2 && g->guest==2;
    case 23: return g->page==SLIP && g->arrived==6 &&
                    strcmp(clock_time(g),"23:51")==0;
    case 25: return g->page==PAPERS && g->arrived==6;
    case 27: return g->source[CAMERA]==5 && (g->read&(1u<<4))!=0;
    case 28: return g->page==DESK && g->arrived==6;
    case 40: return g->page==DESK && g->arrived==18 && g->guest==18 &&
                    strcmp(clock_time(g),"23:59")==0;
    case 41: return g->page==RECORDS && g->arrived==18;
    case 42: return g->guest==3 && g->arrived==18;
    case 43: return g->guest==3 && g->line==2 && (g->asked[3]&(1u<<2))!=0;
    case 44: return g->page==FORM && g->arrived==18;
    case 52: return matched(g,UMBRELLA) && matched(g,CAMERA) &&
                    matched(g,LUNCHBOX) && matched(g,SCARF) &&
                    matched(g,RECORDER)==(route<2) && matched(g,KEYS)==(route!=3);
    case 53: return g->page==CONFIRM && g->arrived==18;
    case 54: return g->page==RESULTS && g->review==0;
    case 60: return g->page==ENDING && g->ending==HANDOFF;
    case 61: return g->page==ENDING && g->ending==(route<2?CHOICE:TICKET);
    default: return true;
    }
}
static void simulate(Counter *c) {
    if (c->game.page==SUMMARY && step<length && path[step].action==DETAIL) {
        Totals n=totals(&c->game);
        if (n.returned!=(route==3?4:route==2?5:6) || n.held!=(route==3)) target=NULL;
    }
    size_t mark=used;
    if (!checkpoint(&c->game)) {
        printf("Godot smoke FAIL at checkpoint %zu (route %d, page=%d, arrived=%d, guest=%d)\n",
               step,route,c->game.page,c->game.arrived,c->game.guest);
        close_game(c,1);
    } else if (step==length || !target) {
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
