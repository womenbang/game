// HUAM 74f80e8. Each scene owns its layers until the next beat of the story.
static void *layer_in(V parent) {
    canvas=parent;
    return group();
}
static void *actor(V window,int id,int x) {
    canvas=window;
    return object(image(fmt("visitors/visitor_%02d",id),x,-34,384,448));
}
static void *caption_bar(V base,Screen *s) {
    void *bar=layer_in(base);
    rect(335,624,674,72,0x0d1115eb);
    rect(335,624,674,2,LINE);
    V text=control("Label",350,624,644,72);
    font(text,25,MILK);
    CALL(text,"set_horizontal_alignment",integer(1));
    CALL(text,"set_vertical_alignment",integer(1));
    s->subtitle=object(text);
    return bar;
}
static void captions(Screen *s,const char *words) {
    CALL(node(s->subtitle),"set_text",string(words));
    opacity(s->dialog,words[0]!=0);
}
static void report_details(const Game *g,int i) {
    int id=g->claim[i],ref=g->source[i];
    panel(265,143,814,476);
    left(316,180,704,54,29,GOLD,fmt("%s　／　%s",props[i].name,
        !id?"交接單":matched(g,i)?"交還紀錄":"退件複核"));
    rect(316,250,711,1,LINE);
    prop(i,0,311,293,166);
    if (id) {
        left(500,278,522,45,21,SAGE,fmt("%02d 號　%s",id,visitors[id].name));
        left(500,335,523,147,21,MILK,matched(g,i)?proof[i]:
            fmt("%s\n失物已裝入轉送箱。",mistakes[id]));
    } else {
        const char *note=ref>0?documents[ref-1].text:ref<0?
            visitors[-ref/3].answer[-ref%3]:"";
        left(500,263,529,74,19,SAGE,g->pin[i]?props[i].clue[g->pin[i]-1]:
            ref?"未附實物特徵":"未確認物主，請複核三張申報。");
        if (ref) left(500,335,530,171,18,MILK,fmt("%s\n%s",source(ref),note));
    }
    button(557,525,230,53,"回到結算單",DETAIL,-1,PRIMARY);
}
static void close_button(void) {
    V b=button(646,580,150,45,"收 班",REPLAY,0,NORMAL);
    const char *states[]={"normal","hover","pressed"};
    for (int i=0;i<3;i++) {
        V box=make("StyleBoxTexture");
        CALL(box,"set_texture",texture(fmt("finale/ui/close_button_%s",states[i])));
        CALL(b,"add_theme_stylebox_override",string(states[i]),box);
    }
}
static void report(const Game *g,Screen *s,V base) {
    const uint32_t rust=0x783826ff, green=0x285147ff, brown=0x694724ff;
    Totals n=totals(g);
    s->sheet=layer_in(base);
    V sheet=canvas;
    image("finale/ui/results_paper",0,0,840,650);
    image("finale/ui/results_rules",0,0,840,650);
    left(45,29,390,31,17,INK,"白沙站　00:00");
    left(43,57,600,60,36,INK,"今晚的失物");
    s->totals=layer_in(sheet);
    left(45,124,242,41,23,green,fmt("已交還 %d 件",n.returned));
    left(313,124,236,41,23,rust,fmt("核對後退件 %d 件",n.rejected));
    left(575,124,220,41,23,brown,fmt("暫留轉送 %d 件",n.held));
    s->rows=layer_in(sheet);
    static const int order[]={UMBRELLA,CAMERA,LUNCHBOX,RECORDER,KEYS,SCARF};
    for (int j=0;j<COUNT;j++) {
        int i=order[j],id=g->claim[i],y=191+j*53;
        bool returned=matched(g,i);
        const char *state=!id?"held":returned?"returned":"rejected";
        image(fmt("finale/ui/item_icons/%s",props[i].folder),44,y-4,43,43);
        left(103,y-5,206,39,21,INK,props[i].name);
        image(fmt("finale/ui/status_%s",state),325,y-2,29,29);
        left(365,y-5,300,39,20,INK,!id?"暫留轉送總站":
             returned?fmt("已交還給 %02d 號",id):fmt("%02d 號認領，複核後退件",id));
        if (g->detail<0 && g->page==SUMMARY) {
            rect(692,y+28,87,1,LINE);
            V link=button(675,y-6,120,42,!id?"查看交接單":returned?"查看線索":"查看複核",DETAIL,i,CLEAR);
            CALL(link,"add_theme_color_override",string("font_color"),color(brown));
        }
    }
    left(45,577,380,49,21,INK,fmt("移交總站 %d 件",n.held+n.rejected));
    if (g->detail<0 && g->page==SUMMARY) close_button();
    canvas=base;
    if (g->detail>=0) {
        rect(0,0,1344,756,0x080e13af);
        report_details(g,g->detail);
    }
}
static void closing(const Game *g,Screen *s,V base) {
    s->far_light=object(image("finale/lighting/platform_far_off",0,0,1344,756));
    s->near_light=object(image("finale/lighting/platform_near_off",0,0,1344,756));
    s->book=object(image("finale/ending/ledger_open",515,580,314,177));
    s->closed_book=object(image("finale/ending/ledger_closed",515,580,314,177));
    CALL(node(s->book),"set_pivot_offset",vector(157,90));
    report(g,s,base);
    if (g->page==LIGHTS_OUT) {
        s->lamp_off=object(image("finale/lighting/desk_lamp_off",0,0,1344,756));
        s->dark=layer_in(base);
        rect(0,0,1344,756,0x000000ff);
        s->station=layer_in(base);
        mid(241,334,862,88,33,MILK,"白沙站已停止營運。");
    }
}
static void finale(const Game *g,Screen *s) {
    V base=canvas;
    Scene e=g->ending;
    if (g->page==ENDING) {
        window_clip();
        V window=canvas;
        bool box=totals(g).returned<COUNT;
        if (e==HANDOFF || e==CHOICE || e==TICKET) {
            s->clerk[0]=object(image("staff/shift_clerk_idle",182,-34,384,448));
            if (box) s->clerk[1]=object(image("staff/shift_clerk_box",182,-34,384,448));
            if (e==HANDOFF) {
                s->sheet=layer_in(base);
                image("finale/ending/verification_form",0,0,195,130);
                if (box) {
                    s->box=layer_in(base);
                    image("finale/ending/transfer_carton",0,0,206,146);
                }
            }
        }
        if (e>=CHOICE && e<=ANSWER) s->right_guest=actor(window,18,368);
        if ((e>=TOGETHER && e<=PAIR_EXIT) || e==TICKET || e==NOTE)
            s->left_guest=actor(window,13,0);
        if (e==PLATFORM) {
            canvas=window;
            s->right_guest=actor(window,18,368);
            // The window sill masks the lower edge of the distant portraits.
            s->left_guest=object(image("visitors/visitor_13",238,223,168,196));
            s->arriving=object(image("visitors/visitor_18",748,223,168,196));
            s->ticket=layer_in(window);
            image("finale/ending/train_ticket",0,0,47,26);
            s->recorder=layer_in(window);
            prop(RECORDER,0,0,0,55);
        }
        if (e==NOTE || e==TICKET) {
            s->ticket=layer_in(base);
            image("finale/ending/train_ticket",0,0,144,81);
            s->box=layer_in(base);
            image("finale/ending/transfer_carton",0,0,216,153);
            move(s->box,817,354);
            prop(RECORDER,0,146,54,125);
            if (e==NOTE) {
                s->note=layer_in(base);
                image("finale/ending/transfer_note_blank",0,0,280,149);
                s->written_note=object(image("finale/ending/transfer_note_written",0,0,280,149));
                s->dialog=caption_bar(base,s);
                move(s->dialog,0,20);
            }
        }
        if (e>=TOGETHER && e<=DIRECT) {
            s->recorder=layer_in(base);
            prop(RECORDER,0,0,0,153);
            if (e==PLAYBACK) {
                s->glint=layer_in(canvas);
                image("finale/ending/recorder_window_glint",53,43,48,16);
                s->dialog=caption_bar(base,s);
            }
        }
        const char *speaker=NULL,*words=NULL;
        switch (e) {
        case HANDOFF:
            speaker="交班員";
            words=box?"箱上的單子我帶走。明天總站的人會照著查。":
                "六件都交出去了。我去把走廊的燈關一關。";
            break;
        case CHOICE: speaker="18 號"; words=returns[18]; break;
        case TOGETHER: speaker="13 號"; words="原來你一直把它留在站裡。我只看見你往月台走，還以為你上了車。"; break;
        case PERMISSION: speaker="18 號"; words="現在要聽嗎？"; break;
        case MEMORY: speaker="13 號"; words="剛才那個是我媽。我一直記得她叫我別笑。原來，是她自己先笑了。"; break;
        case PROMISE: speaker="18 號"; words="帶子我回去複製一份給你。這回，你不用一直跑來問了。"; break;
        case DIRECT: speaker="18 號"; words="我去找她。大門還沒鎖吧？"; break;
        case ANSWER: speaker="你"; words="還沒有。"; break;
        case TICKET: speaker="13 號"; words="那就照你們的單子轉吧。下次要是有人問，麻煩你幫我記一下。開頭是三聲。"; break;
        default: break;
        }
        if (words) {
            canvas=base;
            dialogue(s,530,speaker,words);
            if (e==CHOICE) {
                button(387,677,280,52,"請兩位回到窗口",LISTEN,0,PRIMARY);
                button(684,677,244,52,"照單交還",LEAVE,0,NORMAL);
            } else button(1060,684,181,48,e==PERMISSION?"聽錄音":"下一句",CONTINUE,0,PRIMARY);
        }
    } else closing(g,s,base);
    s->sign=layer_in(base);
    move(s->sign,867,92);
    CALL(canvas,"set_pivot_offset",vector(86,35));
    s->front=object(image("finale/ending/sign_open",0,0,173,70));
    s->back=object(image("finale/ending/sign_closed",0,0,173,70));
    canvas=base;
}

