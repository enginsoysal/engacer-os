#include "prefix.h"
typedef int(*Compare)(const void*,const void*);
API int isalnum(int);API int isalpha(int);API int toupper(int);
API char* strcat(char*,const char*);API char* strncat(char*,const char*,H);
API char* strpbrk(const char*,const char*);API H strspn(const char*,const char*);
API U strtoul(const char*,char**,int);
API void qsort(void*,H,H,Compare);
API void* bsearch(const void*,const void*,H,H,Compare);
API int *_errno(void);
static B seed[128]={
#include "seed.h"
};
typedef struct {U key,tag;} Row;
static Row a[96];static U r[1152],calls;
static int cmp(const void*x,const void*y){
 calls++;
 const Row *p=x,*q=y;
 return p->key>q->key?-1:p->key<q->key?1:0;
}
static const char* nums[]={"0","123","-1"," +42q","4294967295","4294967296","-4294967296","0xFFFFFFFF!", "0x100000000", "0x","-0x", "0000789","0000789","Z9!", "-","", "   -00123a", "+10102","1fEr","10000000000000000000000000","-0","4294967294w"};
static int bases[]={0,10,10,10,10,10,10,0,16,16,0,8,10,36,0,10,10,2,16,10,10,10};
void entry(void){
 InitCommonControls();
 for(int i=-1;i<=255;i++){
  U k=(i+1)*3;r[k]=isalpha(i);r[k+1]=isalnum(i);r[k+2]=toupper(i);
 }
 char*start=(char*)(r+772);for(U j=0;j<64;j++)start[j]=0x57;
 char*s=start+4;s[0]='X';s[1]=0;
 r[788]=strcat(s,"abc123")==s;r[789]=strncat(s,"wxyzh",3)==s;
 r[790]=strncat(s,"other",0)==s;r[791]=strpbrk(s,"y2")-s;
 r[792]=strpbrk(s,"JK")==0;r[793]=strspn(s,"Xbca21");r[794]=strspn(s,"");
 for(U i=0;i<22;i++){
  int *e=_errno();*e=0;char*end=0;
  U k=800+i*3;r[k]=strtoul(nums[i],&end,bases[i]);r[k+1]=end-nums[i];r[k+2]=*e;
 }
 for(U i=0;i<96;i++){a[i].key=seed[i]*256+i;a[i].tag=seed[127-i]*256+i;}
 qsort(a,96,sizeof(Row),cmp);r[870]=calls>0;
 for(U i=0;i<96;i++){r[880+2*i]=a[i].key;r[881+2*i]=a[i].tag;}
 calls=0;
 Row key={seed[73]*256+73,0};
 Row*b=bsearch(&key,a,96,sizeof(Row),cmp);
 r[871]=calls>0;r[872]=b?b->tag:0;r[873]=b?(U)(b-a):999;
 calls=0;key.key=0x10000;r[874]=!bsearch(&key,a,96,sizeof(Row),cmp);r[875]=calls>0;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
