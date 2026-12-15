#include <stdarg.h>
#include <stdio.h>
#include <math.h>
#include "godot.h"

#define MILK 0xffedcaff
#define GOLD 0xffc476ff
#define SAGE 0xb6d5bdff
#define INK  0x352316ff
#define DARK 0x131b1cfa
#define LINE 0x927956ff
#define RED  0xffab86ff
static V canvas;
static const char *fmt(const char *format, ...) {
    static char text[12][1024];
    static unsigned next;
    char *p=text[next++%12];
    va_list args;
    va_start(args,format);
    vsnprintf(p,1024,format,args);
    va_end(args);
    return p;
}
static V control(const char *type,int x,int y,int w,int h) {
    V c=make(type);
    CALL(canvas,"add_child",c);
    CALL(c,"set_mouse_filter",integer(2));
    CALL(c,"set_position",vector(x,y));
    CALL(c,"set_size",vector(w,h));
    return c;
}
static void rect(int x,int y,int w,int h,uint32_t rgba) {
    CALL(control("ColorRect",x,y,w,h),"set_color",color(rgba));
}
static void panel(int x,int y,int w,int h) {
    rect(x+5,y+6,w,h,0x090808a0);
    rect(x,y,w,h,0x121313ff);
    rect(x+3,y+3,w-6,h-6,LINE);
    rect(x+4,y+4,w-8,h-8,DARK);
    for (int n=0;n<4;n++) rect(x+(n%2?w-10:7),y+(n/2?h-10:7),3,3,LINE);
}
static V image(const char *path,int x,int y,int w,int h) {
    V t=control("TextureRect",x,y,w,h);
    CALL(t,"set_expand_mode",integer(1));
    CALL(t,"set_stretch_mode",integer(0));
    CALL(t,"set_texture_filter",integer(1));
    V res=CALL(singleton("ResourceLoader"),"load",string(fmt("res://assets/%s.png",path)));
    CALL(t,"set_texture",res);
    return t;
}
static void portrait(int id,int x,int baseline,int height) {
    int w=height*384/448;
    image(fmt("visitors/visitor_%02d",id),x-w/2,baseline-height,w,height);
}
static void prop(int i,int view,int x,int y,int size) {
    const Prop *p=props+i;
    const char *file=(view==1 || view==2) ? p->detail[view-1] : "closed";
    image(fmt("props/%s/%s",p->folder,file),x,y,size,size);
}
static void font(V c,int size,uint32_t tint) {
    CALL(c,"add_theme_font_size_override",string("font_size"),integer(size));
    CALL(c,"add_theme_color_override",string("font_color"),color(tint));
}
static void label(int x,int y,int w,int h,int size,uint32_t tint,const char *s,bool center) {
    V c=control("Label",x,y,w,h);
    font(c,size,tint);
    CALL(c,"set_horizontal_alignment",integer(center));
    CALL(c,"set_vertical_alignment",integer(1));
    CALL(c,"set_autowrap_mode",integer(3));
    CALL(c,"set_text",string(s));
}
#define mid(x,y,w,h,size,tint,s) label(x,y,w,h,size,tint,s,true)
#define left(x,y,w,h,size,tint,s) label(x,y,w,h,size,tint,s,false)
static V style(uint32_t bg,uint32_t edge) {
    V box=make("StyleBoxFlat");
    CALL(box,"set_bg_color",color(bg));
    CALL(box,"set_border_width_all",integer(2));
    CALL(box,"set_border_color",color(edge));
    return box;
}
enum {NORMAL,PRIMARY,SELECTED,CLEAR};
static V button(int x,int y,int w,int h,const char *s,Action a,int v,int kind) {
    V b=control("Button",x,y,w,h);
    CALL(b,"set_mouse_filter",integer(0));
    CALL(b,"set_default_cursor_shape",integer(2));
    CALL(b,"set_text",string(s));
    font(b,h<40?16:h>=56?22:19,kind==PRIMARY?INK:kind==SELECTED?SAGE:MILK);
    V idle=kind==PRIMARY ? style(0xf5bd70ff,0xffde9bff) :
           kind==SELECTED ? style(0x294641ff,0x9dc7acff) :
           kind==CLEAR ? style(0,0) : style(0x222828f7,LINE);
    V hover=kind==CLEAR ? style(0xffc06023,GOLD) : style(0x74452aff,GOLD);
    CALL(b,"add_theme_stylebox_override",string("normal"),idle);
    CALL(b,"add_theme_stylebox_override",string("hover"),hover);
    CALL(b,"add_theme_stylebox_override",string("pressed"),style(0x462f22ff,MILK));
    CALL(b,"add_theme_color_override",string("font_hover_color"),color(MILK));
    bind_button(b,a,v);
    return b;
}
static void plaque(const Game *g) {
    panel(34,67,176,136);
    mid(34,78,176,36,21,MILK,"白 沙 站");
    rect(53,120,138,1,LINE);
    mid(34,128,176,50,35,GOLD,clock_time(g));
    mid(34,170,176,23,14,SAGE,"櫃 檯 標 準 鐘");
    panel(1134,67,176,136);
    mid(1134,79,176,36,18,MILK,"招 領 窗 口");
    rect(1151,120,142,1,LINE);
    mid(1134,122,176,70,g->arrived?44:26,GOLD,
        g->page>=RESULTS?"已打烊":g->arrived?fmt("%02d",g->guest):"營業中");
}
static void tabletop(const Game *g,bool interactive) {
    for (int i=0;i<COUNT;i++) {
        int x=106+i*190;
        prop(i,0,x+18,547,148);
        if (interactive || g->page==INTRO) {
            if (g->tag[i]) {
                rect(x+126,562,38,29,0xe1c28eff);
                mid(x+126,562,38,29,16,INK,fmt("%d",20+i));
            }
            if (!interactive) continue;
            rect(x+7,691,160,34,0x181616e6);
            mid(x+7,691,160,34,18,g->claim[i]?SAGE:MILK,
                g->claim[i]?fmt("%s  %02d",props[i].name,g->claim[i]):props[i].name);
            button(x,548,174,181,"",OPEN,i,CLEAR);
        }
    }
}
static void title(const Game *g) {
    tabletop(g,false);
    rect(0,0,1344,756,0x07111645);
    rect(298,93,748,414,0x0d141a60);
    rect(474,166,98,2,LINE); rect(772,166,98,2,LINE);
    mid(492,147,360,40,20,GOLD,"白 沙 站　／　一 夜 版");
    mid(274,193,800,100,76,0x17100aff,"午夜失物招領");
    mid(272,188,800,100,76,MILK,"午夜失物招領");
    mid(312,303,720,40,25,GOLD,"最 後 一 次 叫 號");
    button(547,368,250,59,"開 始 值 班",START,0,PRIMARY);
    button(547,439,250,47,"結 局 試 玩",PREVIEW,PREVIEW_LISTEN,NORMAL);
    mid(222,696,900,38,19,MILK,"末班車已經開走。午夜以前，還有十八個人在等。");
}
static void dialogue(const char *speaker,const char *words) {
    image("ui/dialogue_box",292,365,760,174);
    left(328,382,693,37,20,0x78432bff,speaker);
    left(328,419,686,100,22,INK,words);
}
#include "opening.inc"

