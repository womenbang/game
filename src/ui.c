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
    button(547,389,250,59,"開 始 值 班",START,0,PRIMARY);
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
            button(24,360,216,49,need>0?"先檢查失物":"先查閱回條",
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
static void overlay(const char *heading,const char *note) {
    rect(0,0,1344,756,0x070d10a0);
    panel(112,46,1120,664);
    left(155,70,610,58,33,GOLD,heading);
    left(155,128,1000,40,18,SAGE,note);
    rect(156,179,1030,1,LINE);
    button(1030,77,156,47,"回到窗口",BACK,0,NORMAL);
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
    overlay(p->name,"點選檢查方式查看細節。每件失物可保留一項實物特徵和一份紀錄。");
    rect(153,211,374,374,0x0b1213ff);
    prop(i,k,168,226,344);
    button(153,607,374,48,"查看外觀",LOOK,0,k?NORMAL:SELECTED);
    for (int j=0;j<3 && p->action[j];j++)
        button(560+212*j,213,198,50,fmt("%s%s",g->seen[i]&(2u<<j)?"· ":"",p->action[j]),
               LOOK,j+1,k==j+1?SELECTED:NORMAL);
    left(562,282,610,76,23,MILK,k?p->clue[k-1]:"換個角度看看，也許會有新發現。");
    if (k && !(i==RECORDER && k==3))
        button(560,375,200,45,g->pin[i]==k?"取消釘選":"釘選此特徵",PIN,0,PRIMARY);
    if (g->tag[i]) {
        left(560,435,239,48,19,GOLD,fmt("目前掛 %d　試掛號牌",20+i));
        for (int j=21;j<=23;j++)
            button(805+(j-21)*85,435,72,46,fmt("%d",j),SWAP,j,g->tag[i]==j?SELECTED:NORMAL);
    }
    rect(560,506,620,1,LINE);
    left(560,527,625,55,18,SAGE,g->pin[i]?p->clue[g->pin[i]-1]:"尚未釘選實物特徵");
    left(560,594,397,60,19,MILK,fmt("%s　／　%s",claim(g,i),source(g->source[i])));
    button(1010,606,172,48,"編輯領物單",LEDGER,0,NORMAL);
}

static void cards(const Game *g) {
    overlay("來客登記卡","點選已登記的來客，請對方回到窗口補問。回問與查證都不會推進時間。");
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
    overlay("拾獲紀錄","把一份紀錄釘到失物上，會取代該物品原先附上的文件或口供。");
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
    overlay("領物單","點失物檢查，選登記號暫記物主。未指定的物品將暫留轉送，送出前都可以改判。");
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
        left(716,y,220,47,17,SAGE,g->pin[i]?props[i].action[g->pin[i]-1]:"未附實物");
        left(909,y,277,47,17,MILK,source(g->source[i]));
    }
    rect(155,601,1031,1,LINE);
    left(155,615,780,58,19,GOLD,fmt("已登記 %02d / 18　　%s",g->arrived,
        g->arrived==18?"送出後交班員會回窗複核。":"叫到 18 號後才能送出。"));
    if (g->arrived==18) button(977,620,208,53,"準備結案",CHECK,0,PRIMARY);
}
static void confirm(const Game *g) {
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
    button(930,568,208,56,g->review==5?"合上登記簿":"下一件",CONTINUE,0,PRIMARY);
}
static void ending(const Game *g,Screen *s) {
    static const char *names[]={"18 號","13 號","18 號","舊廣播","13 號","18 號","18 號","你","13 號","轉送箱"};
    static const char *words[]={
        "還有一位在等。你如果還有時間，我想請那位過來。",
        "原來你一直把它留在站裡。我只看見你去月台，還以為你帶上了車。我下車時才發現，連問都沒問過你。",
        "現在要聽嗎？　［13 號點頭。兩人靜了一會兒。］",
        "［三聲鐘。］車門開了，等人下完再上。［話尾停了一下，旁邊有人笑了一聲。］",
        "剛才那個是我媽。我從前都記得她叫我別笑，今天才聽見她是先笑的。",
        "帶子回去我複一份。這回你不用一直跑來問。",
        "我去找那位。大門還沒鎖吧？",
        "還沒有。［玻璃外兩個身影走到月台舊告示旁，一個人把錄音機放在另一個人的手上。］",
        "那就照你們的單子轉。下次如果有人問，幫我記一下，開頭是三聲。",
        "你把「三聲鐘」補寫在轉送箱外的便條上。這晚只聽見站內自己的閉站鐘。"
    };
    int e=g->ending;
    plaque(g);
    V base=canvas;
    window_clip();
    if (e==1 || e==7) {
        s->departing=object(image("visitors/visitor_18",183,-34,382,448));
        s->arriving=object(image("visitors/visitor_13",751,-34,382,448));
    } else if (e>=2 && e<=5) {
        image("visitors/visitor_18",21,-34,382,448);
        image("visitors/visitor_13",376,-34,382,448);
    } else if (e==9) s->departing=object(image("visitors/visitor_13",183,-34,382,448));
    else image(e==8?"visitors/visitor_13":"visitors/visitor_18",183,-34,382,448);
    canvas=base;
    dialogue(names[e],words[e]);
    if (e==0) {
        button(369,604,292,57,"請兩位回到窗口",LISTEN,0,PRIMARY);
        button(687,604,292,57,"照單交還",LEAVE,0,NORMAL);
    } else button(560,605,224,55,e==2?"聽錄音":"繼續",CONTINUE,0,PRIMARY);
}
static void summary(const Game *g) {
    rect(0,0,1344,756,0x050d10bb);
    panel(276,57,792,643);
    mid(318,88,708,57,34,GOLD,"白沙站　／　停止營運");
    int right=0,hold=0;
    for (int i=0;i<COUNT;i++) {
        int y=180+i*61;
        right+=matched(g,i);
        hold+=!g->claim[i];
        prop(i,0,374,y-5,58);
        left(464,y,240,50,21,MILK,props[i].name);
        left(753,y,244,50,21,matched(g,i)?SAGE:RED,
            matched(g,i)?fmt("交還 %02d 號",g->claim[i]):g->claim[i]?"退件轉送":"暫留轉送");
    }
    mid(300,547,744,46,21,MILK,fmt("交還 %d 件　　退件 %d 件　　暫留 %d 件",right,COUNT-right-hold,hold));
    button(558,611,228,53,"重新值班",REPLAY,0,PRIMARY);
}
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
        dialogue("06 號　／　收到校時存根","校時那邊也留了一張。我原本要塞去交班簿，趁你還沒封箱，順手給你。");
        button(506,595,332,56,"收進文件，繼續登記",BACK,0,PRIMARY);
        break;
    case INSPECT: inspect(g); break;
    case RECORDS: cards(g); break;
    case PAPERS: papers(g); break;
    case FORM: form(g); break;
    case CONFIRM: confirm(g); break;
    case RESULTS:
        results(g);
        if (review_item(g)==CAMERA && matched(g,CAMERA)) {
            s->flash=group();
            rect(0,0,1344,756,0xfff3d6da);
        }
        break;
    case ENDING: ending(g,s); break;
    case SUMMARY: summary(g); break;
    }
    canvas=layer;
    s->mute=object(button(1210,15,110,36,muted?"音效　關":"音效　開",MUTE,0,NORMAL));
}
