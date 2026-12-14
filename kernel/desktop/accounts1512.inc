/* Password material only lives in this Settings form and the shared verifier. */
#include <engine/desktop/account-password.h>

#define ACCOUNT_PASSWORD_PATH "/System/Settings/owner-password.bin"

enum {ACCOUNT_OPEN=60320, ACCOUNT_CURRENT, ACCOUNT_NEW, ACCOUNT_REPEAT,
      ACCOUNT_SAVE, ACCOUNT_CANCEL, ACCOUNT_PAGE=7};
enum {ACCOUNT_UNSET, ACCOUNT_CONFIGURED, ACCOUNT_INVALID};

static struct {
    uint64_t owner;
    unsigned status;
    unsigned used[3];
    uint8_t fields[3][ACCOUNT_PASSWORD_MAX];
} account_form;

static void account_clear(uint64_t token) {
    if(account_form.owner==token) account_password_wipe(&account_form,sizeof(account_form));
}

static unsigned account_read(account_password_record *record) {
    unsigned bytes=0;
    const v6_entry *saved=entry(ACCOUNT_PASSWORD_PATH);
    if(!saved) return ACCOUNT_UNSET;
    if(saved->kind!=1 || saved->size!=sizeof(*record) ||
       v6_verify(m6_volume(),ACCOUNT_PASSWORD_PATH) ||
       v6_read(m6_volume(),ACCOUNT_PASSWORD_PATH,0,record,sizeof(*record),&bytes) ||
       bytes!=sizeof(*record) || !account_password_record_valid(record)) return ACCOUNT_INVALID;
    return ACCOUNT_CONFIGURED;
}

static void account_draw(desktop_window *w,application *app,uint64_t token,int x,int y,int width) {
    ui12_palette palette=desktop_palette16();
    if(account_form.owner!=token){
        settings_button13(token,x,y,216,"Open password settings",ACCOUNT_OPEN,0,1);
        return;
    }
    char label[80];
    copy(label,"Local account: ",sizeof(label));
    append(label,owner.user,sizeof(label));
    ui73_fit(x,y,width,label,UI12_BODY,palette.ink);
    unsigned valid=account_form.status!=ACCOUNT_INVALID;
    if(valid){
        const char *names[]={"Current password","New password","Repeat new password"};
        unsigned first=account_form.status==ACCOUNT_CONFIGURED ? 0 : 1;
        for(unsigned i=first;i<3;++i){
            desktop_rect field={x,y+40+(int)(i-first)*48,width,32};
            unsigned action=ACCOUNT_CURRENT+i;
            unsigned focused=control_active && focused_control_window==token && focused_action==action;
            component_field12(field,focused);
            ui73_fit(x+9,field.y+6,166,names[i],UI12_BODY,palette.ink);
            char mask[ACCOUNT_PASSWORD_MAX+1];
            unsigned count=account_form.used[i];
            for(unsigned j=0;j<count;++j) mask[j]='*';
            mask[count]=0;
            ui73_fit(x+180,field.y+6,width-190,mask,UI12_BODY,palette.ink);
            access_capture16(token,action,names[i],2);
            if(control_count<DESKTOP_CONTROLS) controls[control_count++]=(control){field,token,action};
        }
        settings_button13(token,x,y+194,190,first?"Set password":"Change password",ACCOUNT_SAVE,0,1);
        settings_button13(token,x+202,y+194,120,"Clear",ACCOUNT_CANCEL,0,1);
    }
    const char *message=app->notice[0]?app->notice:
        valid?"Use 15 to 128 printable ASCII characters. This release boots directly to the desktop.":
              "The saved password record is unreadable. Password changes are disabled.";
    ui73_paragraph(x,w->bounds.y+w->bounds.height-76,width,3,message,palette.ink);
}

