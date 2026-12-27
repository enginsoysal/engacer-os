/* Fresh native-format PE32 input interpreted as data. */
typedef unsigned U;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
API U GetProcessHeap(void);
API B *HeapAlloc(U,U,U);
API B *HeapReAlloc(U,U,B*,U);
API U HeapSize(U,U,B*);
API U HeapFree(U,U,B*);
API B *LocalAlloc(U,U);
API U LocalSize(B*);
API B *LocalFree(B*);
API U CreateFileMappingA(U,U,U,U,U,U);
API B *MapViewOfFile(U,U,U,U,U);
API U UnmapViewOfFile(B*);
API B *VirtualAlloc(U,U,U,U);
API U VirtualFree(B*,U,U);
API U CloseHandle(U);
API U FindClose(U);
U entry(void){
#if MODE==10
 U h=GetProcessHeap();
 B *own=HeapAlloc(h,8,103);
 if(!own)return 224;
 own[0]=23;own[102]=71;
 if(HeapReAlloc(h,8,own,1031)||HeapSize(h,0,own)!=103)return 225;
 U code=SEED+own[0]+own[102];
 if(!HeapFree(h,0,own))return 226;
 return code;
#elif MODE==2
 U h=GetProcessHeap();
 B *local=LocalAlloc(64,27),*block=HeapAlloc(h,8,83);
 if(!local||!block||local==block||local[26]||block[82])return 201;
 if(LocalSize(local)!=27||HeapSize(h,0,block)!=83)return 202;
 if(HeapFree(h,0,local)||LocalFree(block)!=block)return 203;
 if(HeapSize(h,0,local)!=~0u||LocalSize(block))return 204;
 local[26]=11;block[0]=31;block[82]=48;
 B *grow=HeapReAlloc(h,8,block,145);
 if(!grow||grow[0]!=31||grow[82]!=48||grow[144]||HeapSize(h,0,grow)!=145)return 205;
 if(HeapSize(h,0,block)!=~0u)return 206;
 B *shrink=HeapReAlloc(h,0,grow,13);
 if(!shrink||shrink[0]!=31||HeapSize(h,0,shrink)!=13)return 207;
 U code=SEED+shrink[0]+local[26];
 if(!HeapFree(h,0,shrink)||HeapFree(h,0,shrink))return 208;
 if(LocalFree(local)||LocalFree(local)!=local)return 209;
 return code;
#elif MODE==5
 return VirtualAlloc(0,4097,0x3000,4)?210:SEED;
#elif MODE==6
 return LocalAlloc(2,32)?210:211;
#elif MODE==8
 return HeapAlloc(123,0,16)?210:211;
#else
 U map=CreateFileMappingA(~0u,0,4,0,4096,0);
 if(!map)return 212;
#if MODE==7 || MODE==9
 return SEED;
#endif
 B *ro=MapViewOfFile(map,4,0,0,4096);
#if MODE==4
 if(ro||!CloseHandle(map))return 213;
 return SEED;
#endif
 B *rw=MapViewOfFile(map,2,0,0,4096);
 B *mem=VirtualAlloc(0,4097,0x3000,4);
 if(!ro||!rw||!mem||ro==rw||rw==mem||ro==mem)return 214;
 if(((U)ro&65535)||((U)rw&65535)||((U)mem&65535))return 215;
 if(FindClose(map)||!CloseHandle(map)||CloseHandle(map))return 216;
 if(MapViewOfFile(map,4,0,0,4096))return 217;
 rw[4095]=42;mem[4096]=13;
 if(ro[4095]!=42)return 218;
 if(VirtualFree(ro,0,0x8000)||UnmapViewOfFile(mem)||UnmapViewOfFile(ro+1))return 219;
 if(ro[4095]!=42||mem[4096]!=13)return 220;
#if MODE==3
 if(UnmapViewOfFile(ro)||ro[4095]!=42)return 221;
#endif
 if(!UnmapViewOfFile(ro)||UnmapViewOfFile(ro))return 222;
 U code=SEED+rw[4095]+mem[4096];
 if(!UnmapViewOfFile(rw)||!VirtualFree(mem,0,0x8000)||VirtualFree(mem,0,0x8000))return 223;
 return code;
#endif
}