static void desk(const Game *g,Screen *s) {
    const Visitor *v=visitors+g->guest;
    int i=v->item;
    plaque(g);
    tabletop(g,true);
    window_guests(g,s);
    V base=canvas;
    s->dialog=group();
    dialogue(fmt("%02d 號　%s　／　%s",g->guest,v->name,props[i].name),v->answer[g->line]);
    int need=missing_evidence(g);
    for (int k=0;k<3;k++) {
        if (k==2 && need) {
            button(24,360,216,49,need>0?fmt("先%s",props[i].action[need-1]):fmt("先讀%s",documents[-need-1].title),
                   need>0?OPEN:FILES,need>0?i:0,NORMAL);
            continue;
        }
        button(24,242+59*k,216,49,v->question[k],TALK,k,k==g->line?SELECTED:NORMAL);
    }
    bool pinned=g->source[i]==-(g->guest*3+g->line);
    button(24,429,216,48,pinned?"取消釘選口供":"釘選這句口供",QUOTE,0,pinned?SELECTED:NORMAL);
    button(24,488,216,48,g->claim[i]==g->guest?"已暫記為物主":"暫記為物主",ASSIGN,g->guest,
           g->claim[i]==g->guest?SELECTED:NORMAL);
    button(1104,241,216,49,fmt("登記卡　%02d / 18",g->arrived),CARDS,0,NORMAL);
    button(1104,300,216,49,g->arrived<6?"回條與交接單":"回條與校時存根",FILES,0,NORMAL);
    button(1104,359,216,49,"領物單",LEDGER,0,NORMAL);
    button(1104,418,216,49,fmt("檢查%s",props[i].name),OPEN,i,NORMAL);
    bool done=g->arrived==18;
    button(1104,485,216,54,done?"複核結案":fmt("叫下一號　%02d",g->arrived+1),done?LEDGER:NEXT,0,PRIMARY);
    canvas=base;
}
static void overlay(const char *heading,const char *note,const char *back) {
    rect(0,0,1344,756,0x070d10a0);
    panel(112,46,1120,664);
    left(155,70,610,58,33,GOLD,heading);
    left(155,128,1000,40,18,SAGE,note);
    rect(156,179,1030,1,LINE);
    button(1030,77,156,47,back,BACK,0,NORMAL);
}
static const char *source(int id) {
    if (id>0) return documents[id-1].title;
    if (id<0) return fmt("%02d 號 · %s",-id/3,visitors[-id/3].question[-id%3]);
    return "未附紀錄";
}
static const char *claim(const Game *g,int i) {
    return g->claim[i]?fmt("%02d 號",g->claim[i]):"暫留轉送";
}
static void inspect(const Game *g) {
    int i=g->item,k=g->view;
    const Prop *p=props+i;
    overlay(p->name,g->tag[i]?"試換只記一對號牌，選原號可還原。試掛只做筆記，最後依領物單判定。":
        "每件失物可釘選一項特徵和一份紀錄。查看細節後，可以回窗口向來客出示。",
        g->inspecting_comparison?"回到比對":"回到窗口");
    rect(153,211,374,374,0x0b1213ff);
    prop(i,k,168,226,344);
    button(153,607,374,48,"查看外觀",LOOK,0,k?NORMAL:SELECTED);
    for (int j=0;j<3 && p->action[j];j++)
        button(560+212*j,213,198,50,fmt("%s%s",g->seen[i]&(2u<<j)?"· ":"",p->action[j]),
               LOOK,j+1,k==j+1?SELECTED:NORMAL);
    left(562,282,610,76,23,MILK,k?p->clue[k-1]:"點上方的按鈕檢查細節，再回窗口向來客出示。");
    if (k && !(i==RECORDER && k==3))
        button(560,375,200,45,g->pin[i]==k?"取消釘選":"釘選此特徵",PIN,0,PRIMARY);
    if (g->tag[i]) {
        left(560,435,239,48,19,GOLD,fmt("原掛 %d　試換號牌",20+i));
        for (int j=21;j<=23;j++)
            button(805+(j-21)*85,435,72,46,fmt("%d",j),SWAP,j,g->tag[i]==j?SELECTED:NORMAL);
    }
    rect(560,506,620,1,LINE);
    left(560,527,625,55,18,SAGE,g->pin[i]?p->clue[g->pin[i]-1]:"尚未釘選實物特徵");
    left(560,594,397,60,19,MILK,fmt("%s　／　%s",claim(g,i),source(g->source[i])));
    button(1010,606,172,48,"編輯領物單",LEDGER,0,NORMAL);
}

