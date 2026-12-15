#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gdextension_interface.h"
#include "godot.h"

#define API(X) \
 X(VariantCall,variant_call) \
 X(VariantDestroy,variant_destroy) \
 X(VariantNewNil,variant_new_nil) \
 X(VariantBooleanize,variant_booleanize) \
 X(VariantGetPtrDestructor,variant_get_ptr_destructor) \
 X(GetVariantFromTypeConstructor,get_variant_from_type_constructor) \
 X(GetVariantToTypeConstructor,get_variant_to_type_constructor) \
 X(StringNewWithUtf8Chars,string_new_with_utf8_chars) \
 X(StringNameNewWithUtf8Chars,string_name_new_with_utf8_chars) \
 X(GlobalGetSingleton,global_get_singleton) \
 X(CallableCustomCreate2,callable_custom_create2) \
 X(ObjectGetInstanceId,object_get_instance_id) \
 X(ObjectSetInstance,object_set_instance) \
 X(ClassdbConstructObject3,classdb_construct_object3) \
 X(ClassdbRegisterExtensionClass6,classdb_register_extension_class6) \
 X(ClassdbUnregisterExtensionClass,classdb_unregister_extension_class)
#define DECLARE(type,name) static GDExtensionInterface##type name;
API(DECLARE)

typedef struct {
    Game game; Screen screen; Sound sound;
    void *root, *layer;
    double closing;
    int exit_code;
} Counter;
typedef struct { Counter *counter; Action action; int value; } Click;
static GDExtensionClassLibraryPtr library;
static Counter *active;
static uint64_t class_name, parent_name;

// Single-threaded frame arena. Controls retain their own copies of resources.
static Variant arena[16384];
static size_t used;
static V reserve(void) {
    if (used >= sizeof arena / sizeof *arena) abort();
    return &arena[used++];
}
static void release(size_t mark) {
    while (used>mark) variant_destroy(&arena[--used]);
}
#define TYPE(t) GDEXTENSION_VARIANT_TYPE_##t
static V pack(GDExtensionVariantType type, void *raw) {
    V ret=reserve();
    get_variant_from_type_constructor(type)(ret,raw);
    return ret;
}
V number(double n) { return pack(TYPE(FLOAT),&n); }
V node(void *ptr) { return pack(TYPE(OBJECT),&ptr); }
void *object(V v) {
    void *p=NULL;
    get_variant_to_type_constructor(TYPE(OBJECT))(&p,v);
    return p;
}
V integer(int64_t n) { return pack(TYPE(INT),&n); }
V boolean(bool b) { GDExtensionBool val=b; return pack(TYPE(BOOL),&val); }
V vector(float x, float y) { return pack(TYPE(VECTOR2),(float[]){x,y}); }
V color(uint32_t c) {
    return pack(TYPE(COLOR),(float[]){(c>>24)/255.f,((c>>16)&255)/255.f,
                                      ((c>>8)&255)/255.f,(c&255)/255.f});
}
V string(const char *s) {
    uint64_t str;
    string_new_with_utf8_chars(&str,s);
    V v=pack(TYPE(STRING),&str);
    variant_get_ptr_destructor(TYPE(STRING))(&str);
    return v;
}
V singleton(const char *name) {
    uint64_t id;
    string_name_new_with_utf8_chars(&id,name);
    void *p=global_get_singleton(&id);
    variant_get_ptr_destructor(TYPE(STRING_NAME))(&id);
    return pack(TYPE(OBJECT),&p);
}
V invoke(V self, const char *method, V *args, int count) {
    uint64_t id;
    const void *argv[8];
    if (count>8) abort();
    for (int i=0;i<count;i++) argv[i]=args[i];
    string_name_new_with_utf8_chars(&id,method);
    GDExtensionCallError error={0};
    V ret=reserve();
    variant_call(self,&id,argv,count,ret,&error);
    variant_get_ptr_destructor(TYPE(STRING_NAME))(&id);
    if (error.error) fprintf(stderr,"midnight: %s failed (%d, argument %d, expected %d)\n",
                             method,error.error,error.argument,error.expected);
    return ret;
}
V make(const char *type) { return CALL(singleton("ClassDB"),"instantiate",string(type)); }

