#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Game register_all(void) {
    Game g={0};
    play(&g,START,0);
    assert(!advance_intro(&g,39.99) && g.arrived==0);
    assert(advance_intro(&g,0.02));
    Game skip={0};
    play(&skip,START,0);
    play(&skip,SKIP,0);
    assert(skip.skipped && !advance_intro(&skip,1));
    assert(advance_intro(&skip,0.31) && !advance_intro(&skip,1));
    assert(skip.guest==1 && skip.arrived==1 && skip.page==DESK);
    assert(intro_time(4)==4 && intro_time(19)==14 && intro_time(40)==30);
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
            play(&g,SWAP,22);
            assert(g.tag[CAMERA]==22 && g.tag[RECORDER]==21 && g.tag[LUNCHBOX]==23);
        }
        play(&g,FILES,0);
        play(&g,READ,4);
        play(&g,ATTACH,i);
        assert(g.source[i]==5 && g.pin[i]==2);
    }
    play(&g,LEDGER,0);
    play(&g,COMPARE_ITEM,UMBRELLA);
    play(&g,OPEN,UMBRELLA);
    play(&g,BACK,0);
    assert(g.page==COMPARE);
    play(&g,ASSIGN,3);
    assert(g.claim[UMBRELLA]==3);
    play(&g,BACK,0);
    assert(g.page==FORM);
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
        if (route==3) { play(&g,ASSIGN,-RECORDER-1); play(&g,ASSIGN,6); }
        if (route==1) for (int i=0;i<COUNT;i++) if (i!=RECORDER) play(&g,ASSIGN,-i-1);
        Totals n=totals(&g);
        assert(n.held+n.returned+n.rejected==COUNT);
        if (route==1) assert(n.returned==1);
        if (route==3) assert(n.returned==4 && n.rejected==1 && n.held==1);
        play(&g,CHECK,0);
        play(&g,SEAL,0);
        for (int i=0;i<COUNT;i++) {
            assert(g.page==RESULTS && g.review==i);
            assert(review_item(&g)>=0 && review_item(&g)<COUNT);
            play(&g,CONTINUE,0);
        }
        assert(g.page==ENDING && g.ending==HANDOFF);
        play(&g,CONTINUE,0);
        assert(g.ending==HANDOFF);
        advance_ending(&g,1.5);
        play(&g,CONTINUE,0);
        assert(g.ending==(route<2?CHOICE:TICKET));
        advance_ending(&g,2);
        play(&g,route==1?LEAVE:LISTEN,0);
        assert(g.ending==(route==0?TOGETHER:route==1?DIRECT:TICKET));
        bool tape=false;
        for (int k=0;k<12 && g.page==ENDING;k++) {
            if (g.ending==PLAYBACK) {
                tape=true;
                advance_ending(&g,8.73);
                play(&g,CONTINUE,0);
                assert(g.ending==PLAYBACK);
                advance_ending(&g,.51);
                assert(g.ending==MEMORY);
            } else if (!advance_ending(&g,6)) play(&g,CONTINUE,0);
        }
        assert(tape==(route==0));
        assert(g.page==SUMMARY && g.detail==-1);
        play(&g,REPLAY,0);
        assert(g.page==SUMMARY);
        advance_ending(&g,3.4);
        for (int i=0;i<COUNT;i++) {
            play(&g,DETAIL,i);
            assert(g.detail==i);
            play(&g,DETAIL,-1);
        }
        play(&g,REPLAY,0);
        assert(g.page==LIGHTS_OUT);
        assert(advance_ending(&g,3.5));
        assert(g.page==TITLE && g.arrived==0 && !g.claim[RECORDER]);
    }
}
static void previews(void) {
    Game g={0};
    play(&g,PREVIEW,PREVIEW_HOLD+1);
    assert(g.page==TITLE);
    for (Preview p=PREVIEW_LISTEN;p<=PREVIEW_HOLD;p++) {
        play(&g,PREVIEW,p);
        assert(g.page==CONFIRM && g.preview==p && g.arrived==18);
        assert(g.review==0 && g.elapsed==0 && totals(&g).held==(p==PREVIEW_HOLD));
        assert(totals(&g).rejected==0);
        Game full=g;
        play(&full,SEAL,0);
        for (int i=0;i<COUNT;i++) {
            assert(full.page==RESULTS && full.review==i);
            play(&full,CONTINUE,0);
        }
        play(&g,QUICK_CLOSE,0);
        assert(g.page==ENDING && g.ending==HANDOFF && full.ending==g.ending && full.page==g.page);
        advance_ending(&g,2);
        play(&g,CONTINUE,0);
        if (p==PREVIEW_HOLD) {
            assert(g.ending==TICKET);
            continue;
        }
        advance_ending(&g,2);
        play(&g,p==PREVIEW_LISTEN?LEAVE:LISTEN,0);
        assert(g.ending==CHOICE);
        play(&g,p==PREVIEW_LISTEN?LISTEN:LEAVE,0);
        assert(g.ending==(p==PREVIEW_LISTEN?TOGETHER:DIRECT));
        if (p==PREVIEW_LISTEN) {
            for (int i=0;i<2;i++) {
                advance_ending(&g,2);
                play(&g,CONTINUE,0);
            }
            assert(g.ending==PLAYBACK && waiting_for_scene(&g));
        }
    }
    play(&g,PREVIEW,PREVIEW_LISTEN);
    play(&g,BACK,0);
    assert(g.page==TITLE && !g.preview && !g.arrived && !g.claim[RECORDER]);
    g=register_all();
    play(&g,LEDGER,0);
    play(&g,CHECK,0);
    play(&g,PREVIEW,PREVIEW_DIRECT);
    play(&g,QUICK_CLOSE,0);
    assert(g.page==CONFIRM && !g.preview && !g.claim[RECORDER]);
}
int main(void) {
    assert(!*tape_caption(.27) && *tape_caption(.28) && !*tape_caption(2.65));
    assert(*tape_caption(3.35) && !*tape_caption(6.05));
    assert(*tape_caption(7.10) && !*tape_caption(8.05));
    notes();
    endings();
    previews();
    puts("PASS: arrivals, callbacks, clues, tags, 18 claims, 4 closing scenarios, 3 previews");
}
