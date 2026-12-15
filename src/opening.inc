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
static void reveal_dialog(void *dialog,double alpha) {
    opacity(dialog,alpha);
    move(dialog,0,8*(1-alpha));
}
static void window_clip(void) {
    canvas=control("Control",298,93,748,414);
    CALL(canvas,"set_clip_contents",boolean(true));
}
// The original 384 x 448 portraits have different transparent margins above the hair or hat.
static int guest_y(int id) {
    static const int margin[]={0,103,100,101,105,98,113,82,95,93,89,94,84,71,83,99,95,85,107};
    return 28-margin[id];
}
static void window_guests(const Game *g,Screen *s) {
    V base=canvas;
    window_clip();
    if (s->entering && s->previous)
        s->departing=object(image(fmt("visitors/visitor_%02d",s->previous),182,guest_y(s->previous),384,448));
    V visitor=image(fmt("visitors/visitor_%02d",g->guest),182,guest_y(g->guest),384,448);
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
    if (g->page!=INTRO && g->page!=DESK && g->page!=SLIP && g->page<ENDING) return;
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
    if (g->page==INTRO || g->page>=ENDING) return;
    image("finale/ending/sign_open",867,92,173,70);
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
    image("finale/ending/sign_open",0,0,173,70);
    CALL(canvas,"set_pivot_offset",vector(86,35));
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
    image("finale/ending/transfer_carton",0,-12,172,122);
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
        "午夜前，核對清楚就還給人家。拿不準的，寫張便條，\n連同失物一起裝箱。明天，這扇窗就不開了。",
        "21 到 23 號裡，有兩張牌掛反了。\n先把回條上的時間對準櫃檯的鐘，再照通報順序排。"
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
    double t=intro_time(g->elapsed);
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
    move(s->sign,867,92+26*(1-ramp(t,23.9,24.4)));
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
static void animate_finale(const Game *g,Screen *s);
void animate(const Game *g,Screen *s) {
    if (s->outgoing_dialog) {
        double elapsed=g->page==ENDING?g->elapsed:s->time;
        double fade=ramp(elapsed,0,g->page==ENDING?.27:.46);
        reveal_dialog(s->outgoing_dialog,1-fade);
        if (fade>=1) {
            CALL(node(s->outgoing_dialog),"hide");
            CALL(node(s->outgoing_dialog),"queue_free");
            s->outgoing_dialog=NULL;
        }
    }
    if (g->page>=ENDING) { animate_finale(g,s); return; }
    if (g->page==INTRO) { cinematic(g,s); return; }
    double t=s->time;
    if (s->flash) opacity(s->flash,1-ramp(t,0,.27));
    if (!s->entering) return;
    double leave=ramp(t,0,.78),enter=ramp(t,s->previous?.46:0,1.39);
    // Keep the base of each cropped portrait below the sill while the paper is absent.
    if (s->departing) {
        double y=guest_y(s->previous);
        move(s->departing,182-585*leave,y+(-34-y)*ramp(t,0,.37)+5*fabs(sin(leave*10)));
    }
    double speak=ramp(t,1.20,DESK_READY);
    double y=-34+(guest_y(g->guest)+34)*speak;
    move(s->arriving,182+585*(1-enter),y+5*fabs(sin(enter*10))*(1-enter));
    reveal_dialog(s->dialog,speak);
}