static void animate_finale(const Game *g,Screen *s) {
    double t=g->elapsed;
    double shut=g->page==LIGHTS_OUT?4:g->page==SUMMARY?t:0;
    opacity(s->front,shut<.4);
    opacity(s->back,shut>=.4);
    CALL(node(s->sign),"set_scale",vector(1,fabs(1-2*ramp(shut,0,.8))));
    if (g->page!=ENDING) {
        opacity(s->far_light,ramp(shut,1.05,1.27));
        opacity(s->near_light,ramp(shut,1.62,1.86));
        double close=ramp(shut,.6,.96);
        CALL(node(s->book),"set_scale",vector(1-.18*close,1));
        opacity(s->book,1-close);
        opacity(s->closed_book,close);
        move(s->sheet,252,760-706*ramp(shut,2.1,2.88));
        opacity(s->totals,ramp(shut,2.8,3.05));
        opacity(s->rows,ramp(shut,3,3.3));
        opacity(s->sign,1-ramp(shut,2.15,2.6));
        if (s->dark) {
            opacity(s->lamp_off,ramp(t,0,.32));
            opacity(s->dark,ramp(t,.12,.7));
            opacity(s->station,ramp(t,.8,1.3)*(1-ramp(t,2.85,3.4)));
        }
        return;
    }
    Scene e=g->ending;
    if (s->clerk[0]) {
        double leave=e==HANDOFF?0:ramp(t,0,.7);
        double lift=s->clerk[1]?(e==HANDOFF?ramp(t,.75,1.26):1):0;
        move(s->clerk[0],182-590*leave,-34);
        opacity(s->clerk[0],1-lift);
        if (s->clerk[1]) {
            move(s->clerk[1],182-590*leave,-34);
            opacity(s->clerk[1],lift);
        }
    }
    if (e==HANDOFF) {
        double slide=ramp(t,0,.7),lift=ramp(t,.7,1.4);
        if (s->box) {
            move(s->box,273+300*lift,458-74*lift);
            opacity(s->box,1-ramp(t,1,1.3));
        }
        move(s->sheet,544-289*slide+333*lift,363+87*slide-96*lift);
        reveal_dialog(s->dialog,ramp(t,1,1.4));
    } else if (e==CHOICE || e==TICKET) {
        double u=ramp(t,.65,1.35);
        if (e==CHOICE) move(s->right_guest,752-384*u,-34);
        else move(s->left_guest,-385+494*u,-34);
        reveal_dialog(s->dialog,ramp(t,1.04,1.35));
    }
    if (e==TOGETHER) {
        double u=ramp(t,0,1.35);
        move(s->left_guest,-384+384*u,-34);
        reveal_dialog(s->dialog,ramp(t,1,1.35));
    }
    if (e==MEMORY) reveal_dialog(s->dialog,ramp(t,0,.32));
    if (e>=TOGETHER && e<=DIRECT) {
        double take=e==PAIR_EXIT || e==DIRECT?ramp(t,0,.74):0;
        double put=e==TOGETHER?1-ramp(t,.33,1.22):0;
        double press=e==PLAYBACK && t<.28?2:0;
        move(s->recorder,595+165*(take+put),366-50*(take+put)+press);
        opacity(s->recorder,1-take);
    }
    if (e==PERMISSION) move(s->left_guest,0,-34+10*(ramp(t,.18,.49)-ramp(t,.49,.8)));
    if (e==PLAYBACK) {
        captions(s,tape_caption(t));
        move(s->left_guest,10*ramp(t,7.4,8.2),-26-8*ramp(t,2.6,3.3));
        opacity(s->glint,ramp(t,3.35,4.15)*(1-ramp(t,5.45,6.05)));
    } else if (e==PAIR_EXIT) {
        move(s->left_guest,-399*ramp(t,.65,1.7),-34);
        move(s->right_guest,368-770*ramp(t,.86,2.1),-34);
    } else if (e==PLATFORM) {
        move(s->right_guest,368+392*ramp(t,0,.77),-34);
        double u=ramp(t,.6,1.72);
        move(s->arriving,750-345*u,223);
        move(s->ticket,392-93*ramp(t,.8,1.43),385);
        move(s->recorder,451-83*ramp(t,1.5,2.41),358);
        double fade=ramp(t,.55,.92)*(1-ramp(t,2.4,2.86));
        opacity(s->arriving,u*fade);
        opacity(s->left_guest,fade);
        opacity(s->ticket,fade);
        opacity(s->recorder,ramp(t,1.36,1.73)*fade);
    } else if (e==TICKET || e==NOTE) {
        double unfold=e==TICKET?ramp(t,.7,1.35):1-ramp(t,1,1.66);
        move(s->ticket,365,437);
        CALL(node(s->ticket),"set_scale",vector(unfold,1));
        if (e==NOTE) {
            double slide=ramp(t,.88,1.58);
            move(s->note,469+238*slide,520-125*slide);
            opacity(s->written_note,ramp(t,.32,.78));
            opacity(s->note,ramp(t,.1,.72));
            move(s->left_guest,109-510*ramp(t,1.44,2.48),-34);
            captions(s,t>=2.5 && t<5.1?"［現場閉站鐘響一聲］":"");
        }
    }
}