static void cards(const Game *g) {
    overlay("來客登記卡","點選已登記的來客，請對方回到窗口補問。回問與查證都不會推進時間。","回到窗口");
    for (int id=1;id<=18;id++) {
        int x=155+(id-1)%3*348, y=199+(id-1)/3*81;
        if (id>g->arrived) {
            mid(x,y,328,68,18,LINE,fmt("%02d　等待叫號",id));
            continue;
        }
        button(x,y,328,69,"",RECALL,id,id==g->guest?SELECTED:NORMAL);
        portrait(id,x+36,y+65,61);
        left(x+76,y+6,250,30,18,MILK,fmt("%02d　%s",id,visitors[id].name));
        left(x+76,y+36,250,26,16,SAGE,fmt("%s　%s",props[visitors[id].item].name,
            g->asked[id]==7?"已問完":"可追問"));
    }
}
static void papers(const Game *g) {
    overlay("拾獲紀錄","把一份紀錄釘到失物上，會取代該物品原先附上的文件或口供。","回到窗口");
    for (int i=0;i<(g->arrived>=6?5:4);i++)
        button(155,211+69*i,226,54,documents[i].title,READ,i,g->paper==i?SELECTED:NORMAL);
    image("ui/dialogue_box",406,202,780,229);
    left(450,226,690,40,24,INK,documents[g->paper].title);
    left(450,273,690,123,22,INK,documents[g->paper].text);
    left(421,446,680,42,20,SAGE,"釘選到失物　／　再按一次移除");
    for (int i=0;i<COUNT;i++)
        button(421+256*(i%3),506+69*(i/3),240,53,props[i].name,ATTACH,i,
               g->source[i]==g->paper+1?SELECTED:NORMAL);
}
static void form(const Game *g) {
    overlay("領物單","點「比對」看三人的說法。選號碼暫記物主，沒選就會轉送。物品旁的數字是試掛號牌。","回到窗口");
    for (int i=0;i<COUNT;i++) {
        int y=202+i*65;
        button(155,y,168,47,g->tag[i]?fmt("%s · %d",props[i].name,g->tag[i]):props[i].name,OPEN,i,NORMAL);
        int x=346;
        for (int id=1;id<=18;id++) if (visitors[id].item==i) {
            if (id<=g->arrived)
                button(x,y,64,47,fmt("%02d",id),ASSIGN,id,g->claim[i]==id?SELECTED:NORMAL);
            else mid(x,y,64,47,18,LINE,"—");
            x+=72;
        }
        // Encode the row in the clear button, regardless of the last inspected item.
        button(x,y,118,47,"暫留轉送",ASSIGN,-i-1,g->claim[i]?NORMAL:SELECTED);
        button(704,y,94,47,"比對",COMPARE_ITEM,i,NORMAL);
        left(809,y,125,47,16,SAGE,g->pin[i]?props[i].action[g->pin[i]-1]:"未釘特徵");
        left(935,y,255,47,17,MILK,source(g->source[i]));
    }
    rect(155,601,1031,1,LINE);
    left(155,615,780,58,19,GOLD,fmt("已登記 %02d / 18　　%s",g->arrived,
        g->arrived==18?"送出後交班員會回窗複核。":"叫到 18 號後才能送出。"));
    if (g->arrived==18) button(977,620,208,53,"準備結案",CHECK,0,PRIMARY);
}
static void compare_claims(const Game *g) {
    int i=g->item;
    const Prop *p=&props[i];
    panel(87,38,1170,680);
    left(126,57,780,57,30,GOLD,fmt("%s　／　比對認領紀錄",p->name));
    button(1042,64,172,45,"回領物單",BACK,0,NORMAL);
    const char *hint="同款失物可能有相似的特徵。請檢查兩處細節，再比對來客的說法。";
    if (g->tag[i]) {
        hint=(g->read&16)?
            "候車室牆鐘慢七分鐘。先把回條時間加回七分鐘，再依通報先後排出 21、22、23 號。":
            "三張回條不一定用同一座鐘。先查看交接單，再核對拾獲地點和物品特徵。";
    }
    left(128,114,1090,40,19,SAGE,hint);
    prop(i,0,129,156,94);
    for (int j=0;j<3 && p->action[j];j++) {
        if (i==RECORDER && j==2) break;
        bool known=g->seen[i]&(2u<<j);
        left(244,155+j*32,720,32,19,MILK,known?p->clue[j]:fmt("尚未檢查　%s",p->action[j]));
    }
    button(1034,175,180,48,"檢查失物",OPEN,i,NORMAL);
    if (g->tag[i]) left(719,221,445,31,17,GOLD,
        fmt("桌上掛 %d 號　／　試掛 %d 號",20+i,g->tag[i]));
    int col=0;
    for (int id=1;id<=18;id++) if (visitors[id].item==i) {
        int x=123+370*col++;
        rect(x,259,351,353,0x263032ff);
        if (id>g->arrived) {
            mid(x,390,351,60,20,LINE,"尚未登記");
            continue;
        }
        const Visitor *v=visitors+id;
        left(x+15,270,322,42,19,GOLD,fmt("%02d　%s",id,v->name));
        for (int k=0;k<3;k++) {
            bool known=g->asked[id]&(1u<<k);
            left(x+15,315+80*k,321,78,15,known?MILK:SAGE,
                 known?v->answer[k]:k==1?"尚未追問":"尚未出示線索");
        }
        button(x+14,562,148,38,"叫回補問",RECALL,id,NORMAL);
        button(x+178,562,158,38,g->claim[i]==id?"已選為物主":"選為物主",ASSIGN,id,
               g->claim[i]==id?SELECTED:NORMAL);
    }
    left(131,635,842,49,19,SAGE,fmt("目前選擇　%s　　　所附紀錄　%s",claim(g,i),source(g->source[i])));
    button(1033,635,180,46,"暫留轉送",ASSIGN,-i-1,g->claim[i]?NORMAL:SELECTED);
}
static void preview_form(const Game *g) {
    static const char *const routes[]={"一起聽錄音","照單交還","暫留轉送"};
    static const char *const hints[]={
        "交還錄音機後，請兩位來客回到窗口，一起聽那段錄音。",
        "將錄音機交給物主，讓他自己去找另一位來客。",
        "把錄音機留在站裡，交由總站接手查證。"
    };
    panel(202,61,940,634);
    left(254,94,560,52,31,GOLD,"結案單　／　結局試玩");
    button(942,98,148,44,"回到標題",BACK,0,NORMAL);
    for (int i=0;i<3;i++) {
        Preview route=PREVIEW_LISTEN+i;
        button(254+i*284,173,268,54,routes[i],PREVIEW,route,g->preview==route?SELECTED:NORMAL);
    }
    mid(254,242,836,45,21,SAGE,hints[g->preview-PREVIEW_LISTEN]);
    rect(254,300,836,1,LINE);
    rect(672,322,1,219,LINE);
    for (int i=0;i<COUNT;i++) {
        int x=262+432*(i%2),y=316+77*(i/2);
        prop(i,0,x,y,74);
        left(x+90,y,161,74,21,MILK,props[i].name);
        mid(x+253,y,128,74,21,i==RECORDER?GOLD:SAGE,claim(g,i));
    }
    rect(254,563,836,1,LINE);
    int held=totals(g).held;
    left(254,599,364,56,19,MILK,fmt("交還 %d 件　／　暫留 %d 件",COUNT-held,held));
    button(640,599,197,56,"逐件複核",SEAL,0,NORMAL);
    button(855,599,235,56,"直接看尾聲",QUICK_CLOSE,0,PRIMARY);
}
static void confirm(const Game *g) {
    if (g->preview) { preview_form(g); return; }
    int held=0;
    for (int i=0;i<COUNT;i++) held+=!g->claim[i];
    panel(308,206,728,344);
    mid(340,253,664,60,31,GOLD,"午夜將至，送出結案單？");
    mid(340,331,664,57,21,MILK,fmt("申請交還 %d 件，暫留 %d 件。送出後無法改判。",COUNT-held,held));
    button(407,436,241,55,"繼續核對",BACK,0,NORMAL);
    button(696,436,241,55,"送出結案單",SEAL,0,PRIMARY);
}
static void results(const Game *g) {
    int i=review_item(g),id=g->claim[i],ref=g->source[i];
    const Prop *p=props+i;
    panel(150,86,1044,583);
    left(200,122,920,60,30,GOLD,fmt("交班複核　%02d / 06　　%s",g->review+1,p->name));
    rect(200,196,942,1,LINE);
    if (id) portrait(id,370,552,333);
    else prop(i,0,205,219,323);
    left(575,237,565,57,26,matched(g,i)?SAGE:RED,
        fmt("%s　／　%s",claim(g,i),!id?"轉送總站":matched(g,i)?"已交還":"退件轉送"));
    const char *msg;
    if (id) msg=matched(g,i)?returns[id]:mistakes[id];
    else if (ref || g->pin[i]) {
        const char *note=ref<0?visitors[-ref/3].answer[-ref%3]:source(ref);
        msg=fmt("%s\n%s",g->pin[i]?p->clue[g->pin[i]-1]:"未附實物特徵",note);
    } else msg="未確認物主，請複核三張申報。";
    if (i==RECORDER && matched(g,i)) msg="錄音機交還了。穿舊站務外套的人沒有離開，轉身望向候車室。";
    left(575,315,550,203,22,MILK,msg);
    left(200,575,680,54,17,SAGE,"對講通報已調回，交付前再次核對拾獲地點與實物。");
    button(930,568,208,56,g->review==5?"最後交班":"下一件",CONTINUE,0,PRIMARY);
}
#include "ending.inc"

