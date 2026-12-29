#ifndef ENGINE_WINPIDL36_H
#define ENGINE_WINPIDL36_H
/* One opaque filesystem SHITEMID containing the resolved UTF-16 path,
 * followed by the terminating zero item. No process pointers. */
static const char *folder_suffix36(unsigned id){
 switch(id){
 case 0x28:return "";
 case 0x05:return "/Documents";
 case 0x00:case 0x10:return "/Desktop";
 case 0x1a:return "/AppData/Roaming";
 case 0x1c:return "/AppData/Local";
 case 0x02:return "/AppData/Roaming/Microsoft/Windows/Start Menu/Programs";
 case 0x0b:return "/AppData/Roaming/Microsoft/Windows/Start Menu";
 case 0x07:return "/AppData/Roaming/Microsoft/Windows/Start Menu/Programs/Startup";
 case 0x06:return "/Favorites";
 case 0x0d:return "/Music";
 case 0x0e:return "/Videos";
 case 0x27:return "/Pictures";
 default:return 0;
 }
}
typedef struct {uint16_t size,tag,path[260],end;} folder_item36;
static unsigned folder_pack36(folder_item36 *item){
 unsigned n=0;
 while(n<260&&item->path[n])++n;
 if(!n||n==260)return 0;
 item->size=(uint16_t)(4+2*(n+1));
 item->tag=0x3645;
 if(n+1<260)item->path[n+1]=0;else item->end=0;
 return item->size+2u;
}
static unsigned folder_parse36(const folder_item36 *item,unsigned bytes){
 if(bytes<10||bytes>sizeof(*item)||(bytes&1)||item->size+2u!=bytes||item->tag!=0x3645)return 0;
 unsigned units=(bytes-6)/2;
 if(item->path[units-1]||(units==260?item->end:item->path[units]))return 0;
 for(unsigned i=0;i+1<units;i++)if(!item->path[i])return 0;
 return units*2;
}
#endif
