#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Game register_all(void) {
    Game g={0};
    play(&g,START,0);
    assert(!advance_intro(&g,29.99) && g.arrived==0);
    assert(advance_intro(&g,0.02));
    Game skip={0};
    play(&skip,START,0);
    play(&skip,SKIP,0);
    assert(skip.skipped && !advance_intro(&skip,1));
    assert(advance_intro(&skip,0.31) && !advance_intro(&skip,1));
    assert(skip.guest==1 && skip.arrived==1 && skip.page==DESK);
    assert(!skip.read && !memcmp(skip.tag,g.tag,sizeof g.tag));
    for (int id=1;id<=18;id++) {
        if (id>1) play(&g,NEXT,0);
        assert(g.arrived==id && g.guest==id);
        assert((g.page==SLIP)==(id==6));
        if (id==6) play(&g,BACK,0);
        assert(strcmp(clock_time(&g),id<=6?"23:51":id<=12?"23:55":"23:59")==0);
        play(&g,FILES,0);
        play(&g,READ,4);
        assert(g.paper==(id>=6?4:0));
        play(&g,BACK,0);
        play(&g,LEDGER,0);
        play(&g,CHECK,0);
        assert(g.page==(id==18?CONFIRM:FORM));
        if (id<18) {
            play(&g,SEAL,0);
            assert(g.page==FORM);
            play(&g,ASSIGN,18);
            assert(!g.claim[RECORDER]);
        } else play(&g,BACK,0);
        play(&g,BACK,0);
    }
    play(&g,NEXT,0);
    assert(g.arrived==18);
    return g;
}
static void notes(void) {
    Game g=register_all();
    for (int id=1;id<=18;id++) {
        play(&g,CARDS,0);
        play(&g,RECALL,id);
        play(&g,TALK,1);
        int need=missing_evidence(&g);
        if (need) {
            play(&g,TALK,2);
            assert(g.line==1);
            if (need>0) {
                play(&g,OPEN,visitors[id].item);
                play(&g,LOOK,need);
            } else {
                play(&g,FILES,0);
                play(&g,READ,-need-1);
            }
            play(&g,BACK,0);
        }
        play(&g,TALK,2);
        assert(g.guest==id && g.arrived==18 && g.asked[id]==7);
        play(&g,QUOTE,0);
        assert(g.source[visitors[id].item]==-(id*3+2));
    }
    for (int i=0;i<COUNT;i++) {
        play(&g,OPEN,i);
        play(&g,LOOK,1);
        play(&g,PIN,0);
        play(&g,LOOK,2);
        play(&g,PIN,0);
        assert((g.seen[i]&6)==6 && g.pin[i]==2);
        if (i==CAMERA) {
            play(&g,SWAP,23);
            assert(g.tag[CAMERA]==23 && g.tag[LUNCHBOX]==21 && g.tag[RECORDER]==22);
        }
        play(&g,FILES,0);
        play(&g,READ,4);
        play(&g,ATTACH,i);
        assert(g.source[i]==5 && g.pin[i]==2);
    }
    play(&g,LEDGER,0);
    play(&g,ASSIGN,3);
    play(&g,ASSIGN,-1);
    assert(g.claim[UMBRELLA]==0);
}
static void endings(void) {
    const int owner[COUNT]={3,14,18,4,12,15};
    Game start=register_all();
    for (int id=1;id<=18;id++) {
        int i=visitors[id].item;
        play(&start,ASSIGN,id);
        assert(matched(&start,i)==(owner[i]==id));
        assert(matched(&start,i)?returns[id]!=NULL:mistakes[id]!=NULL);
    }
    for (int route=0;route<4;route++) {
        Game g=start;
        play(&g,LEDGER,0);
        for (int i=0;i<COUNT;i++) play(&g,ASSIGN,owner[i]);
        if (route==2) play(&g,ASSIGN,13);
        if (route==3) play(&g,ASSIGN,-RECORDER-1);
        play(&g,CHECK,0);
        play(&g,SEAL,0);
        for (int i=0;i<COUNT;i++) {
            assert(g.page==RESULTS && g.review==i);
            assert(matched(&g,review_item(&g))==(i!=5 || route<2));
            play(&g,CONTINUE,0);
        }
        assert(g.page==ENDING);
        play(&g,route==1?LEAVE:LISTEN,0);
        assert(g.ending==(route==0?1:route==1?6:8));
        for (int n=0;n<6 && g.page==ENDING;n++) play(&g,CONTINUE,0);
        assert(g.page==SUMMARY);
        play(&g,REPLAY,0);
        assert(g.page==TITLE && g.arrived==0 && !g.claim[RECORDER]);
    }
}
int main(void) {
    notes();
    endings();
    puts("PASS: arrivals, callbacks, clues, tags, 18 claims, 4 closing scenarios");
}
