/* Synchronous URLMON bindings for files accessible to the owning process. */
typedef struct { const void *const *table; unsigned references; } urlmon_object1411;
typedef struct {
 urlmon_object1411 base;
 HANDLE file;
 WCHAR path[260];
} urlmon_protocol1411;

static unsigned MS urlmon_addref1411(urlmon_object1411 *object){
 return __atomic_add_fetch(&object->references,1,__ATOMIC_RELAXED);
}
static unsigned MS urlmon_release1411(urlmon_object1411 *object){
 unsigned remaining=__atomic_sub_fetch(&object->references,1,__ATOMIC_ACQ_REL);
 if(!remaining)free8(object);
 return remaining;
}
static unsigned MS urlmon_protocol_release1411(urlmon_protocol1411 *protocol){
 unsigned remaining=__atomic_sub_fetch(&protocol->base.references,1,__ATOMIC_ACQ_REL);
 if(!remaining){
  if(protocol->file)f_CloseHandle(protocol->file);
  free8(protocol);
 }
 return remaining;
}
static int MS urlmon_unsupported1411(void){return (int)0x80004001u;}
static int urlmon_query1411(urlmon_object1411 *object,const uint8_t *id,void **output,
                            unsigned primary,unsigned alternate){
 static const uint8_t unknown[]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 static const uint8_t suffix[]={0xc9,0xea,0x79,0xf9,0xba,0xce,0x11,0x8c,0x82,0,0xaa,0,0x4b,0xa9,0x0b};
 if(!output||sys8(W8_SYS_ACCESS,(uintptr_t)output,sizeof(*output),2,0,0))
  return (int)0x80004003u;
 *output=0;
 if(!id||sys8(W8_SYS_ACCESS,(uintptr_t)id,16,1,0,0))return (int)0x80004003u;
 if(memcmp(id,unknown,16)&&
    ((id[0]!=primary||!primary)&&(id[0]!=alternate||!alternate)))return (int)0x80004002u;
 if(memcmp(id,unknown,16)&&memcmp(id+1,suffix,15))return (int)0x80004002u;
 urlmon_addref1411(object);
 *output=object;
 return 0;
}
static int MS urlmon_protocol_query1411(urlmon_protocol1411 *object,const uint8_t *id,void **out){
 return urlmon_query1411(&object->base,id,out,0xe4,0xe3);
}
static int MS urlmon_session_query1411(urlmon_object1411 *object,const uint8_t *id,void **out){
 return urlmon_query1411(object,id,out,0xe7,0);
}
static int MS urlmon_end1411(urlmon_protocol1411 *protocol){
 HANDLE file=protocol->file;
 protocol->file=0;
 if(file&&!f_CloseHandle(file))return (int)(0x80070000u|f_GetLastError());
 return 0;
}
static int MS urlmon_abort1411(urlmon_protocol1411 *protocol,int reason,unsigned options){
 (void)reason;(void)options;
 return urlmon_end1411(protocol);
}
static int MS urlmon_terminate1411(urlmon_protocol1411 *protocol,unsigned options){
 (void)options;
 return urlmon_end1411(protocol);
}
static int MS urlmon_read1411(urlmon_protocol1411 *protocol,void *buffer,unsigned bytes,unsigned *read){
 if(!read||sys8(W8_SYS_ACCESS,(uintptr_t)read,sizeof(*read),2,0,0)||
    (bytes&&(!buffer||sys8(W8_SYS_ACCESS,(uintptr_t)buffer,bytes,2,0,0))))
  return (int)0x80004003u;
 *read=0;
 if(!protocol->file)return (int)0x80070006u;
 if(!f_ReadFile(protocol->file,buffer,bytes,read,0))return (int)(0x80070000u|f_GetLastError());
 return bytes&&!*read?1:0;
}
static int MS urlmon_seek1411(urlmon_protocol1411 *protocol,int64_t distance,unsigned origin,int64_t *position){
 if(position&&sys8(W8_SYS_ACCESS,(uintptr_t)position,sizeof(*position),2,0,0))
  return (int)0x80004003u;
 if(!protocol->file)return (int)0x80070006u;
 if(origin>2)return (int)0x80070057u;
 return f_SetFilePointerEx(protocol->file,distance,position,origin)?0:(int)(0x80070000u|f_GetLastError());
}
static int MS urlmon_hold1411(urlmon_protocol1411 *protocol,unsigned options){
 (void)options;
 return protocol->file?0:(int)0x80070006u;
}
static int MS urlmon_unlock1411(urlmon_protocol1411 *protocol){return urlmon_hold1411(protocol,0);}
static int urlmon_local_path1411(const WCHAR *url,WCHAR out[260],unsigned *units){
 unsigned length=url_bounded_length1411(url);
 unsigned drive=length>=3&&length<2084?lower8(url[0]):0;
 if(drive>='a'&&drive<='z'&&url[1]==':'&&url_escaped_separator1411(url+2,length-2))
  return path_create_from_url1411(url,out,units,0,1);
 if(drive<'a'||drive>'z'||url[1]!=':'||!url_separator1411(url[2]))
  return f_PathCreateFromUrlW(url,out,units,0);
 if(length>=260)return (int)0x800700ceu;
 out[0]=(WCHAR)(drive-u'a'+u'A');
 for(unsigned i=1;i<length;++i)out[i]=url[i]=='/'?'\\':url[i];
 out[length]=0;
 *units=length;
 return 0;
}
static int urlmon_trace1411(const char *operation,const WCHAR *url,int status){
 static unsigned count;
 if(__atomic_fetch_add(&count,1,__ATOMIC_RELAXED)>=8)return status;
 WCHAR short_url[160];unsigned used=0;
 if(url)for(;used<159;++used){
  uintptr_t at=(uintptr_t)url+used*sizeof(*url);
  if(at<(uintptr_t)url||sys8(W8_SYS_ACCESS,at,sizeof(*url),1,0,0)||!*(const WCHAR *)at)break;
  short_url[used]=*(const WCHAR *)at;
 }
 short_url[used]=0;
 char text[640];
 print8("URLMON ");print8(operation);print8(" result=");number8((unsigned)status);
 unsigned local=used>=3&&short_url[1]==':'&&url_separator1411(short_url[2]);
 if(used>=5&&lower8(short_url[0])=='f'&&lower8(short_url[1])=='i'&&
    lower8(short_url[2])=='l'&&lower8(short_url[3])=='e'&&short_url[4]==':')local=1;
 if(local&&utf16_to8(short_url,text,sizeof(text))>=0){print8(" URL=");print8(text);}
 if(!local){
  unsigned scheme=url_scheme_end1411(short_url,used);
  print8(" scheme=");
  if(scheme&&scheme<=24){
   short_url[scheme-1]=0;
   if(utf16_to8(short_url,text,sizeof(text))>=0)print8(text);
  }else print8("none");
  print8(" units=");number8(url_bounded_length1411(url));
 }
 print8("\n");
 return status;
}
static int MS urlmon_start1411(urlmon_protocol1411 *protocol,const WCHAR *url,void *sink,
                               void *bind_info,unsigned flags,uintptr_t reserved){
 (void)bind_info;(void)flags;(void)reserved;
 if(protocol->file)return (int)0x8007139fu;
 if(!sink||sys8(W8_SYS_ACCESS,(uintptr_t)sink,sizeof(void *),1,0,0))return (int)0x80004003u;
 const uintptr_t *methods=*(const uintptr_t **)sink;
 if(!methods||sys8(W8_SYS_ACCESS,(uintptr_t)methods,7*sizeof(*methods),1,0,0))
  return (int)0x80004003u;
 for(unsigned i=4;i<=6;++i)
  if(sys8(W8_SYS_ACCESS,methods[i],1,5,0,0))return (int)0x80004003u;
 if(url){
  WCHAR path[260];unsigned units=260;
  int status=urlmon_local_path1411(url,path,&units);
  if(status)return urlmon_trace1411("Start path",url,status);
  if(wlen8(protocol->path)!=units||memcmp(protocol->path,path,(units+1)*sizeof(*path)))
   return urlmon_trace1411("Start URL mismatch",url,(int)0x80070057u);
 }
 typedef int (MS *Result)(void *,int,unsigned,const WCHAR *);
 HANDLE file=f_CreateFileW(protocol->path,0x80000000u,7,0,3,0x80,0);
 if(file==UINT64_MAX){
  unsigned error=f_GetLastError();
  int status=(int)((error==2||error==3)?0x800c0005u:0x80070000u|error);
  ((Result)methods[6])(sink,status,error,0);
  return urlmon_trace1411("Start open",protocol->path,status);
 }
 uint64_t size;
 if(!f_GetFileSizeEx(file,&size)||size>UINT32_MAX){
  f_CloseHandle(file);
  return (int)0x80070057u;
 }
 protocol->file=file;
 urlmon_addref1411(&protocol->base);
 typedef int (MS *Progress)(void *,unsigned,const WCHAR *);
 typedef int (MS *Data)(void *,unsigned,unsigned,unsigned);
 int status=((Progress)methods[4])(sink,14,protocol->path);
 if(status>=0)status=((Data)methods[5])(sink,13,(unsigned)size,(unsigned)size);
 ((Result)methods[6])(sink,status<0?status:0,0,0);
 if(status<0)urlmon_end1411(protocol);
 urlmon_protocol_release1411(protocol);
 return status<0?status:0;
}
static const void *const urlmon_protocol_table1411[]={
 urlmon_protocol_query1411,urlmon_addref1411,urlmon_protocol_release1411,
 urlmon_start1411,urlmon_unsupported1411,urlmon_abort1411,urlmon_terminate1411,
 urlmon_unsupported1411,urlmon_unsupported1411,urlmon_read1411,urlmon_seek1411,
 urlmon_hold1411,urlmon_unlock1411
};
static int MS urlmon_create_binding1411(urlmon_object1411 *session,void *context,const WCHAR *url,
                                        void *outer,void **unknown,void **protocol,unsigned options){
 (void)session;(void)context;(void)options;
 if(!protocol||sys8(W8_SYS_ACCESS,(uintptr_t)protocol,sizeof(*protocol),2,0,0)||
    (unknown&&sys8(W8_SYS_ACCESS,(uintptr_t)unknown,sizeof(*unknown),2,0,0)))
  return (int)0x80004003u;
 *protocol=0;
 if(unknown)*unknown=0;
 if(outer)return (int)0x80040110u;
 WCHAR path[260];unsigned units=260;
 int status=urlmon_local_path1411(url,path,&units);
 if(status)return urlmon_trace1411("CreateBinding path",url,status);
 urlmon_trace1411("CreateBinding",url,0);
 urlmon_protocol1411 *binding=alloc8(sizeof(*binding));
 if(!binding)return (int)0x8007000eu;
 binding->base=(urlmon_object1411){urlmon_protocol_table1411,1};
 binding->file=0;
 memcpy(binding->path,path,(units+1)*sizeof(*path));
 *protocol=binding;
 if(unknown&&unknown!=protocol){
  *unknown=binding;
  urlmon_addref1411(&binding->base);
 }
 return 0;
}
static const void *const urlmon_session_table1411[]={
 urlmon_session_query1411,urlmon_addref1411,urlmon_release1411,
 urlmon_unsupported1411,urlmon_unsupported1411,urlmon_unsupported1411,urlmon_unsupported1411,
 urlmon_create_binding1411,urlmon_unsupported1411,urlmon_unsupported1411
};
static int MS f_CoInternetGetSession(unsigned mode,void **output,unsigned reserved){
 if(!output||sys8(W8_SYS_ACCESS,(uintptr_t)output,sizeof(*output),2,0,0))
  return (int)0x80004003u;
 *output=0;
 if(mode||reserved)return (int)0x80070057u;
 urlmon_object1411 *session=alloc8(sizeof(*session));
 if(!session)return (int)0x8007000eu;
 *session=(urlmon_object1411){urlmon_session_table1411,1};
 *output=session;
 return 0;
}
static int MS urlmon_security_query1411(urlmon_object1411 *object,const uint8_t *id,void **out){
 return urlmon_query1411(object,id,out,0xee,0);
}
static int MS urlmon_map_zone1411(urlmon_object1411 *manager,const WCHAR *url,
                                  unsigned *zone,unsigned flags){
 (void)manager;
 if(!zone||sys8(W8_SYS_ACCESS,(uintptr_t)zone,sizeof(*zone),2,0,0))
  return (int)0x80004003u;
 *zone=~0u;
 if(flags&~1u)return (int)0x80070057u;
 WCHAR path[260];unsigned units=260;
 int status=urlmon_local_path1411(url,path,&units);
 if(status)return urlmon_trace1411("MapUrlToZone path",url,status);
 for(unsigned i=2;i<units;++i)
  if(path[i]==':')return (int)0x80070057u;
 /* Zone lookup classifies the local protocol. File access remains app-scoped. */
 *zone=0;
 return urlmon_trace1411("MapUrlToZone",url,0);
}
static int MS urlmon_security_id1411(urlmon_object1411 *manager,const WCHAR *url,
                                     uint8_t *id,unsigned *capacity,uintptr_t reserved){
 if(reserved)return (int)0x80070057u;
 if(!capacity||sys8(W8_SYS_ACCESS,(uintptr_t)capacity,sizeof(*capacity),3,0,0))
  return (int)0x80004003u;
 unsigned zone;
 int status=urlmon_map_zone1411(manager,url,&zone,0);
 if(status)return status;
 static const uint8_t local_id[]={'f','i','l','e',':',0,0,0,0};
 if(*capacity<sizeof(local_id)){
  *capacity=sizeof(local_id);
  return (int)0x8007007au;
 }
 if(!id||sys8(W8_SYS_ACCESS,(uintptr_t)id,sizeof(local_id),2,0,0))
  return (int)0x80004003u;
 memcpy(id,local_id,sizeof(local_id));
 *capacity=sizeof(local_id);
 return urlmon_trace1411("GetSecurityId",url,0);
}
#define URLMON_SECURITY_UNSUPPORTED(name) \
 static int MS urlmon_security_##name##1411(void){ \
  return urlmon_trace1411(#name,0,(int)0x80004001u); \
 }
