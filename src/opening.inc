// The window, desk, and clock share their coordinates with the playable scene.
// Groups are owned by the layer. Only transforms change between frames.
static void *group(void) {
    canvas=control("Control",0,0,1344,756);
    return object(canvas);
}
static void move(void *p,double x,double y) {
    CALL(node(p),"set_position",vector(round(x),round(y)));
}
static double ramp(double t,double a,double b) {
    double u=fmin(1,fmax(0,(t-a)/(b-a)));
    return u*u*(3-2*u);
}
static void opacity(void *p,double alpha) {
    CALL(node(p),"set_modulate",color(0xffffff00u|(unsigned)round(255*fmin(1,fmax(0,alpha)))));
}
static void window_clip(void) {
    canvas=control("Control",298,93,748,414);
    CALL(canvas,"set_clip_contents",boolean(true));
}
static void window_guests(const Game *g,Screen *s) {
    V base=canvas;
    window_clip();
    if (s->entering && s->previous)
        s->departing=object(image(fmt("visitors/visitor_%02d",s->previous),168,-58,412,481));
    V visitor=image(fmt("visitors/visitor_%02d",g->guest),168,-58,412,481);
    if (s->entering) s->arriving=object(visitor);
    canvas=base;
}
static void station(const Game *g) {
    image("backgrounds/station_counter",0,0,1344,756);
    V rain=control("ColorRect",298,93,748,414);
    V shader=CALL(singleton("ResourceLoader"),"load",string("res://assets/glass.gdshader"));
    V glass=make("ShaderMaterial");
    CALL(glass,"set_shader",shader);
    CALL(rain,"set_material",glass);
    if (g->page!=INTRO && g->page!=DESK && g->page!=SLIP) return;
    // Brass reading light and a bound ledger at the near corners.
    rect(43,628,68,12,0x191614ff);
    rect(51,624,52,6,LINE);
    rect(66,549,12,76,0x382e24ff);
    rect(69,550,4,69,LINE);
    rect(63,519,23,13,0x171f1cff);
    rect(68,521,13,8,LINE);
    for (int j=0;j<7;j++) {
        int x=48-j*4,y=528+j*6;
        rect(x-3,y,60+8*j,6,0x1b211fff);
        rect(x,y,54+8*j,6,j==6?GOLD:0x32433cff);
        if (j<6) {
            rect(x+6,y,10,6,0x4d5c4bff);
            rect(89+j*3,y,10+j,6,0x28312bff);
        }
    }
    rect(36,570,78,5,0xffebafff);
    for (int j=1;j<=10;j++) rect(36-3*j,575+5*j,78+6*j,5,0xffba4800u+(11-j)*3);
    rect(1217,571,96,113,0x231b15ff);
    rect(1221,574,87,104,0xe3c898ff);
    rect(1217,570,88,104,0x664435ff);
    rect(1222,570,6,104,0x3e2c22ff);
    for (int j=0;j<4;j++) rect(1209,578+26*j,20,5,LINE);
    rect(1234,586,65,31,0xe3c898ff);
    mid(1234,586,65,31,16,INK,"登記簿");
    if (g->page==INTRO) return;
    rect(890,104,143,41,0x263b33f3);
    mid(890,104,143,41,19,MILK,"營 業 中");
}
static void intro(const Game *g,Screen *s,V layer) {
    V stage=canvas;
    window_clip();
    const char *poses[]={"box","handoff","idle"};
    for (int j=0;j<3;j++)
        s->clerk[j]=object(image(fmt("staff/shift_clerk_%s",poses[j]),182,-34,384,448));
    canvas=stage;
    s->notice=group();
    rect(313,141,166,79,0xdac692fa);
    rect(326,152,140,2,0x92442aff);
    mid(315,156,162,49,20,0x7e3522ff,"本站停止營運");
    rect(326,207,140,2,0x92442aff);
    canvas=stage;
    s->sign=group();
    rect(0,0,143,41,0x263b33ff);
    mid(0,0,143,41,19,MILK,"營 業 中");
    CALL(canvas,"set_pivot_offset",vector(71,20));
    canvas=stage;
    s->clock=group();
    panel(34,67,176,136);
    mid(34,78,176,36,21,MILK,"白 沙 站");
    rect(53,120,138,1,LINE);
    mid(34,128,176,50,35,GOLD,"23:49");
    mid(34,170,176,23,14,SAGE,"櫃 檯 標 準 鐘");
    s->late=group();
    rect(44,126,156,43,0x131b1cff);
    mid(34,128,176,50,35,GOLD,"23:51");
    canvas=stage;
    s->badge=group();
    panel(1134,67,176,136);
    mid(1134,79,176,36,18,MILK,"招 領 窗 口");
    rect(1151,120,142,1,LINE);
    mid(1134,122,176,70,44,GOLD,"01");
    canvas=stage;
    tabletop(g,false);
    s->box=group();
    rect(0,0,172,104,0x513524ff);
    rect(4,4,164,30,0x2c2019ff);
    rect(4,36,164,65,0x996a42ff);
    rect(10,38,13,61,0xad8057ff);
    rect(143,38,13,61,0xad8057ff);
    rect(4,94,164,7,0x7e5639ff);
    rect(0,32,172,7,0xc39261ff);
    rect(39,51,98,37,0xe7c996ff);
    mid(39,51,98,37,19,INK,"轉 送 箱");
    canvas=stage;
    s->sheet=group();
    rect(0,0,618,68,0x453125ff);
    rect(3,3,612,62,0xf2d9a7ff);
    left(26,0,210,68,22,INK,"標籤交接單");
    for (int j=0;j<3;j++) {
        rect(220+j*127,11,96,46,0x935735ff);
        mid(220+j*127,11,96,46,28,MILK,fmt("%d",21+j));
    }
    const char *place[]={"月台長椅","候車室第三排","末班車第三節"};
    const char *time[]={"23:42","23:38","23:47"};
    for (int j=0;j<3;j++) {
        canvas=stage;
        s->receipts[j]=group();
        rect(4,6,194,108,0x1c1617bc);
        rect(0,0,194,108,0xe9d3a6ff);
        mid(0,6,194,36,20,INK,place[j]);
        rect(15,46,164,2,LINE);
        mid(0,49,194,53,30,0x622e1cff,time[j]);
    }
    canvas=stage;
    s->highlight=group();
    // Cuff, hand and fingertip point from the clerk's side of the glass.
    rect(-22,-69,54,29,0x292730ff);
    rect(-19,-69,48,23,0x514c55ff);
    rect(-16,-45,43,28,0x693f2eff);
    rect(-14,-44,39,23,0xd19873ff);
    rect(-7,-27,15,30,0x683c2fff);
    rect(-5,-29,11,29,0xe3ab85ff);
    rect(-3,-10,7,7,0xf1c199ff);
    canvas=layer;
    const char *text[]={
        "午夜前能核對的就交還。拿不準的寫清楚，裝這箱。\n明天不用來開門了。",
        "21 到 23 有兩張號牌掛反了，只有這兩張互換。\n號碼照通報先後排，櫃檯標準鐘沒調過。"
    };
    for (int j=0;j<2;j++) {
        canvas=layer;
        s->caption[j]=group();
        rect(265,12,814,105,0x101619ed);
        rect(265,12,5,105,GOLD);
        mid(280,16,127,96,22,GOLD,"交班員");
        left(414,15,656,99,23,MILK,text[j]);
    }
    canvas=layer;
    s->dark=group();
    rect(0,0,1344,756,0x020305ff);
    canvas=layer;
    s->lamp=group();
    rect(0,0,1344,756,0xffbc5c33);
    canvas=layer;
    s->station=group();
    panel(436,264,472,112);
    mid(436,264,472,112,36,MILK,"白沙站　｜　23:51");
    canvas=layer;
    s->skip=object(button(1120,666,186,48,"略過開場  ›",SKIP,0,NORMAL));
}

