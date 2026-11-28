/* Resolve Automation registration through the calling app's classes registry. */
static unsigned typelib_hex1411(WCHAR *out,unsigned number){
 static const WCHAR digits[]=u"0123456789abcdef";
 unsigned shift=28,units=0;
 while(shift&&!(number>>shift))shift-=4;
 for(;;){
  out[units++]=digits[(number>>shift)&15];
  if(!shift)return units;
  shift-=4;
 }
}
static int typelib_path1411(const void *guid,uint16_t major,uint16_t minor,
                            unsigned locale,WCHAR *path,unsigned capacity){
 static const WCHAR prefix[]=u"Software\\Classes\\TypeLib\\";
 static const WCHAR platform[]=u"\\win64";
 WCHAR key[100];
 unsigned used=sizeof(prefix)/sizeof(*prefix)-1;
 memcpy(key,prefix,used*sizeof(*key));
 used+=com_guid_text1411(key+used,guid);
 key[used++]='\\';
 used+=typelib_hex1411(key+used,major);
 key[used++]='.';
 used+=typelib_hex1411(key+used,minor);
 key[used++]='\\';
 const HANDLE roots[]={0x80000001u,0x80000002u};
 const unsigned locales[]={locale,locale&0x3ffu,0};
 for(unsigned i=0;i<3;++i){
  if(i&&locales[i]==locales[i-1])continue;
  unsigned end=used+typelib_hex1411(key+used,locales[i]);
  memcpy(key+end,platform,sizeof(platform));
  for(unsigned j=0;j<2;++j){
   HANDLE opened=0;
   int error=f_RegOpenKeyExW(roots[j],key,0,1,&opened);
   if(error==2||error==3)continue;
   if(error)return error;
   error=com_private_string1411(opened,u"",path,capacity);
   f_RegCloseKey(opened);
   if(error!=2&&error!=3)return error;
  }
 }
 return 2;
}
static int MS f_QueryPathOfRegTypeLib(const void *guid,uint16_t major,uint16_t minor,
                                     unsigned locale,WCHAR **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80070057u;
 *out=0;
 if(!shell_access148(guid,16,0))return (int)0x80070057u;
 WCHAR path[260];
 int error=typelib_path1411(guid,major,minor,locale,path,260);
 if(error)return error==2?(int)0x8002801du:(int)(0x80070000u|error);
 *out=f_SysAllocString(path);
 return *out?0:(int)0x8007000eu;
}