void draw(const Game *g,V layer,Screen *s,bool muted) {
    canvas=layer;
    if (g->page==INTRO) s->stage=group();
    station(g);
    switch (g->page) {
    case TITLE: title(g); break;
    case INTRO: intro(g,s,layer); break;
    case DESK: desk(g,s); break;
    case SLIP:
        plaque(g);
        tabletop(g,false);
        window_guests(g,s);
        s->dialog=group();
        dialogue("06 號　／　收到校時存根","我剛去對過鐘。這張存根本來要夾進交班簿，你先拿去看看。候車室那座鐘，走得有點慢。");
        button(506,595,332,56,"收進文件，繼續登記",BACK,0,PRIMARY);
        break;
    case INSPECT: inspect(g); break;
    case RECORDS: cards(g); break;
    case PAPERS: papers(g); break;
    case FORM: form(g); break;
    case COMPARE: compare_claims(g); break;
    case CONFIRM: confirm(g); break;
    case RESULTS:
        results(g);
        if (review_item(g)==CAMERA && matched(g,CAMERA)) {
            s->flash=group();
            rect(0,0,1344,756,0xfff3d6da);
        }
        break;
    case ENDING: case SUMMARY: case LIGHTS_OUT: finale(g,s); break;
    }
    canvas=layer;
    if (g->page==LIGHTS_OUT) return;
    if (g->preview && g->page!=CONFIRM)
        button(24,15,134,40,"重選結局",PREVIEW,g->preview,NORMAL);
    s->mute=object(button(1210,15,110,36,muted?"音效　關":"音效　開",MUTE,0,NORMAL));
}