static void cinematic(const Game *g,Screen *s) {
    double t=g->elapsed;
    double lit=g->skipped ? ramp(t,28.7,29.02) : ramp(t,2.35,2.62);
    opacity(s->dark,1-lit);
    opacity(s->lamp,lit*(1-ramp(t,g->skipped?29:2.62,g->skipped?29.4:3.6)));
    CALL(node(s->skip),"set_visible",boolean(t<28.7));
    // Look up from the desk, lean in over the slips, then settle at game scale.
    double down=1-ramp(t,3.45,5.4);
    double focus=ramp(t,11.4,14.4)-ramp(t,17.9,19.3);
    double clock=ramp(t,18.6,19.6)-ramp(t,20.5,21.5);
    double zoom=1+.06*down+.11*focus+.16*clock;
    CALL(node(s->stage),"set_scale",vector(zoom,zoom));
    move(s->stage,-672*(zoom-1)+92*clock,-756*.06*down-443*.11*focus-14*clock);
    double enter=ramp(t,4,5.85), exit=ramp(t,21,23.25);
    for (int j=0;j<3;j++) {
        int pose=t<6.45?0:(t<8.8 || (t>=11 && t<18.8))?1:2;
        opacity(s->clerk[j],pose==j);
        move(s->clerk[j],182+590*(1-enter-exit),-34+fabs(sin(16*(enter+exit)))*5);
    }
    opacity(s->notice,1-ramp(t,23,25));
    move(s->sign,890,104+26*(1-ramp(t,23.9,24.4)));
    CALL(node(s->sign),"set_rotation",number(-.09*(1-ramp(t,23.8,24.45))));
    CALL(node(s->sign),"set_scale",vector(1,fmax(.04,fabs(1-2*ramp(t,23.8,24.45)))));
    double hand=ramp(t,6.42,7.62);
    double take=ramp(t,3.8,4.5);
    move(s->box,586-527*hand-527*(1-take),376+51*hand+51*(1-take));
    opacity(s->box,(1-take+ramp(t,6.4,6.48))*(1-ramp(t,24.8,26.2)));
    opacity(s->sheet,ramp(t,11,11.35)*(1-ramp(t,21,21.8)));
    move(s->sheet,363,248+66*ramp(t,11,11.7));
    for (int j=0;j<3;j++) {
        double slide=ramp(t,8.1+j*.18,8.7+j*.18);
        move(s->receipts[j],575+(j-1)*212*slide,351+51*slide);
        opacity(s->receipts[j],slide*(1-ramp(t,25.6,26.7)));
    }
    double point=631+127*(ramp(t,12.55,13.18)+ramp(t,13.35,13.98));
    double sweep=ramp(t,14.25,15.03);
    point+=(460-point)*sweep+424*ramp(t,15.05,16.2)-212*ramp(t,16.3,16.95);
    move(s->highlight,point,326+80*sweep-10*fabs(sin((t-12.4)*3.927))*(1-sweep));
    opacity(s->highlight,ramp(t,11.8,12.26)*(1-ramp(t,17.65,18.28)));
    opacity(s->clock,(.65+.35*ramp(t,18.65,19.4))*(1-focus));
    opacity(s->late,t>=25.4);
    opacity(s->badge,ramp(t,25.4,25.65));
    opacity(s->caption[0],ramp(t,4.55,4.87)*(1-ramp(t,10.6,11)));
    opacity(s->caption[1],ramp(t,11,11.28)*(1-ramp(t,20.7,21)));
    opacity(s->station,lit*ramp(t,26.1,26.8)*(1-ramp(t,29.5,30)));
}
void animate(const Game *g,Screen *s) {
    if (g->page==INTRO) { cinematic(g,s); return; }
    double t=s->time;
    if (s->flash) opacity(s->flash,1-ramp(t,0,.27));
    if (g->page==ENDING) {
        if (s->arriving) {
            double u=ramp(t,0,1.35);
            move(s->arriving,751-375*u,-34+5*fabs(sin(u*10)));
            move(s->departing,183-162*u,-34);
        } else if (s->departing) {
            double u=ramp(t,0,1.35);
            move(s->departing,183-580*u,-34+5*fabs(sin(u*10)));
        }
        return;
    }
    if (!s->entering) return;
    double leave=ramp(t,0,.78),enter=ramp(t,s->previous?.46:0,1.39);
    if (s->departing)
        move(s->departing,168-585*leave,-58+6*fabs(sin(leave*10)));
    move(s->arriving,168+585*(1-enter),-58+6*fabs(sin(enter*10)));
    opacity(s->dialog,ramp(t,.83,1.38));
    move(s->dialog,0,10*(1-ramp(t,.83,1.38)));
}