URLMON_SECURITY_UNSUPPORTED(SetSecuritySite)
URLMON_SECURITY_UNSUPPORTED(GetSecuritySite)
URLMON_SECURITY_UNSUPPORTED(ProcessUrlAction)
URLMON_SECURITY_UNSUPPORTED(QueryCustomPolicy)
URLMON_SECURITY_UNSUPPORTED(SetZoneMapping)
URLMON_SECURITY_UNSUPPORTED(GetZoneMappings)
#undef URLMON_SECURITY_UNSUPPORTED
static const void *const urlmon_security_table1411[]={
 urlmon_security_query1411,urlmon_addref1411,urlmon_release1411,
 urlmon_security_SetSecuritySite1411,urlmon_security_GetSecuritySite1411,urlmon_map_zone1411,
 urlmon_security_id1411,urlmon_security_ProcessUrlAction1411,
 urlmon_security_QueryCustomPolicy1411,urlmon_security_SetZoneMapping1411,
 urlmon_security_GetZoneMappings1411
};
static int MS f_CoInternetCreateSecurityManager(void *provider,void **output,unsigned reserved){
 if(!output||sys8(W8_SYS_ACCESS,(uintptr_t)output,sizeof(*output),2,0,0))
  return (int)0x80004003u;
 *output=0;
 if(reserved)return (int)0x80070057u;
 if(provider)return urlmon_trace1411("CreateSecurityManager custom service provider",0,(int)0x80004001u);
 urlmon_object1411 *manager=alloc8(sizeof(*manager));
 if(!manager)return (int)0x8007000eu;
 *manager=(urlmon_object1411){urlmon_security_table1411,1};
 *output=manager;
 return urlmon_trace1411("CreateSecurityManager",0,0);
}
