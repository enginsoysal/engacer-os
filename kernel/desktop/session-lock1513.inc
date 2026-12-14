/* A desktop session gate. Background work can continue without console input. */
#include <engine/windows/raw_input1413.h>
enum {SESSION_OPEN, SESSION_SIGN_IN, SESSION_LOCKED};
static unsigned session_mode,session_accepted,session_failures,session_password_state;
static uint64_t session_retry_after;
static unsigned session_bytes,session_pressed;
static uint8_t session_password[ACCOUNT_PASSWORD_MAX];
static const char *session_notice;
static void session_first_desktop(void);

static void session_begin(unsigned mode,unsigned password_state) {
    w8_raw_suspend1413(1);
    session_mode=mode;
    session_password_state=password_state;
    session_accepted=session_failures=session_bytes=session_pressed=0;
    session_retry_after=0;
    session_notice=0;
    account_password_wipe(session_password,sizeof(session_password));
    account_clear(account_form.owner);
    if(dragging) window_drag_end11(1);
    files_cancel_drag11();
    launcher=context11=marquee11=control_active=start_confirm11=0;
    saver_phase21=0;
    multitask_cancel12();
    whole();
    serial_text(mode==SESSION_SIGN_IN?"M2612153_SIGN_IN_REQUIRED\n":"M2612153_SESSION_LOCKED\n");
}

static unsigned session_lock_available(void) {
    return entry(ACCOUNT_PASSWORD_PATH)!=0;
}

static void session_lock(void) {
    account_password_record record;
    unsigned status=account_read(&record);
    account_password_wipe(&record,sizeof(record));
    if(status==ACCOUNT_UNSET){
        start_message11("Set a password in Settings > System > Accounts before locking.");
        return;
    }
    session_begin(SESSION_LOCKED,status);
}

static desktop_rect session_panel(void) {
    int width=model.width<520?(int)model.width-32:488;
    return (desktop_rect){((int)model.width-width)/2,((int)model.height-272)/2,width,272};
}

static desktop_rect session_button(void) {
    desktop_rect panel=session_panel();
    return (desktop_rect){panel.x+24,panel.y+168,148,38};
}

static void session_draw(void) {
    desktop_rect panel=session_panel(),submit=session_button();
    unsigned dark=preferences.dark;
    uint32_t paper_color=dark?0x182b38:0xf5f8fa;
    uint32_t text_color=dark?0xf5f8fa:0x122431;
    gui6_rect(0,0,model.width,model.height,0x102733);
    ui73_round(panel.x,panel.y,panel.width,panel.height,13,paper_color);
    ui73_fit(panel.x+24,panel.y+22,panel.width-48,
              session_mode==SESSION_SIGN_IN?"Sign in to " ENGINE_PRODUCT_NAME:"Session locked",
              UI12_HEADING,text_color);
    ui73_fit(panel.x+24,panel.y+64,panel.width-48,owner.user,UI12_BODY,text_color);
    if(session_password_state==ACCOUNT_CONFIGURED){
        desktop_rect field={panel.x+24,panel.y+102,panel.width-48,42};
        ui73_round(field.x,field.y,field.width,field.height,6,0x406879);
        ui73_round(field.x+2,field.y+2,field.width-4,field.height-4,4,paper_color);
        char mask[ACCOUNT_PASSWORD_MAX+1];
        for(unsigned i=0;i<session_bytes;++i) mask[i]='*';
        mask[session_bytes]=0;
        ui73_fit(field.x+12,field.y+9,field.width-24,session_bytes?mask:"Password",UI12_BODY,text_color);
        ui73_round(submit.x,submit.y,submit.width,submit.height,6,0x146b67);
        ui73_fit(submit.x+12,submit.y+8,submit.width-24,
                  session_mode==SESSION_SIGN_IN?"Sign in":"Unlock",UI12_BODY,0xffffff);
    }
    const char *message=session_password_state!=ACCOUNT_CONFIGURED?
        "The saved password cannot be read. Sign-in is unavailable.":
        session_accepted?"Release the keys or mouse button to continue.":
        session_notice?session_notice:"Enter your password to continue.";
    ui73_paragraph(panel.x+24,panel.y+224,panel.width-48,2,message,text_color);
}

static void session_submit(void) {
    if(session_password_state!=ACCOUNT_CONFIGURED || !session_bytes || session_accepted) return;
    if(m3_clock_ticks()<session_retry_after) {
        session_notice="Wait a moment before trying again.";
        serial_text("M2612153_AUTH_THROTTLED\n");
    }else{
        account_password_record record;
        session_password_state=account_read(&record);
        if(session_password_state==ACCOUNT_CONFIGURED){
            if(account_password_verify(&record,session_password,session_bytes)) session_accepted=1;
            else{
                /* One to sixteen seconds. Do not perform a second KDF during a delay. */
                unsigned shift=session_failures<4?session_failures++:4;
                session_retry_after=m3_clock_ticks()+(100u<<shift);
                session_notice="Incorrect password. Wait before trying again.";
                serial_text("M2612153_AUTH_REJECTED\n");
            }
        }
        account_password_wipe(&record,sizeof(record));
    }
    account_password_wipe(session_password,sizeof(session_password));
    session_bytes=0;
    whole();
}

static unsigned session_capture(int key) {
    if(!session_mode) return 0;
    if(key==256){
        unsigned x,y,buttons;
        usb_mouse_state(&x,&y,&buttons);
        desktop_rect rect=session_button();
        unsigned inside=x>=(unsigned)rect.x && x<(unsigned)(rect.x+rect.width) &&
                        y>=(unsigned)rect.y && y<(unsigned)(rect.y+rect.height);
        if((buttons&1)&&!(previous_buttons&1)) session_pressed=inside;
        if(!(buttons&1)&&(previous_buttons&1)){
            if(session_pressed&&inside) session_submit();
            session_pressed=0;
        }
        pointer_x=x;pointer_y=y;previous_buttons=buttons;
        usb_mouse_draw();
    }else if(key==138) (void)input10_take_wheel();
    else if(!session_accepted && session_password_state==ACCOUNT_CONFIGURED){
        if(key==10) session_submit();
        else if(key==8 && session_bytes) {session_password[--session_bytes]=0;whole();}
        else if(key==27) {
            account_password_wipe(session_password,sizeof(session_password));
            session_bytes=0;
            whole();
        }else if(key>=32 && key<=126 && !(input11_modifiers()&~2u)){
            if(session_bytes<ACCOUNT_PASSWORD_MAX) session_password[session_bytes++]=(uint8_t)key;
            whole();
        }
    }
    if(session_accepted&&!input13_held()){
        /* Drain events entered against the locked console before exposing apps. */
        __asm__ volatile("cli":::"memory");
        for(unsigned i=0;i<256&&input_pop()>=0;++i){}
        (void)input10_take_wheel();
        usb_mouse_state(&pointer_x,&pointer_y,&previous_buttons);
        unsigned starting=session_mode==SESSION_SIGN_IN;
        session_mode=SESSION_OPEN;
        session_accepted=0;
        w8_raw_suspend1413(0);
        __asm__ volatile("sti":::"memory");
        saver_input21=input13_activity();
        saver_idle21=m3_clock_ticks();
        whole();
        serial_text(starting?"M2612153_SIGN_IN_ACCEPTED\n":"M2612153_SESSION_UNLOCKED\n");
        if(starting) session_first_desktop();
    }
    return 1;
}
