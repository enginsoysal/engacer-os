/* Input ownership remains a kernel capability; notifications run only in CPL3. */
static unsigned ui_enabled_chain144(ui_window144*w){for(unsigned depth=0;w&&depth<WUI_WINDOWS144;++depth){if(!w->view.description.enabled)return 0;if(!w->view.description.parent)return 1;w=ui_lookup144(w->view.description.parent);}return 0;}
static int64_t ui_focus_call144(uint64_t op,uint64_t handle,uint64_t argument){
 unsigned capture=op==WUI_CAPTURE144;
 uint64_t *slot=(capture?ui_capture144:ui_focus144)+active_space142;
 ui_window144 *old=ui_lookup144(*slot);
 if(argument==1){
  if(handle)return -87;
  return old&&old->thread==current142?(int64_t)*slot:0;
 }
 if(argument>2)return -87;
 if(argument==2){
  if(!capture||handle)return -87;
  if(ui_capture_owner144!=*slot||(old&&old->thread!=current142))return -5;
  *slot=0;
  ui_capture_owner144=0;
  return 1;
 }
 if(capture&&ui_capture_owner144&&ui_capture_owner144!=*slot)return -50;
 if(handle){
  ui_window144 *window=ui_owned144(handle);
  if(!window)return -1400;
  if(window->thread!=current142)return -50;
  if(!ui_enabled_chain144(window))return -5;
 }
 if(old&&old->thread!=current142)return -50;
 uint64_t previous=*slot;
 *slot=handle;
 if(capture)ui_capture_owner144=handle;
 return (int64_t)previous;
}
static unsigned ui_descends144(uint64_t child,uint64_t root){for(unsigned depth=0;child&&depth<WUI_WINDOWS144;++depth){if(child==root)return 1;ui_window144*w=ui_lookup144(child);child=w?w->view.description.parent:0;}return 0;}
static uint64_t ui_input_target144(uint64_t root,unsigned message,uint64_t*parameter){ui_window144*w=ui_lookup144(root);if(!w)return root;unsigned space=w->space;
 if(message>=0x100&&message<=0x109){ui_window144*focus=ui_lookup144(ui_focus144[space]);return focus&&ui_descends144(focus->view.handle,root)&&ui_enabled_chain144(focus)?focus->view.handle:root;}
 if(message<0x200||message>0x209)return root;int x=(int16_t)(*parameter&65535),y=(int16_t)((*parameter>>16)&65535);uint64_t target=root;ui_window144*capture=ui_lookup144(ui_capture144[space]);if(capture&&ui_descends144(capture->view.handle,root)){uint64_t child=capture->view.handle;for(unsigned depth=0;child!=root&&depth<WUI_WINDOWS144;++depth){ui_window144*c=ui_lookup144(child);if(!c)break;int border=c->view.description.style&0x00800000?1:0;x-=c->view.description.bounds.x+border;y-=c->view.description.bounds.y+border;child=c->view.description.parent;}*parameter=((uint32_t)x&65535)|((uint64_t)((uint32_t)y&65535)<<16);return capture->view.handle;}

 for(unsigned depth=0;depth<WUI_WINDOWS144;++depth){ui_window144*chosen=0;for(unsigned i=0;i<WUI_WINDOWS144;++i){ui_window144*child=ui_windows144[i];if(!child||child->space!=space||child->view.description.parent!=target||!child->view.description.visible||!child->view.description.enabled)continue;wui_rect144 r=child->view.description.bounds;if(x>=r.x&&y>=r.y&&x<r.x+r.width&&y<r.y+r.height&&(!chosen||((child->view.description.exstyle&8)&&!(chosen->view.description.exstyle&8))||(((child->view.description.exstyle&8)==(chosen->view.description.exstyle&8))&&child->generation>chosen->generation)))chosen=child;}if(!chosen)break;int border=chosen->view.description.style&0x00800000?1:0;x-=chosen->view.description.bounds.x+border;y-=chosen->view.description.bounds.y+border;target=chosen->view.handle;}
 *parameter=((uint32_t)x&65535)|((uint64_t)((uint32_t)y&65535)<<16);return target;
}

uint64_t w8_ui_capture_root144(void){ui_window144*w=ui_lookup144(ui_capture_owner144);for(unsigned depth=0;w&&depth<WUI_WINDOWS144;++depth){if(!w->view.description.visible||!w->view.description.enabled)return 0;if(!w->view.description.parent)return w->view.handle;w=ui_lookup144(w->view.description.parent);}return 0;}

static void ui_disable_input144(ui_window144*window){uint64_t root=window->view.handle;unsigned space=window->space;ui_window144*focus=ui_lookup144(ui_focus144[space]);if(focus&&ui_descends144(focus->view.handle,root)){wui_message144 message={.window=focus->view.handle,.message=8,.time=(uint32_t)(m3_clock_ticks()*10)};ui_focus144[space]=0;ui_enqueue144(space,focus->thread,&message,1);}ui_window144*capture=ui_lookup144(ui_capture144[space]);if(capture&&ui_descends144(capture->view.handle,root)){wui_message144 message={.window=capture->view.handle,.message=0x215,.time=(uint32_t)(m3_clock_ticks()*10)};ui_capture144[space]=0;if(ui_capture_owner144==capture->view.handle)ui_capture_owner144=0;ui_enqueue144(space,capture->thread,&message,1);}}
