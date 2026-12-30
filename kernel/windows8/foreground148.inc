/* Bounded bridge request; only the desktop publishes actual foreground state. */
extern unsigned w8_desktop_foreground_allowed148(uint64_t);
uint64_t w8_ui_foreground_request148(void){uint64_t handle=__atomic_exchange_n(&ui_foreground_pending148,0,__ATOMIC_ACQ_REL);ui_window144*w=ui_lookup144(handle);return w&&w->view.description.visible&&ui_enabled_chain144(w)&&!w->view.description.parent&&!(w->view.description.style&0x20000000u)?handle:0;}
void w8_ui_foreground_changed148(uint64_t handle){
 ui_window144 *w=ui_lookup144(handle);
 ui_foreground148=w?handle:0;
 if(!w||w->view.description.parent)return;
 if(!w->view.description.owner){w->last_popup36=0;return;}
 ui_window144 *owner=ui_lookup144(w->view.description.owner);
 if(owner&&owner->space==w->space)owner->last_popup36=handle;
}
static int64_t ui_last_popup36(uint64_t handle){
 ui_window144 *w=ui_owned144(handle);
 if(!w)return -1400;
 if(w->view.description.parent||w->view.description.owner)return handle;
 ui_window144 *popup=ui_owned144(w->last_popup36);
 return popup&&popup->view.description.owner==handle?popup->view.handle:handle;
}
