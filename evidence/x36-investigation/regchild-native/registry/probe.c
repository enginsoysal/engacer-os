/* Freestanding caller with dynamic Windows ABI imports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API U FreeLibrary(H);
static U out[160];static U *volatile anchor=out;static B input[128];static W name[16];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);

 H dll=LoadLibraryA("ADVAPI32.dll");out[2]=!!dll;
#define LOOK(fn,sym,...) U (__stdcall *fn)(__VA_ARGS__)=(void*)GetProcAddress(dll,#sym)
 LOOK(create,RegCreateKeyExW,H,W*,U,W*,U,U,void*,H*,U*);
 LOOK(open,RegOpenKeyExW,H,W*,U,U,H*);
 LOOK(set,RegSetValueExW,H,W*,U,U,B*,U);
 LOOK(get,RegQueryValueExW,H,W*,U*,U*,B*,U*);
 LOOK(ek,RegEnumKeyW,H,U,W*,U);
 LOOK(ev,RegEnumValueW,H,U,W*,U*,U*,U*,B*,U*);
 LOOK(dk,RegDeleteKeyW,H,W*);
 LOOK(dv,RegDeleteValueW,H,W*);
 LOOK(close,RegCloseKey,H);
 out[3]=create&&open&&set&&get&&ek&&ev&&dk&&dv&&close;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"NotARegApi");out[7]=GetLastError();
 if(!out[3])goto done;
 H root=(H)(int)0x80000001u,parent=0,child=0,ro=0;
 W *path=L"Software\\Tests\\Test7",*sub=L"C\u00f6d\u00e9",*value=L"V\u00e4lue";
 U d=0,t=0,b=0,c=0;B *data=(B*)(out+16);
 out[8]=create(root,path,0,0,0,0xf003f,0,&parent,&d);out[9]=d;
 if(fresh){
   b=128;out[10]=get(parent,L"persist",0,&t,data,&b);out[11]=t;out[12]=b;
   out[13]=dv(parent,L"persist");
 }else{
   for(U i=0;i<128;i++)data[i]=input[i];
 }
 out[14]=create(parent,sub,0,0,0,0xf003f,0,&child,&d);out[15]=d;
 out[48]=close(child);
 out[49]=set(parent,value,0,3,input,128);
 name[2]=0x4321;out[50]=ek(parent,0,name,2);out[51]=name[2];
 name[5]=0x9786;out[52]=ek(parent,0,name,5);
 for(U i=0;i<6;i++)out[64+i]=name[i];
 out[53]=ek(parent,1,name,16);
 b=3;c=16;out[54]=ev(parent,0,name,&c,0,&t,(B*)(out+80),&b);out[55]=b;
 b=128;c=6;name[6]=0x1234;out[112]=0x11335577;
 out[57]=ev(parent,0,name,&c,0,&t,(B*)(out+80),&b);out[58]=t;out[59]=b;out[60]=c;
 for(U i=0;i<7;i++)out[70+i]=name[i];
 b=128;c=16;out[61]=ev(parent,1,name,&c,0,&t,0,&b);
 out[62]=open(root,path,0,0x20019,&ro);
 out[63]=dv(ro,value);out[113]=dk(ro,sub);out[114]=close(ro);
 out[115]=dv(parent,value);out[116]=dv(parent,value);
 out[117]=dk(parent,sub);out[118]=dk(parent,sub);
 out[119]=close(parent);
 out[120]=open(root,path,0,0xf003f,&parent);
 out[121]=open(parent,sub,0,1,&child);b=128;
 out[122]=get(parent,value,0,&t,data,&b);
 out[123]=ek(parent,0,name,16);
 c=16;out[124]=ev(parent,0,name,&c,0,&t,0,&b);
 if(!fresh)out[125]=set(parent,L"persist",0,3,input,128);
 out[126]=close(parent);
 if(fresh){out[127]=dk(root,path);out[128]=open(root,path,0,1,&parent);}
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
