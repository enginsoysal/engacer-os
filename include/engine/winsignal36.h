#ifndef ENGINE_WINSIGNAL36_H
#define ENGINE_WINSIGNAL36_H
/* Hardware exception classes for the CRT signal filter. Each registration
 * belongs to a thread. Other exceptions continue the enclosing search. */
static inline unsigned signal_slot36(unsigned sig){
 return sig==4?0:sig==8?1:sig==11?2:3;
}
static inline unsigned signal_class36(unsigned code,unsigned *subtype){
 static const unsigned fp[]={0x82,0x83,0x86,0x81,0x84,0x8c,0x85};
 *subtype=0;
 if(code==0xc0000005u)return 11;
 if(code==0xc000001du||code==0xc0000096u)return 4;
 if(code>=0xc000008du&&code<=0xc0000093u){
  *subtype=fp[code-0xc000008du];return 8;
 }
 return 0;
}
#endif
