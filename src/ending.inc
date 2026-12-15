// HUAM 74f80e8. Each scene owns its layers until the next beat of the story.
static void *layer_in(V parent) {
    canvas=parent;
    return group();
}
static void *actor(V window,int id,int x) {
    canvas=window;
    return object(image(fmt("visitors/visitor_%02d",id),x,-34,384,448));
}
static void transfer_box(void) {
    rect(0,0,208,110,0x482f21ff);
    rect(5,6,198,36,0x251d18ff);
    rect(4,41,200,64,0xa57043ff);
    rect(0,35,208,9,0xd09c65ff);
    rect(42,53,124,39,0xf1d8a5ff);
    mid(42,53,124,39,20,INK,"移交總站");
}
static void slip(const char *title) {
    rect(4,6,200,77,0x100d0ab0);
    rect(0,0,200,77,0xe8d1a3ff);
    mid(0,5,200,39,20,INK,title);
    rect(23,49,154,2,LINE);
    rect(23,60,121,2,LINE);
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
static void report(const Game *g,Screen *s,V base) {
    const uint32_t paper=0xe6cfa4ff, rust=0x783826ff, green=0x285147ff;
    Totals n=totals(g);
    s->sheet=layer_in(base);
    V sheet=canvas;
    rect(8,9,856,633,0x0b0806ad);
    rect(0,0,856,633,0x61452bff);
    rect(4,4,848,625,paper);
    rect(14,14,828,605,LINE);
    rect(16,16,824,601,paper);
    left(55,31,390,61,36,INK,"今晚的失物");
    mid(592,41,200,38,20,green,"白沙站　00:00");
    rect(52,101,750,3,INK);
    s->totals=layer_in(sheet);
    mid(49,111,756,55,21,rust,fmt("已交還 %d 件　　 核對後退件 %d 件　　 暫留轉送 %d 件",
        n.returned,n.rejected,n.held));
    s->rows=layer_in(sheet);
    static const int order[]={UMBRELLA,CAMERA,LUNCHBOX,RECORDER,KEYS,SCARF};
    for (int j=0;j<COUNT;j++) {
        int i=order[j],id=g->claim[i],y=173+j*60;
        rect(52,y-3,750,1,LINE);
        prop(i,0,53,y,54);
        left(124,y,167,54,21,INK,props[i].name);
        left(291,y,342,54,20,matched(g,i)?green:rust,!id?"暫留轉送總站":
             matched(g,i)?fmt("已交還給 %02d 號",id):fmt("%02d 號認領，複核後退件",id));
        if (g->detail<0 && g->page==SUMMARY)
            button(645,y+8,154,38,!id?"查看交接單":matched(g,i)?"查看線索":"查看複核",DETAIL,i,NORMAL);
    }
    rect(52,532,750,2,INK);
    left(57,543,380,57,21,INK,fmt("移交總站 %d 件",n.held+n.rejected));
    if (g->detail<0 && g->page==SUMMARY)
        button(616,548,183,48,"收 班",REPLAY,0,PRIMARY);
    canvas=base;
    if (g->detail>=0) {
        rect(0,0,1344,756,0x080e13af);
        report_details(g,g->detail);
    }
}
static void *platform_light(bool near_lamp) {
    V cover=control("ColorRect",298,93,748,414);
    V material=make("ShaderMaterial");
    CALL(material,"set_shader",CALL(singleton("ResourceLoader"),"load",string("res://assets/lamps.gdshader")));
    CALL(material,"set_shader_parameter",string("near_lamp"),boolean(near_lamp));
    CALL(cover,"set_material",material);
    return object(cover);
}
static void closing(const Game *g,Screen *s,V base) {
    s->far_light=platform_light(false);
    s->near_light=platform_light(true);
    s->book=layer_in(base);
    rect(0,0,88,104,0xe3c898ff);
    for (int j=0;j<6;j++) rect(10,15+13*j,66,1,LINE);
    move(s->book,1129,570);
    CALL(canvas,"set_pivot_offset",vector(88,0));
    report(g,s,base);
    if (g->page==LIGHTS_OUT) {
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
                slip("最後一張複核單");
                if (box) {
                    s->box=layer_in(base);
                    transfer_box();
                }
            }
        }
        if (e>=CHOICE && e<=ANSWER) s->right_guest=actor(window,18,368);
        if ((e>=TOGETHER && e<=PAIR_EXIT) || e==TICKET || e==NOTE)
            s->left_guest=actor(window,13,0);
        if (e==PLATFORM) {
            canvas=window;
            s->right_guest=actor(window,18,368);
            s->left_guest=object(image("visitors/visitor_13",440,165,133,155));
            s->arriving=object(image("visitors/visitor_18",625,165,133,155));
            rect(400,317,348,97,0x101820ff);
            rect(399,317,349,4,LINE);
            s->ticket=layer_in(window);
            rect(0,0,45,15,0xe2c698ff);
            s->recorder=layer_in(window);
            prop(RECORDER,0,0,0,55);
        }
        if (e==NOTE || e==TICKET) {
            s->ticket=layer_in(base);
            rect(0,0,177,66,0xdcc093ff);
            mid(3,4,171,39,19,INK,"白沙站　末班車");
            rect(15,49,144,3,LINE);
            s->box=layer_in(base);
            transfer_box();
            move(s->box,893,581);
            prop(RECORDER,0,201,-21,111);
            if (e==NOTE) {
                s->note=layer_in(base);
                rect(0,0,246,62,0xf9e8aaff);
                mid(0,0,246,62,19,INK,"錄音開頭是三聲鐘");
                s->dialog=caption_bar(base,s);
                move(s->dialog,-145,20);
            }
        }
        if (e>=TOGETHER && e<=DIRECT) {
            s->recorder=layer_in(base);
            prop(RECORDER,0,0,0,153);
            if (e==PLAYBACK) {
                s->glint=layer_in(canvas);
                rect(55,46,38,4,0xffeda1cf);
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
            s->dialog=layer_in(base);
            image("ui/dialogue_box",283,518,751,149);
            left(318,533,648,34,19,0x78432bff,speaker);
            left(318,568,680,78,22,INK,words);
            if (e==CHOICE && g->preview) {
                bool listen=g->preview==PREVIEW_LISTEN;
                button(532,677,280,52,listen?"請兩位回到窗口":"照單交還",listen?LISTEN:LEAVE,0,PRIMARY);
            } else if (e==CHOICE) {
                button(387,677,280,52,"請兩位回到窗口",LISTEN,0,PRIMARY);
                button(684,677,244,52,"照單交還",LEAVE,0,NORMAL);
            } else button(1060,684,181,48,e==PERMISSION?"聽錄音":"下一句",CONTINUE,0,PRIMARY);
        }
    } else closing(g,s,base);
    s->sign=layer_in(base);
    move(s->sign,890,104);
    CALL(canvas,"set_pivot_offset",vector(71,20));
    s->front=layer_in(node(s->sign));
    rect(0,0,143,41,0x263b33ff);
    mid(0,0,143,41,19,MILK,"營 業 中");
    s->back=layer_in(node(s->sign));
    rect(0,0,143,41,0x653d2dff);
    mid(0,0,143,41,19,MILK,"已 收 班");
    canvas=base;
}