// Let the audio mixer retire active WAV playbacks before freeing the scene.
static void close_game(Counter *c,int code) {
    if (c->closing>0 || !c->layer) return;
    size_t mark=used;
    c->closing=.22;
    c->exit_code=code;
    audio_action(&c->sound,&(Game){0},REPLAY);
    release(mark);
}

#ifdef SMOKE_TEST
#include "../tests/smoke.inc"
#endif

static void refresh(Counter *c, int previous, bool entering) {
    size_t mark=used;
    active=c;
    V old=c->layer?node(c->layer):NULL;
    void *spoken=c->screen.subtitle?NULL:c->screen.dialog;
    V layer=make("Control");
    c->layer=object(layer);
    CALL(layer,"set_size",vector(1344,756));
    CALL(pack(TYPE(OBJECT),&c->root),"add_child",layer);
    c->screen=(Screen){.previous=previous,.entering=entering};
    draw(&c->game,layer,&c->screen,c->sound.muted);
    // Keep the actual last line (including any follow-up) while its speaker leaves.
    Scene next=c->game.ending;
    bool handover=c->game.page==ENDING && (!c->screen.dialog || c->screen.subtitle ||
        next==CHOICE || next==TICKET || next==TOGETHER);
    if (spoken && (entering || handover)) {
        CALL(node(spoken),"reparent",layer,boolean(false));
        c->screen.outgoing_dialog=spoken;
    }
    if (old) {
        CALL(old,"hide");
        CALL(old,"queue_free");
    }
    animate(&c->game,&c->screen);
    active=NULL;
    release(mark);
}
static bool in_motion(const Counter *c) {
    if (c->game.page>=ENDING) return waiting_for_scene(&c->game);
    return c->screen.entering && c->screen.time<DESK_READY;
}
static void pressed(void *user, const GDExtensionConstVariantPtr *args, GDExtensionInt count,
                    GDExtensionVariantPtr ret, GDExtensionCallError *err) {
    (void)args; (void)count;
    err->error=GDEXTENSION_CALL_OK;
    variant_new_nil(ret);
    Click click=*(Click *)user;
    Counter *c=click.counter;
    if (c->closing>0) return;
    Game *g=&c->game;
    size_t mark=used;
    if (click.action==MUTE) {
        audio_action(&c->sound,g,MUTE);
        CALL(node(c->screen.mute),"set_text",string(c->sound.muted?"音效　關":"音效　開"));
    } else if (click.action==SKIP) {
        play(g,SKIP,0);
        if (g->skipped) {
            audio_action(&c->sound,g,SKIP);
            animate(g,&c->screen);
        }
    } else if (!in_motion(c)) {
        int old=g->guest;
        play(g,click.action,click.value);
        audio_action(&c->sound,g,click.action);
        refresh(c,old,(old!=g->guest || click.action==RECALL) && g->guest>0);
    }
    release(mark);
}
void bind_button(V button, Action action, int value) {
#ifdef SMOKE_TEST
    if (step<length && path[step].action==action && path[step].value==value)
        target=object(button);
#endif
    Click *click=malloc(sizeof *click);
    if (!click) abort();
    *click=(Click){active,action,value};
    GDExtensionCallableCustomInfo2 info={
        .callable_userdata=click, .token=library, .object_id=object_get_instance_id(active->root),
        .call_func=pressed, .free_func=free
    };
    uint64_t callable[2];
    callable_custom_create2(callable,&info);
    CALL(button,"connect",string("pressed"),pack(TYPE(CALLABLE),callable));
    variant_get_ptr_destructor(TYPE(CALLABLE))(callable);
}

