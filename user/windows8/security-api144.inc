/* No LSA policy service or machine-account rights exist in this profile. */
static int MS f_LsaOpenPolicy(const void*system,void*attributes,unsigned access,HANDLE*out){(void)system;(void)attributes;(void)access;if(!out)return(int)0xc000000du;*out=0;return(int)0xc00000bbu;}
static int MS f_LsaClose(HANDLE policy){(void)policy;return(int)0xc0000008u;}
static int MS f_LsaAddAccountRights(HANDLE policy,const void*sid,const void*rights,unsigned count){(void)policy;(void)sid;(void)rights;(void)count;return(int)0xc0000008u;}
static int MS f_LookupAccountNameW(const WCHAR*system,const WCHAR*name,void*sid,unsigned*sid_bytes,WCHAR*domain,unsigned*domain_units,unsigned*use){(void)system;(void)name;(void)sid;(void)domain;if(sid_bytes)*sid_bytes=0;if(domain_units)*domain_units=0;if(use)*use=0;last8(50);return 0;}
static int MS f_GetUserNameW(WCHAR*out,unsigned*capacity){if(!capacity){last8(87);return 0;}const char*name=job8->user_root;for(unsigned i=0;job8->user_root[i];++i)if(job8->user_root[i]=='/')name=job8->user_root+i+1;WCHAR wide[128];int n=utf8_to16(name,wide,128);if(n<0){last8(1113);return 0;}unsigned required=(unsigned)n+1,old=*capacity;*capacity=required;if(!out||old<required){last8(122);return 0;}memcpy(out,wide,required*2);return 1;}

/* No shell namespace service exists yet. Optional icon queries must receive a
 * typed failure, never a fabricated PIDL or success pointer. */
static int32_t MS f_SHGetSpecialFolderLocation(HANDLE owner,int folder,void**out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int32_t)0x80070057u;
 *out=0;
 folder_item36 item={0};
 int status=f_SHGetFolderPathW(owner,folder,0,0,item.path);
 if(status)return status;
 unsigned bytes=folder_pack36(&item);
 if(!bytes)return (int32_t)0x800700ceu;
 void *p=f_CoTaskMemAlloc(bytes);
 if(!p)return (int32_t)0x8007000eu;
 memcpy(p,&item,bytes);*out=p;return 0;
}
static int MS f_SHGetPathFromIDListW(const void*list,WCHAR*out){
 folder_item36 item={0};
 if(!out||!list||sys8(W8_SYS_ACCESS,(uintptr_t)list,2,1,0,0))return 0;
 uint16_t size;memcpy(&size,list,2);
 unsigned bytes=size+2u;
 if(bytes>sizeof(item)||sys8(W8_SYS_ACCESS,(uintptr_t)list,bytes,1,0,0))return 0;
 memcpy(&item,list,bytes);
 unsigned length=folder_parse36(&item,bytes);
 if(!length||sys8(W8_SYS_ACCESS,(uintptr_t)out,length,2,0,0))return 0;
 memcpy(out,item.path,length);return 1;
}
