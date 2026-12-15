#include "game.h"
#include "story.inc"

const Prop props[COUNT] = {
    {"透明傘", "umbrella", {"rib_white_thread", "handle_silver_ring"},
     {"撐開傘面", "翻看傘柄", "拉開傘袋"},
     {"傘扣旁的傘骨繞了兩圈白線，線結在內側。","藍漆下露出一圈銀底。","傘袋內側空白，沒有電話號碼。"}, 3},
    {"相機", "camera", {"strap_red_core", "battery_door"},
     {"拉近斷口", "翻看機底", 0},
     {"斷裂的黑色腕繩露出紅芯。","機底有一片可以掀開的電池蓋。",0}, 14},
    {"錄音機", "recorder", {"battery_lid_5", "broken_strap"},
     {"掀電池蓋", "查看腕繩", "按播放鍵"},
     {"電池蓋內側刻著數字 5。","錄音機的腕繩也斷了。","你收回手。私人錄音，交還時請物主決定是否播放。"}, 18},
    {"鐵便當盒", "lunchbox", {"divider_dinosaur", "plain_bottom"},
     {"掀起隔板", "翻看盒底", 0},
     {"隔板下有一張缺尾的恐龍貼紙。","盒底平整，沒有電池蓋或腕繩。",0}, 4},
    {"小鴨鑰匙圈", "keychain", {"duck_two_holes", "key_beveled_end"},
     {"翻看鴨底", "轉動鑰匙", "檢查鴨背"},
     {"鴨嘴那一側有兩個小洞，一深一淺。","鑰匙尾端一側磨成斜角。","鴨背沒有電話貼。"}, 12},
    {"灰圍巾", "scarf", {"short_end_navy_stitch", "long_end_label"},
     {"完全攤開", "翻看長端", 0},
     {"兩端長短不一，短端用深藍線收邊。","布標縫在長端的內側。",0}, 15}
};
const char *const mistakes[19] = {
    [1]="對方說是藍塑膠，傘柄的藍漆下卻露出銀底。",
    [2]="申報在候車室第三排，實際拾獲於末班車第三節。",
    [5]="對方說布標在短端，實物的布標縫在長端。",
    [6]="對方說鑰匙是平尾，實物已經磨成斜角。",
    [7]="對方說腕繩內外都是灰色，實物是黑皮紅芯。",
    [8]="對方說刻的是 8，電池蓋內刻的卻是 5。",
    [9]="對方說貼紙是半顆太陽，隔板下卻是缺尾的恐龍。",
    [10]="對方說收邊用灰線，短端縫的卻是深藍線。",
    [11]="對方說沒有修過傘骨，傘骨上卻綁著白線。",
    [13]="申報在末班車第三節，實際拾獲於候車室第三排。",
    [16]="申報在候車室，實際拾獲於月台長椅。",
    [17]="對方說鴨底沒有洞，鴨嘴下方卻有兩個小洞。"
};
const char *clock_time(const Game *g) {
    if (g->page >= RESULTS) return "00:00";
    return g->arrived > 12 ? "23:59" : g->arrived > 6 ? "23:55" :
           g->arrived ? "23:51" : "23:49";
}
bool matched(const Game *g, int i) { return g->claim[i] == props[i].owner; }
int review_item(const Game *g) {
    static const int order[] = {UMBRELLA, CAMERA, LUNCHBOX, KEYS, SCARF, RECORDER};
    return order[g->review];
}
static void meet(Game *g, int id) {
    g->page = DESK;
    g->guest = id;
    g->line = 0;
    g->asked[id] |= 1;
}
static void toggle(int *p, int v) { *p = *p == v ? 0 : v; }

int missing_evidence(const Game *g) {
    // Match each "show" prompt to a view of that visitor's item or a receipt.
    static const int needs[19]={0, 2,-3,1,0,2,2,1,1,1,1,3,2,-3,-4,1,-2,1,0};
    int n=needs[g->guest];
    if (n<0) return (g->read & (1u<<(-n-1))) ? 0 : n;
    return (g->seen[visitors[g->guest].item] & (1u<<n)) ? 0 : n;
}

// Stretch only the clerk's explanation. The train, lamp and skip retain their timing.
double intro_time(double elapsed) {
    if (elapsed<4) return elapsed;
    if (elapsed<34) return 4+(elapsed-4)/1.5;
    return elapsed-10;
}