static void animate_finale(const Game *g,Screen *s) {
    double t=g->elapsed;
    double shut=g->page==LIGHTS_OUT?4:g->page==SUMMARY?t:0;
    opacity(s->front,shut<.4);
    opacity(s->back,shut>=.4);
    CALL(node(s->sign),"set_scale",vector(1,fabs(1-2*ramp(shut,0,.8))));
    if (g->page!=ENDING) {
        opacity(s->far_light,ramp(shut,.8,1.45));
        opacity(s->near_light,ramp(shut,1.35,2.1));
        CALL(node(s->book),"set_scale",vector(1-ramp(shut,.8,1.4),1));
        move(s->sheet,244,760-699*ramp(shut,2.1,2.88));
        opacity(s->totals,ramp(shut,2.8,3.05));
        opacity(s->rows,ramp(shut,3,3.3));
        opacity(s->sign,1-ramp(shut,2.15,2.6));
        if (s->dark) {
            opacity(s->dark,ramp(t,0,.7));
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
        opacity(s->dialog,ramp(t,.7,1.4));
    } else if (e==CHOICE || e==TICKET) {
        double u=ramp(t,.65,1.35);
        if (e==CHOICE) move(s->right_guest,752-384*u,-34);
        else move(s->left_guest,-385+494*u,-34);
        opacity(s->dialog,u);
    }
    if (e==TOGETHER) {
        double u=ramp(t,0,1.35);
        move(s->left_guest,-384+384*u,-34);
        opacity(s->dialog,u);
    }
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
        move(s->arriving,750-180*u,165);
        move(s->ticket,553-104*ramp(t,.8,1.43),309);
        move(s->recorder,603-93*ramp(t,1.5,2.41),265);
        double fade=1-ramp(t,2.4,2.86);
        opacity(s->arriving,u*fade);
        opacity(s->left_guest,fade);
        opacity(s->ticket,fade);
        opacity(s->recorder,ramp(t,1.36,1.73)*fade);
    } else if (e==TICKET || e==NOTE) {
        double unfold=e==TICKET?ramp(t,.7,1.35):1-ramp(t,1,1.66);
        move(s->ticket,373,458);
        CALL(node(s->ticket),"set_scale",vector(unfold,1));
        if (e==NOTE) {
            move(s->note,543+108*ramp(t,.6,1.38),569);
            opacity(s->note,ramp(t,.1,.72));
            move(s->left_guest,109-510*ramp(t,1.44,2.48),-34);
            captions(s,t>=2.5 && t<5.1?"［現場閉站鐘響一聲］":"");
        }
    }
}
