/* Current-owner known folders, using kernel-bound roots, not mutable environment
 * overrides. Queries do not create anything unless CSIDL_FLAG_CREATE is set. */
static int shell_folder_error148(WCHAR*out,unsigned error){if(out)out[0]=0;return(int)(0x80070000u|error);}
static int MS f_SHGetFolderPathW(HANDLE owner,int csidl,HANDLE token,unsigned flags,WCHAR*out){
 (void)owner;if(!out)return(int)0x80070057u;out[0]=0;
 if(token)return(int)0x80070005u;
 if(csidl<0||((unsigned)csidl&~0xf0ffu)||flags>1||(((unsigned)csidl&0xc000u)==0xc000u))return(int)0x80070057u;
 unsigned id=(unsigned)csidl&255u;const char*suffix=0;
 switch(id){
 case 0x28:suffix="";break;
 case 0x05:suffix="/Documents";break;
 case 0x00:case 0x10:suffix="/Desktop";break;
 case 0x1a:suffix="/AppData/Roaming";break;
 case 0x1c:suffix="/AppData/Local";break;
 case 0x02:suffix="/AppData/Roaming/Microsoft/Windows/Start Menu/Programs";break;
 case 0x0b:suffix="/AppData/Roaming/Microsoft/Windows/Start Menu";break;
 case 0x07:suffix="/AppData/Roaming/Microsoft/Windows/Start Menu/Programs/Startup";break;
 case 0x06:suffix="/Favorites";break;
 case 0x0d:suffix="/Music";break;
 case 0x0e:suffix="/Videos";break;
 case 0x27:suffix="/Pictures";break;
 default:return id>0x3f?(int)0x80070057u:(int)0x80004001u;
 }
 char native[256],windows[512];copy8(native,job8->user_root,256);
 unsigned root=len8(native),extra=len8(suffix);if(root+extra>=256)return shell_folder_error148(out,206);append8(native,suffix,256);
 winpath8(native,windows,sizeof(windows));WCHAR result[260];if(utf8_to16(windows,result,260)<0)return shell_folder_error148(out,206);
 if(!((unsigned)csidl&0x4000u)){
  if(id==0x1a||id==0x1c){
   char resolved[256];
   if(!nativepath8(result,resolved))return shell_folder_error148(out,f_GetLastError());
   if(!equal8(native,resolved)){copy8(native,resolved,sizeof(native));root=len8(native);extra=0;}
  }
  w8_file_info info;int status=stat8(native,&info);
  if(status&&((unsigned)csidl&0x8000u)){
   for(unsigned at=root+1;at<=root+extra;++at)if(!native[at]||native[at]=='/'){
    char separator=native[at];native[at]=0;
    if(stat8(native,&info)&&mkdir8(native)){native[at]=separator;return(int)0x80004005u;}
    native[at]=separator;
   }
   status=stat8(native,&info);
  }
  if(status)return shell_folder_error148(out,3);
  if(info.kind!=2)return shell_folder_error148(out,267);
 }
 memcpy(out,result,((size_t)wlen8(result)+1)*sizeof(WCHAR));return 0;
}

/* The folder identity is the full 128-bit KNOWNFOLDERID. */
static int MS f_SHGetKnownFolderPath(const void *id,unsigned flags,HANDLE token,WCHAR **out){
 static const struct {unsigned csidl;uint8_t guid[16];} folders[]={
  {40,{0x8f,0x85,0x6c,0x5e,0x22,0x0e,0x60,0x47,0x9a,0xfe,0xea,0x33,0x17,0xb6,0x71,0x73}}, /* Profile */
  {16,{0x3a,0xcc,0xbf,0xb4,0x2c,0xdb,0x4c,0x42,0xb0,0x29,0x7f,0xe9,0x9a,0x87,0xc6,0x41}}, /* Desktop */
  {5,{0xd0,0x9a,0xd3,0xfd,0x8f,0x23,0xaf,0x46,0xad,0xb4,0x6c,0x85,0x48,0x03,0x69,0xc7}}, /* Documents */
  {28,{0x85,0x27,0xb3,0xf1,0xba,0x6f,0xcf,0x4f,0x9d,0x55,0x7b,0x8e,0x7f,0x15,0x70,0x91}}, /* LocalAppData */
  {26,{0xdb,0x85,0xb6,0x3e,0xf9,0x65,0xf6,0x4c,0xa0,0x3a,0xe3,0xef,0x65,0x72,0x9f,0x3d}}, /* RoamingAppData */
  {13,{0x71,0xd5,0xd8,0x4b,0x19,0x6d,0xd3,0x48,0xbe,0x97,0x42,0x22,0x20,0x08,0x0e,0x43}}, /* Music */
  {14,{0x1d,0x9b,0x98,0x18,0xb5,0x99,0x5b,0x45,0x84,0x1c,0xab,0x7c,0x74,0xe4,0xdd,0xfc}}, /* Videos */
  {39,{0x30,0x81,0xe2,0x33,0x1e,0x4e,0x76,0x46,0x83,0x5a,0x98,0x39,0x5c,0x3b,0xc3,0xbb}}, /* Pictures */
  {2,{0x77,0x5d,0x7f,0xa7,0x2b,0x2e,0xc3,0x44,0xa6,0xa2,0xab,0xa6,0x01,0x05,0x4a,0x51}}, /* Programs */
  {11,{0xc3,0x53,0x5b,0x62,0x48,0xab,0xc1,0x4e,0xba,0x1f,0xa1,0xef,0x41,0x46,0xfc,0x19}}, /* StartMenu */
  {7,{0xbb,0x20,0x7d,0xb9,0x6a,0xf4,0x97,0x4c,0xba,0x10,0x5e,0x36,0x08,0x43,0x08,0x54}}, /* Startup */
  {6,{0x61,0xf7,0x77,0x17,0xad,0x68,0x8a,0x4d,0x87,0xbd,0x30,0xb7,0x59,0xfa,0x33,0xdd}}, /* Favorites */
 };
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80004003u;
 *out=0;
 if(!id||sys8(W8_SYS_ACCESS,(uintptr_t)id,16,1,0,0))return (int)0x80070057u;
 if(flags&~0xc000u)return (int)0x80070057u;
 for(unsigned i=0;i<sizeof(folders)/sizeof(folders[0]);++i){
  if(memcmp(id,folders[i].guid,16))continue;
  WCHAR path[260];
  int hr=f_SHGetFolderPathW(0,folders[i].csidl|flags,token,0,path);
  if(hr)return hr;
  size_t bytes=(wlen8(path)+1)*sizeof(WCHAR);
  WCHAR *copy=alloc8(bytes);
  if(!copy)return (int)0x8007000eu;
  memcpy(copy,path,bytes);
  *out=copy;
  return 0;
 }
 return (int)0x80070057u;
}
