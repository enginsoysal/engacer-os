#ifndef ENGINE_SYSTEM_MENU36_H
#define ENGINE_SYSTEM_MENU36_H
/* Commands without an interactive system-command handler stay disabled.
 * Native caption dragging and resizing remain separate operations. */
static const struct {unsigned id,flags;const uint16_t *text;} system_items36[]={
 {0xf120,3,u"Restore"},{0xf010,3,u"Move"},{0xf000,3,u"Size"},
 {0xf020,3,u"Minimize"},{0xf030,3,u"Maximize"},
 {0,0x800,0},{0xf060,0,u"Close"}
};
static inline unsigned system_flags36(unsigned i,unsigned style){
 switch(system_items36[i].id){
 case 0xf120:return style&0x21000000u?0:3;
 case 0xf020:return (style&0x20000)&&!(style&0x20000000u)?0:3;
 case 0xf030:return (style&0x10000)&&!(style&0x1000000u)?0:3;
 default:return system_items36[i].flags;
 }
}
#endif