static void *create_node(void *data, GDExtensionBool post) {
    (void)data;
    Counter *c=calloc(1,sizeof *c);
    if (!c) return NULL;
    c->root=classdb_construct_object3(&parent_name);
    object_set_instance(c->root,&class_name,c);
    if (post) {
        size_t mark=used;
        CALL(pack(TYPE(OBJECT),&c->root),"notification",integer(0));
        release(mark);
    }
    return c->root;
}
static void destroy_node(void *data, void *instance) { (void)data; free(instance); }
static void frame(Counter *c) {
    size_t mark=used;
    double dt;
    V delta=CALL(node(c->root),"get_process_delta_time");
    get_variant_to_type_constructor(TYPE(FLOAT))(&dt,delta);
    if (c->closing>0) {
        c->closing-=dt;
        if (c->closing<=0) CALL(CALL(node(c->root),"get_tree"),"quit",integer(c->exit_code));
        release(mark);
        return;
    }
#ifdef SMOKE_TEST
    // Sample both sides of the first handover before skipping ahead in later scenes.
    dt=c->screen.entering && c->game.guest==2 ? .1 : .5;
#endif
    Game *g=&c->game;
    Screen *s=&c->screen;
    if (g->page==INTRO) {
        double before=g->elapsed;
        audio_tick(&c->sound,g,intro_time(before),intro_time(before+dt));
        if (advance_intro(g,dt)) {
            refresh(c,0,true);
        } else animate(g,s);
    } else if (g->page>=ENDING) {
        double before=g->elapsed;
        audio_tick(&c->sound,g,before,before+dt);
        if (advance_ending(g,dt)) {
            audio_action(&c->sound,g,g->page==TITLE?REPLAY:CONTINUE);
            refresh(c,0,false);
        } else if (before<10) animate(g,s);
    } else if (s->time<3) {
        double before=s->time;
        s->time+=dt;
        if (s->entering) audio_tick(&c->sound,g,before,s->time);
        animate(g,s);
#ifdef SMOKE_TEST
        if (s->entering && g->guest==2) check_dialogue(c);
#endif
    }
    release(mark);
#ifdef SMOKE_TEST
    if (g->page==INTRO && !target) return;
    if (!in_motion(c)) simulate(c);
#endif
}
static void notified(void *instance, int32_t what, GDExtensionBool reversed) {
    (void)reversed;
    if (what==1006) close_game(instance,0); // NOTIFICATION_WM_CLOSE_REQUEST
    if (what==17) frame(instance);
    if (what!=13) return; // Node.NOTIFICATION_READY
    size_t mark=used;
    bool editor=variant_booleanize(CALL(singleton("Engine"),"is_editor_hint"));
    release(mark);
    if (!editor) {
        Counter *c=instance;
        audio_ready(&c->sound,node(c->root));
#ifdef SMOKE_TEST
        setup_path();
#endif
        CALL(CALL(node(c->root),"get_tree"),"set_auto_accept_quit",boolean(false));
        refresh(c,0,false);
        CALL(pack(TYPE(OBJECT),&c->root),"set_process",boolean(true));
        release(mark);
    }
}
static void init(void *data, GDExtensionInitializationLevel level) {
    (void)data;
    if (level!=GDEXTENSION_INITIALIZATION_SCENE) return;
    string_name_new_with_utf8_chars(&class_name,"MidnightCounter");
    string_name_new_with_utf8_chars(&parent_name,"Node");
    GDExtensionClassCreationInfo6 info={
        .is_exposed=true, .create_instance_func=create_node,
        .free_instance_func=destroy_node, .notification_func=notified
    };
    classdb_register_extension_class6(library,&class_name,&parent_name,&info);
}
static void deinit(void *data, GDExtensionInitializationLevel level) {
    (void)data;
    if (level!=GDEXTENSION_INITIALIZATION_SCENE) return;
    classdb_unregister_extension_class(library,&class_name);
    variant_get_ptr_destructor(TYPE(STRING_NAME))(&class_name);
    variant_get_ptr_destructor(TYPE(STRING_NAME))(&parent_name);
}
__declspec(dllexport) GDExtensionBool midnight_init(GDExtensionInterfaceGetProcAddress get,
        GDExtensionClassLibraryPtr lib, GDExtensionInitialization *out) {
    library=lib;
    #define LOAD(type,name) { GDExtensionInterfaceFunctionPtr fn=get(#name); \
        if (!fn) { return false; } memcpy(&name,&fn,sizeof name); }
    API(LOAD)
    *out=(GDExtensionInitialization){.minimum_initialization_level=GDEXTENSION_INITIALIZATION_SCENE,
        .initialize=init, .deinitialize=deinit};
    return true;
}