const char *const proof[COUNT]={
    "傘扣旁的傘骨繞了兩圈白線，藍色握柄下露出一圈銀底。",
    "相機在末班車第三節的座位縫裡找到。斷掉的黑色腕繩露出紅芯。",
    "錄音機在候車室第三排找到。電池蓋內側刻著數字 5。",
    "便當盒在月台長椅上找到。隔板下的恐龍貼紙少了一截尾巴。",
    "鴨嘴下方有兩個小洞，鑰匙尾端有一側磨成了斜角。",
    "短的那端用深藍線收邊，布標縫在長的那端內側。"
};
Totals totals(const Game *g) {
    Totals n={0};
    for (int i=0;i<COUNT;i++) {
        if (!g->claim[i]) n.held++;
        else if (matched(g,i)) n.returned++;
        else n.rejected++;
    }
    return n;
}
const char *tape_caption(double t) {
    if (t>=.28 && t<2.65) return "［舊錄音裡響起三聲鐘］";
    if (t>=3.35 && t<6.05) return "車門開了，等人下完再上。";
    if (t>=7.10 && t<8.05) return "［錄音裡傳來笑聲］";
    return "";
}
static void scene(Game *g,Scene next) {
    g->page=ENDING;
    g->ending=next;
    g->elapsed=0;
}
// Dialogue waits for the player. Only silent transitions and the tape advance by time.
bool waiting_for_scene(const Game *g) {
    if (g->page==LIGHTS_OUT) return true;
    if (g->page==SUMMARY) return g->elapsed<3.3;
    if (g->page!=ENDING) return false;
    switch (g->ending) {
    case HANDOFF: return g->elapsed<1.4;
    case PERMISSION: case DIRECT: return g->elapsed<1.05;
    case CHOICE: case TICKET: case TOGETHER: return g->elapsed<1.35;
    case PLAYBACK: case PAIR_EXIT: case PLATFORM: case NOTE: case SHUTTER: return true;
    default: return false;
    }
}
bool advance_ending(Game *g,double dt) {
    if (g->page<ENDING || dt<=0) return false;
    g->elapsed+=dt;
    if (g->page==LIGHTS_OUT) {
        if (g->elapsed<3.4) return false;
        *g=(Game){0};
        return true;
    }
    if (g->page!=ENDING) return false;
    switch (g->ending) {
    case PLAYBACK:
        if (g->elapsed<9.23) return false;
        scene(g,MEMORY);
        break;
    case PAIR_EXIT: case PLATFORM: case NOTE: {
        double duration=g->ending==PAIR_EXIT?2.1:g->ending==PLATFORM?2.9:5.5;
        if (g->elapsed<duration) return false;
        scene(g,SHUTTER);
        g->page=SUMMARY;
        g->detail=-1;
        break;
    }
    default: return false;
    }
    return true;
}
bool advance_intro(Game *g, double delta) {
    if (g->page!=INTRO || delta<=0) return false;
    g->elapsed+=delta;
    if (g->elapsed<40) return false;
    g->arrived=1;
    meet(g,1);
    return true;
}