static void account_save(application *app) {
    account_password_record previous={0};
    unsigned status=account_read(&previous);
    unsigned current=account_form.used[0], next=account_form.used[1];
    const char *message;
    if(status==ACCOUNT_INVALID || status!=account_form.status)
        message="The saved password record is unavailable or changed. Reopen Accounts.";
    else if(settings_busy13())
        message="Finish the current file operation before saving a password.";
    else if(next<ACCOUNT_PASSWORD_MIN)
        message="Enter at least 15 characters for your new password.";
    else if(next!=account_form.used[2] || !account_password_equal(account_form.fields[1],account_form.fields[2],next))
        message="The new password entries do not match.";
    else if(status==ACCOUNT_CONFIGURED && !account_password_verify(&previous,account_form.fields[0],current))
        message="The current password is incorrect.";
    else {
        account_password_record replacement={.magic=ACCOUNT_PASSWORD_MAGIC,.version=1,.rounds=ACCOUNT_PASSWORD_ROUNDS};
        if(!net7_random(replacement.salt,sizeof(replacement.salt)))
            message="Secure randomness is unavailable. The password was not saved.";
        else {
            account_password_derive(account_form.fields[1],next,replacement.salt,replacement.verifier);
            unsigned saved=v6_put(m6_volume(),ACCOUNT_PASSWORD_PATH,sizeof(replacement),memory_source,&replacement);
            message=saved?"The password could not be saved.":"Password saved.";
            if(!saved) account_form.status=ACCOUNT_CONFIGURED;
        }
        account_password_wipe(&replacement,sizeof(replacement));
    }
    account_password_wipe(&previous,sizeof(previous));
    account_password_wipe(account_form.fields,sizeof(account_form.fields));
    account_password_wipe(account_form.used,sizeof(account_form.used));
    control_active=0;
    notice(app,message);
}

static unsigned account_action(uint64_t token,unsigned command,application *app,unsigned slot) {
    if(command==ACCOUNT_OPEN){
        account_clear(account_form.owner);
        account_form.owner=token;
        account_password_record record;
        account_form.status=account_read(&record);
        account_password_wipe(&record,sizeof(record));
        settings_page13[slot]=ACCOUNT_PAGE;
        settings_search_clear18(token);
        app->notice[0]=0;
        control_active=0;
    }else if(settings_page13[slot]!=ACCOUNT_PAGE || account_form.owner!=token ||
             command<ACCOUNT_CURRENT || command>ACCOUNT_CANCEL) return 0;
    else if(command==ACCOUNT_SAVE) account_save(app);
    else if(command==ACCOUNT_CANCEL) {
        account_password_wipe(account_form.fields,sizeof(account_form.fields));
        account_password_wipe(account_form.used,sizeof(account_form.used));
        app->notice[0]=0;
        control_active=0;
    }else {
        focused_control_window=token;
        focused_action=command;
        control_active=1;
    }
    whole();
    return 1;
}

static unsigned account_key(int key) {
    if(launcher || context11 || guide_open11 || file_dialog_state11.mode || !control_active ||
       model.focused>=DESKTOP_WINDOWS || settings_page13[model.focused]!=ACCOUNT_PAGE ||
       focused_action<ACCOUNT_CURRENT || focused_action>ACCOUNT_REPEAT) return 0;
    uint64_t token=desktop_token(&model,model.focused);
    if(token!=account_form.owner || token!=focused_control_window) return 0;
    if(key==27) return account_action(token,ACCOUNT_CANCEL,&apps[model.focused],model.focused);
    if(input11_modifiers()&~2u) return 0;
    unsigned field=focused_action-ACCOUNT_CURRENT;
    unsigned *used=&account_form.used[field];
    if(key==8){
        if(*used) account_form.fields[field][--*used]=0;
    }else if(key>=32 && key<127){
        if(*used<ACCOUNT_PASSWORD_MAX) account_form.fields[field][(*used)++]=(uint8_t)key;
        else notice(&apps[model.focused],"Maximum password length is 128 characters.");
    }else return 0;
    whole();
    return 1;
}
