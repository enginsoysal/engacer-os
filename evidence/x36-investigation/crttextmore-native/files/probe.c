#include "prefix.h"
typedef void* F;
API F _wfopen(const W*,const W*);
API int fclose(F);API int _fileno(F);
API H _get_osfhandle(int);
API F freopen(const char*,const char*,F);
API char*fgets(char*,int,F);
API int *_errno(void);
static B seed[128]={
#include "seed.h"
};
static U r[128];
static void line(F f,int n,U index){
 char buf[12];for(U i=0;i<12;i++)buf[i]=103;
 char*p=fgets(buf+1,n,f);
 r[index]=p==buf+1?1:p?2:0;
 for(U i=0;i<12;i++)r[index+i+1]=(B)buf[i];
}
void entry(void){
 InitCommonControls();int *ep=_errno();
 F f=_wfopen(DOC L"wide\u03a9.bin",L"wb");if(!f)ExitProcess(74);
 int fd=_fileno(f);H h=_get_osfhandle(fd);
 r[0]=fd>=3;r[1]=h&&h!=(H)-1;
 B data[]="hello\nA\0B\nxyz";data[0]='A'+seed[0]%26;
 r[2]=WriteFile(h,data,sizeof(data)-1,r+3,0);
 r[4]=fclose(f);*ep=0;r[5]=_get_osfhandle(fd)==(H)-1;r[6]=*ep;
 f=_wfopen(DOC L"wide\u03a9.bin",L"rb");if(!f)ExitProcess(75);
 line(f,4,32);line(f,9,45);line(f,9,58);line(f,9,71);line(f,9,84);
 fd=_fileno(f);
 const char*t="C:\\Users\\Owner\\Documents\\restart.bin";
 F w=freopen(t,"wb",f);r[7]=w==f;if(!w)ExitProcess(76);
 r[8]=fd==_fileno(w);h=_get_osfhandle(_fileno(w));
 r[9]=WriteFile(h,seed,128,r+10,0);
 F rd=freopen(t,"rb",w);r[11]=rd==w;if(!rd)ExitProcess(77);
 B data2[128];r[12]=ReadFile(_get_osfhandle(_fileno(rd)),data2,128,r+13,0);
 for(U i=0;i<128;i++)r[14]+=data2[i]!=seed[i];
 *ep=0;r[15]=!freopen("C:\\Users\\Owner\\Documents\\missingXYZ.bin","rb",rd);r[16]=*ep;
 *ep=0;r[17]=_get_osfhandle(fd)==(H)-1;r[18]=*ep;
 *ep=0;r[19]=!_wfopen(DOC L"missingXYZ.bin",L"rb");r[20]=*ep;
 *ep=0;r[21]=!_wfopen(L"C:\\Users\\OtherQA\\Test.bin",L"wb");r[22]=*ep;
 *ep=0;r[23]=_get_osfhandle(-17)==(H)-1;r[24]=*ep;
 H q=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(q,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(q))ExitProcess(83);
 ExitProcess(0);
}