void play(Game *g, Action a, int v) {
    // Only the title and an existing preview can replace the current shift.
    if (a==PREVIEW) {
        if (g->page!=TITLE && !g->preview) return;
        if (v<PREVIEW_LISTEN || v>PREVIEW_HOLD) return;
        *g=(Game){.page=CONFIRM,.preview=v,.arrived=18};
        for (int i=0;i<COUNT;i++) g->claim[i]=props[i].owner;
        if (v==PREVIEW_HOLD) g->claim[RECORDER]=0;
        return;
    }
    if (g->page>=ENDING && a!=MUTE) {
        if (waiting_for_scene(g)) return;
        if (g->page==SUMMARY) {
            if (a==DETAIL && v>=-1 && v<COUNT) g->detail=v;
            if (a==REPLAY && g->detail<0) { g->page=LIGHTS_OUT; g->elapsed=0; }
            return;
        }
        if (g->ending==CHOICE) {
            if (a==LISTEN && g->preview!=PREVIEW_DIRECT) scene(g,TOGETHER);
            if (a==LEAVE && g->preview!=PREVIEW_LISTEN) scene(g,DIRECT);
        } else if (a==CONTINUE) {
            switch (g->ending) {
            case HANDOFF: scene(g,matched(g,RECORDER)?CHOICE:TICKET); break;
            case TOGETHER: scene(g,PERMISSION); break;
            case PERMISSION: scene(g,PLAYBACK); break;
            case MEMORY: scene(g,PROMISE); break;
            case PROMISE: scene(g,PAIR_EXIT); break;
            case DIRECT: scene(g,ANSWER); break;
            case ANSWER: scene(g,PLATFORM); break;
            case TICKET: scene(g,NOTE); break;
            default: break;
            }
        }
        return;
    }
    int i = g->item;
    switch (a) {
    case START: *g = (Game){.page=INTRO, .tag={0,21,22,23}}; break;
    case SKIP:
        if (g->page==INTRO && g->elapsed<38.7) {
            g->skipped=true;
            g->elapsed=38.7;
        }
        break;
    case MUTE: break; // Audio is local to the Godot instance.
    case NEXT:
        if (g->page==DESK && g->arrived < 18) {
            meet(g, ++g->arrived);
            if (g->arrived==6) g->page=SLIP;
        }
        break;
    case TALK:
        if (v==2 && missing_evidence(g)) break;
        if (v>=0 && v<3 && g->guest) {
            g->line=v;
            g->asked[g->guest] |= 1u<<v;
        }
        break;
    case BACK:
        if (g->preview) *g=(Game){0};
        else if (g->page==INSPECT && g->inspecting_comparison) g->page=COMPARE;
        else g->page = (g->page==CONFIRM || g->page==COMPARE) ? FORM : DESK;
        break;
    case OPEN:
        if (v>=0 && v<COUNT) {
            g->inspecting_comparison=g->page==COMPARE;
            g->item=v; g->view=0; g->page=INSPECT;
        }
        break;
    case LOOK:
        if (v>=0 && v<=3 && (!v || props[i].action[v-1])) {
            g->view=v;
            if (v) g->seen[i] |= 1u<<v;
        }
        break;
    case PIN:
        if (g->view && !(i==RECORDER && g->view==3)) toggle(&g->pin[i],g->view);
        break;
    case CARDS: g->page=RECORDS; break;
    case RECALL: if (v>0 && v<=g->arrived) meet(g,v); break;
    case FILES:
        g->page=PAPERS;
        g->read |= 1u<<g->paper;
        break;
    case READ:
        if (v>=0 && v<(g->arrived>=6 ? 5 : 4)) {
            g->paper=v;
            g->read |= 1u<<v;
        }
        break;
    // Positive references index documents (one-based), negatives encode visitor and line.
    case ATTACH: if (v>=0 && v<COUNT) toggle(&g->source[v],g->paper+1); break;
    case QUOTE: if (g->guest) toggle(&g->source[visitors[g->guest].item],-(g->guest*3+g->line)); break;
    case LEDGER: g->page=FORM; break;
    case COMPARE_ITEM:
        if (v>=0 && v<COUNT) { g->item=v; g->page=COMPARE; }
        break;
    case ASSIGN:
        if (v>=-COUNT && v<=g->arrived && (g->page==FORM || g->page==DESK || g->page==COMPARE)) {
            if (v>0 && (g->page!=COMPARE || visitors[v].item==i)) g->claim[visitors[v].item]=v;
            else if (v<0) g->claim[-v-1]=0;
        }
        break;
    case SWAP:
        if (v>=21 && v<=23 && g->tag[i]) {
            // Only one pair was swapped. Trying a different pair replaces the old guess.
            for (int j=CAMERA;j<=LUNCHBOX;j++) g->tag[j]=20+j;
            g->tag[v-20]=20+i;
            g->tag[i]=v;
        }
        break;
    case CHECK: if (g->arrived==18 && g->page==FORM) g->page=CONFIRM; break;
    case QUICK_CLOSE: if (g->preview && g->page==CONFIRM) scene(g,HANDOFF); break;
    case SEAL: if (g->page==CONFIRM && g->arrived==18) g->page=RESULTS; break;
    case CONTINUE:
        if (g->page==RESULTS) {
            if (g->review<COUNT-1) g->review++;
            else scene(g,HANDOFF);
        }
        break;
    case PREVIEW: case LISTEN: case LEAVE: case REPLAY: case DETAIL: break;
    }
}
