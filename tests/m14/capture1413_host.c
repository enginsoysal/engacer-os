/* Compile the production capture broker with two independent window spaces. */
#define W8_USER 1
#include <engine/winui144.h>

typedef struct {
    wui_view144 view;
    unsigned space,thread,generation;
} ui_window144;

static ui_window144 *ui_windows144[WUI_WINDOWS144];
static uint64_t ui_focus144[2],ui_capture144[2],ui_capture_owner144;
static unsigned active_space142,current142,notifications;
static uint64_t m3_clock_ticks(void){return 1;}

static ui_window144 *ui_lookup144(uint64_t handle){
    unsigned index=handle&255;
    ui_window144 *window=index<WUI_WINDOWS144?ui_windows144[index]:0;
    return window&&window->view.handle==handle?window:0;
}
static ui_window144 *ui_owned144(uint64_t handle){
    ui_window144 *window=ui_lookup144(handle);
    return window&&window->space==active_space142?window:0;
}
static unsigned ui_enqueue144(unsigned space,unsigned thread,const wui_message144 *message,unsigned native){
    if(space==0&&thread==0&&message->message==0x215&&native)++notifications;
    return 1;
}

#include "../../kernel/windows8/focus144.inc"

__declspec(dllexport) unsigned capture1413(void){
    static ui_window144 first,second;
    first.view.handle=257;
    first.view.description.visible=first.view.description.enabled=1;
    second.view.handle=258;
    second.view.description.visible=second.view.description.enabled=1;
    second.space=1;
    ui_windows144[1]=&first;
    ui_windows144[2]=&second;
    active_space142=current142=notifications=0;
    if(ui_focus_call144(WUI_CAPTURE144,257,0)||w8_ui_capture_root144()!=257)return 1;
    active_space142=1;
    if(ui_focus_call144(WUI_CAPTURE144,0,1)!=0)return 2;
    if(ui_focus_call144(WUI_CAPTURE144,0,2)!=-5)return 3;
    if(ui_focus_call144(WUI_CAPTURE144,0,0)!=-50)return 4;
    if(ui_focus_call144(WUI_CAPTURE144,258,0)!=-50)return 5;
    if(w8_ui_capture_root144()!=257)return 6;
    uint64_t position=0;
    if(ui_input_target144(258,0x200,&position)!=258)return 7;
    active_space142=0;
    current142=1;
    if(ui_focus_call144(WUI_CAPTURE144,0,2)!=-5)return 8;
    current142=0;
    ui_disable_input144(&first);
    if(w8_ui_capture_root144()||notifications!=1)return 9;
    active_space142=1;
    if(ui_focus_call144(WUI_CAPTURE144,258,0)||w8_ui_capture_root144()!=258)return 10;
    if(ui_focus_call144(WUI_CAPTURE144,0,2)!=1||w8_ui_capture_root144())return 11;
    return 0;
}
