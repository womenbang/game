#include <stdio.h>
#include "godot.h"

// Reserve channels for continuous sounds, the train, tape and walking.
// Short UI sounds share four voices, so turning a page cannot cut off a line.
enum { RAIN, FAN, HALL, TRAIN, TAPE, WALK, FIRST_FX, CHANNELS=10 };

static void level(Sound *s,int ch,double db) {
    CALL(node(s->players[ch]),"set_volume_db",number(db));
}
static void stop(Sound *s,int ch) { CALL(node(s->players[ch]),"stop"); }

static void start(Sound *s,int ch,const char *name,double db) {
    char path[160];
    snprintf(path,sizeof path,"res://assets/audio/%s.wav",name);
    V stream=CALL(singleton("ResourceLoader"),"load",string(path));
    V p=node(s->players[ch]);
    CALL(p,"set_stream",stream);
    level(s,ch,db);
    CALL(p,"play");
}
static void fx(Sound *s,const char *name) {
    if (!name) return;
    start(s,FIRST_FX+s->next,name,-4);
    s->next=(s->next+1)%(CHANNELS-FIRST_FX);
}
void audio_ready(Sound *s,V root) {
    for (int i=0;i<CHANNELS;i++) {
        V p=make("AudioStreamPlayer");
        CALL(root,"add_child",p);
        s->players[i]=object(p);
    }
}
static void room(Sound *s,double rain) {
    start(s,RAIN,"ambience/rain_window_loop",rain);
    start(s,HALL,"ambience/waiting_room_loop",-7);
}
void audio_action(Sound *s,const Game *g,Action a) {
    if (g->preview && (a==SEAL || a==QUICK_CLOSE)) room(s,-5);
    if (g->page>=ENDING && a!=MUTE && a!=REPLAY) {
        if (g->page==SUMMARY) {
            if (a==DETAIL) fx(s,"desk/ledger_page_turn");
            else {
                stop(s,HALL);
                fx(s,"scene/closing_sign_flip");
            }
        } else switch (g->ending) {
        case HANDOFF: fx(s,"desk/form_slide"); break;
        case CHOICE: case TICKET: case PAIR_EXIT: case PLATFORM:
            start(s,WALK,"scene/wet_footsteps_leave",-6); break;
        case TOGETHER: start(s,WALK,"scene/wet_footsteps_approach",-8); break;
        case PLAYBACK:
            level(s,RAIN,-19);
            start(s,TAPE,"story/archive_playback",0);
            break;
        case MEMORY: level(s,RAIN,-4); break;
        case NOTE: fx(s,"desk/pencil_note"); break;
        default: break;
        }
        return;
    }
    static const char *const sounds[COUNT][4]={
        {NULL,"objects/umbrella_open","objects/umbrella_sleeve","objects/umbrella_sleeve"},
        {NULL,"desk/pencil_note","objects/camera_battery_door"},
        {NULL,"objects/recorder_battery_lid","objects/recorder_button","objects/recorder_button"},
        {NULL,"objects/lunchbox_divider","objects/lunchbox_lid"},
        {NULL,"objects/duck_keychain","objects/duck_keychain","objects/duck_keychain"},
        {NULL,"objects/scarf_unfold","objects/scarf_unfold"}
    };
    switch (a) {
    case MUTE:
        s->muted=!s->muted;
        CALL(singleton("AudioServer"),"set_bus_mute",integer(0),boolean(s->muted));
        break;
    case PREVIEW: case REPLAY: case SKIP:
        if (g->page==LIGHTS_OUT && a==REPLAY) {
            fx(s,"scene/lamp_switch_off");
            break;
        }
        for (int j=0;j<CHANNELS;j++) stop(s,j);
        if (a==SKIP) {
            room(s,-5);
            fx(s,"scene/lamp_switch_off");
            fx(s,"desk/queue_next");
        }
        break;
    case START: start(s,TRAIN,"scene/last_train_departing",-3); break;
    case RECALL: case NEXT:
        fx(s,a==NEXT?"desk/queue_next":"desk/intercom_click");
        start(s,WALK,"scene/wet_footsteps_leave",-5);
        if (a==NEXT && g->guest==13) fx(s,"scene/bench_drag");
        break;
    case OPEN:
        fx(s,g->item==LUNCHBOX?"objects/lunchbox_lid":"desk/form_slide");
        break;
    case LOOK: fx(s,sounds[g->item][g->view]); break;
    case QUOTE: case ATTACH: case PIN: case ASSIGN: case SWAP: fx(s,"desk/pencil_note"); break;
    case CARDS: case LEDGER: case FILES: case READ: fx(s,"desk/ledger_page_turn"); break;
    case SEAL: fx(s,"desk/form_slide"); break;
    case CONTINUE:
        if (g->page==RESULTS && review_item(g)==CAMERA && matched(g,CAMERA))
            fx(s,"objects/camera_shutter");
        else fx(s,"desk/form_slide");
        break;
    default: fx(s,"desk/form_slide"); break;
    }
}

// Edge-trigger cues even on a slow frame. Skip seeks directly to the last card.
void audio_tick(Sound *s,const Game *g,double before,double after) {
    #define CUE(t) (before<(t) && after>=(t))
    if (g->page==LIGHTS_OUT) {
        if (before<.7) level(s,RAIN,-4-80*after);
        if (CUE(.7)) stop(s,RAIN);
        return;
    }
    if (g->page==SUMMARY) {
        if (CUE(.8)) fx(s,"desk/ledger_close");
        if (CUE(2.1)) fx(s,"desk/form_slide");
        return;
    }
    if (g->page==ENDING) {
        if (g->ending==HANDOFF && CUE(.7) && totals(g).returned<COUNT)
            fx(s,"scene/transfer_box_slide");
        if (g->ending==NOTE && CUE(1.1)) start(s,WALK,"scene/wet_footsteps_leave",-7);
        if (g->ending==NOTE && CUE(2.5)) fx(s,"scene/station_close_bell");
        if (g->ending==PLAYBACK && CUE(8.73)) level(s,RAIN,-4);
        return;
    }
    if (g->page!=INTRO) {
        if (CUE(.53)) start(s,WALK,"scene/wet_footsteps_approach",-6);
        if (CUE(1.24)) fx(s,"scene/window_knock_double");
        if (g->page==SLIP && CUE(1.38)) fx(s,"desk/form_slide");
        return;
    }
    if (CUE(2.35)) {
        fx(s,"scene/lamp_switch_off");
        room(s,-36);
        start(s,FAN,"ambience/desk_fan_loop",-5);
    }
    if (after>=2.35 && before<5) level(s,RAIN,after>=5?-10:-36+(after-2.35)*9.8);
    if (CUE(4)) start(s,WALK,"scene/wet_footsteps_approach",-4);
    if (CUE(6.35)) fx(s,"scene/transfer_box_slide");
    if (CUE(8.1) || CUE(11)) fx(s,"desk/form_slide");
    if (CUE(12.4) || CUE(13.2) || CUE(14)) fx(s,"desk/pencil_note");
    if (CUE(21)) {
        stop(s,FAN);
        fx(s,"scene/fan_switch_off");
        start(s,WALK,"scene/wet_footsteps_leave",-2);
        level(s,RAIN,-4);
    }
    if (CUE(23.2)) fx(s,"desk/intercom_click");
    if (CUE(24)) fx(s,"scene/closing_sign_flip");
    if (CUE(25.4)) fx(s,"desk/queue_next");
    #undef CUE
}
