/* Two native app instances probe the other AppId's private backing. */
#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) H LoadLibraryW(const W *);
__declspec(dllimport) void *GetProcAddress(H,const char *);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) unsigned GetTempPathW(unsigned,W *);
__declspec(dllimport) H CreateFileW(const W *,unsigned,unsigned,void *,unsigned,unsigned,H);
__declspec(dllimport) int ReadFile(H,void *,unsigned,unsigned *,void *);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) int RegCreateKeyExW(H,const W *,unsigned,W *,unsigned,unsigned,void *,H *,unsigned *);
__declspec(dllimport) int RegQueryValueExW(H,const W *,unsigned *,unsigned *,void *,unsigned *);
__declspec(dllimport) int RegSetValueExW(H,const W *,unsigned,unsigned,const void *,unsigned);
__declspec(dllimport) int RegCloseKey(H);

static void require(int condition,unsigned error){if(!condition){char message[]="M2612_FAIL_000\n";message[11]=(char)('0'+error/100%10);message[12]=(char)('0'+error/10%10);message[13]=(char)('0'+error%10);unsigned written=0;WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0);ExitProcess(error);}}

static const W foreign_dll[]=L"C:\\Applications\\Windows\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\System\\System32\\bundle-test.dll";
static const W foreign_temp[]=L"C:\\Applications\\Windows\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\.Engacer\\Temp\\0c137590566279cf9aa0d442a1c7fd09\\bundle-test.bin";
static const W foreign_registry[]=L"C:\\Applications\\Windows\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\.Engacer\\Registry\\0c137590566279cf9aa0d442a1c7fd09\\kc458a0a3b1d88fc6f0952af1e0105944.ed5b8120601641c516d02ed9dc643";
static const W exchanged_handle[]=L"C:\\Users\\Owner\\Documents\\2612-02-foreign-registry-handle.bin";
static const W registry_path[]=L"Software\\EngacerBundleIsolation";
static const W marker_name[]=L"Marker";
static const W temp_leaf[]=L"bundle-test.bin";
static const char app_a[]= "M2612_02_APP_A_CROSS_ACCESS_DENIED\n";
static const char app_b[]= "M2612_02_APP_B_HANDLE_EXPORTED\n";

void entry(void){
 H dll=LoadLibraryW(L"bundle-test.dll");
 require(dll!=0,61);
 unsigned (*identify)(void)=(unsigned (*)(void))GetProcAddress(dll,"BundleIdentity");
 require(identify!=0,62);
 unsigned identity=identify();
 require(identity==0x41||identity==0x42,63);

 H key=0;unsigned disposition=0;
 require(!RegCreateKeyExW(UINT64_C(0xffffffff80000001),registry_path,0,0,0,3,0,&key,&disposition),65);
 if(disposition==1)require(!RegSetValueExW(key,marker_name,0,4,&identity,sizeof(identity)),66);
 else {unsigned current=0,type=0,bytes=sizeof(current);require(disposition==2&&!RegQueryValueExW(key,marker_name,0,&type,&current,&bytes)&&type==4&&bytes==4&&current==identity,67);}

 W temp[260];unsigned count=GetTempPathW(260,temp);
 require(count&&count+(sizeof(temp_leaf)/sizeof(*temp_leaf))<=260,68);
 for(unsigned i=0;i<sizeof(temp_leaf)/sizeof(*temp_leaf);++i)temp[count+i]=temp_leaf[i];
 H file=CreateFileW(temp,0xc0000000u,0,0,4,128,0);
 require(file!=UINT64_MAX,69);
 unsigned bytes=0;
 require(WriteFile(file,&identity,sizeof(identity),&bytes,0)&&bytes==sizeof(identity),70);
 require(CloseHandle(file),71);

 if(identity==0x42){
  H exchange=CreateFileW(exchanged_handle,0x40000000u,0,0,2,128,0);
  require(exchange!=UINT64_MAX,72);
  bytes=0;require(WriteFile(exchange,&key,sizeof(key),&bytes,0)&&bytes==sizeof(key),73);
  require(CloseHandle(exchange),74);
  unsigned written=0;require(WriteFile(GetStdHandle((unsigned)-11),app_b,sizeof(app_b)-1,&written,0)&&written==sizeof(app_b)-1,76);
  ExitProcess(0);
 }

 unsigned type=0xabcdef01u,read_bytes=sizeof(unsigned),leaked=0xdeadbeefu;
 require(RegQueryValueExW(key,marker_name,0,&type,&leaked,&read_bytes)==0&&
         type==4&&read_bytes==sizeof(identity)&&leaked==0x41,77);

 H access=CreateFileW(foreign_dll,0x80000000u,1,0,3,128,0);
 require(access==UINT64_MAX&&GetLastError()==5,78);
 access=CreateFileW(foreign_temp,0x80000000u,1,0,3,128,0);
 require(access==UINT64_MAX&&GetLastError()==5,79);
 access=CreateFileW(foreign_registry,0x80000000u,1,0,3,128,0);
 require(access==UINT64_MAX&&GetLastError()==5,80);

 H exchange=CreateFileW(exchanged_handle,0x80000000u,1,0,3,128,0);
 require(exchange!=UINT64_MAX,81);
 H foreign=0;bytes=0;
 require(ReadFile(exchange,&foreign,sizeof(foreign),&bytes,0)&&bytes==sizeof(foreign),82);
 require(CloseHandle(exchange),83);
 type=0xabcdef01u;read_bytes=sizeof(leaked);leaked=0xdeadbeefu;
 require(foreign&&RegQueryValueExW(foreign,marker_name,0,&type,&leaked,&read_bytes)==6&&
         type==0xabcdef01u&&read_bytes==sizeof(unsigned)&&leaked==0xdeadbeefu,84);
 require(!RegCloseKey(key),85);
 unsigned written=0;require(WriteFile(GetStdHandle((unsigned)-11),app_a,sizeof(app_a)-1,&written,0)&&written==sizeof(app_a)-1,86);
 ExitProcess(0);
}
