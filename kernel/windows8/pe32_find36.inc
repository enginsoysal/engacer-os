/* Each live search has an independent cursor. A closed token is never
 * issued again within this process. Owned pages are also reclaimed on exit. */
typedef struct search36 {
 struct search36 *next;
 uint32_t token,cursor,stream;
 char folder[256],pattern[256];
} search36;
_Static_assert(sizeof(search36)<=4096,"search record");
static unsigned pe32_find_data36(w8_file_info *info,unsigned wide,uint32_t address){
 uint32_t words[148]={0};
 words[0]=info->attributes;
 memcpy(words+1,info->time,24);
 words[7]=(uint32_t)(info->size>>32);words[8]=(uint32_t)info->size;
 unsigned len=length8(info->name);
 if(wide){
  unsigned at=0,n=0;
  uint16_t name[260]={0};
  while(at<len){
   uint32_t cp;
   if(!decode_utf8_143(info->name,len,&at,&cp)||!encode_utf16_143(cp,name,259,&n))return 1113;
  }
  memcpy(words+11,name,2*n);
 }else memcpy(words+11,info->name,len);
 return user8(address,words,wide?592:320,1)?998:0;
}
static unsigned search_next36(search36 *s,unsigned wide,uint32_t out){
 if(!s->pattern[0])return 18;
 unsigned cursor=s->cursor;
 for(;;){
  w8_file_info item;
  int64_t next=directory_next36(s->folder,cursor,&item);
  if(next<0)return (unsigned)-next;
  if(!next)return 18;
  cursor=(unsigned)next;
  unsigned matched=0;
  unsigned e=find_match_core143(s->pattern,length8(s->pattern),item.name,length8(item.name),&matched);
  if(e)return e;
  if(!matched)continue;
  e=pe32_find_data36(&item,wide,out);
  if(!e)s->cursor=cursor;
  return e;
 }
}
static uint32_t pe32_find36(unsigned api,const uint32_t *a){
 private_space142 *space=spaces142[active_space142];
 unsigned stream=api==X86_FIRST_STREAM36||api==X86_NEXT_STREAM36;
 unsigned first=api==X86_FIRST_STREAM36||api==X86_FIND_A36||api==X86_FIND_W36;
 unsigned wide=api==X86_FIND_W36||api==X86_NEXT_W36;
 unsigned failure=first?UINT32_MAX:0;
 search36 **link=&space->searches36;
 if(!first){
  while(*link&&(*link)->token!=a[0])link=&(*link)->next;
  if(!*link)return pe32_error1410(6,0);
  if(api==X86_FIND_CLOSE36){
   search36 *old=*link;*link=old->next;
   free_owned8((uintptr_t)old);return 1;
  }
 }
 if(!first&&(*link)->stream!=stream)return pe32_error1410(6,0);
 if(stream){
  /* V6 files have one unnamed data stream. A successful first call owns
   * a normal search token, even when the file contains zero bytes. */
  if(!first)return pe32_error1410(a[1]?38:87,0);
  if(!a[2])return pe32_error1410(87,failure);
  if(a[1]||a[3])return pe32_error1410(50,failure);
  if(!user_access142(a[2],600,2))return pe32_error1410(998,failure);
  if(space->search_generation36==0x0ffffffeu)return pe32_error1410(4,failure);
  w8_path_result143 path;
  int64_t status=path_user_resolve1410(a[0],0,&path,0);
  if(status)return pe32_error1410((unsigned)-status,failure);
  const v6_entry *entry=find8(path.native);
  if(!entry)return pe32_error1410(2,failure);
  w8_file_info info;
  unsigned error=information8(entry,&info);
  if(error||info.kind!=1)return pe32_error1410(error?error:50,failure);
  struct {uint64_t size;uint16_t name[296];} data={info.size,u"::$DATA"};
  _Static_assert(sizeof(data)==600,"WIN32_FIND_STREAM_DATA");
  search36 *s=(search36*)(uintptr_t)allocate8();
  if(!s)return pe32_error1410(8,failure);
  if(user8(a[2],&data,sizeof(data),1)){free_owned8((uintptr_t)s);return pe32_error1410(998,failure);}
  memset(s,0,sizeof(*s));s->stream=1;
  s->token=0xe0000000u|++space->search_generation36;
  s->next=*link;*link=s;
  return s->token;
 }
 if(!a[1])return pe32_error1410(87,failure);
 if(!user_access142(a[1],wide?592:320,2))return pe32_error1410(998,failure);
 if(!first){
  unsigned error=search_next36(*link,wide,a[1]);
  return error?pe32_error1410(error,0):1;
 }
 if(space->search_generation36==0x0ffffffeu)return pe32_error1410(4,failure);
 w8_path_result143 path;
 int64_t status=wide?path_user_resolve1410(a[0],0,&path,1):path_ansi_mode36(a[0],&path,1);
 if(status)return pe32_error1410((unsigned)-status,failure);
 unsigned wild=0;char *last=0;
 for(char *p=path.native;*p;++p){
  if(*p=='/')last=p;
  if(*p=='*'||*p=='?')wild=1;
 }
 if(!last||!last[1])return pe32_error1410(3,failure);
 search36 *s=(search36*)(uintptr_t)allocate8();
 if(!s)return pe32_error1410(8,failure);
 memset(s,0,sizeof(*s));
 unsigned error;
 if(wild){
  copy8(s->pattern,last+1,256);*last=0;
  copy8(s->folder,path.native,256);
  error=search_next36(s,wide,a[1]);
  if(error==18)error=2;
 }else{
  const v6_entry *entry=find8(path.native);
  w8_file_info item;
  error=entry?information8(entry,&item):2;
  if(!error)error=pe32_find_data36(&item,wide,a[1]);
 }
 if(error){free_owned8((uintptr_t)s);return pe32_error1410(error,failure);}
 s->token=0xe0000000u|++space->search_generation36;
 s->next=*link;*link=s;
 return s->token;
}
