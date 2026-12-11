#include <stdint.h>
typedef struct {int32_t left,top,right,bottom;} rect;
typedef void *handle;
__declspec(dllimport) int SetRect(rect *,int32_t,int32_t,int32_t,int32_t);
__declspec(dllimport) int UnionRect(rect *,const rect *,const rect *);
__declspec(dllimport) handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
static int equal(rect a,rect b){
    return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;
}
static uint32_t seed=UINT32_C(3281970461);
static int coordinate(void){
    seed=1664525u*seed+1013904223u;
    return (int)(seed>>16)-32768;
}
void entry(void);
void *volatile relocation=&entry;
void entry(void){
    rect a,b,out;
    rect wide={INT32_MIN,-8,INT32_MAX,8},small={-4,-4,4,4};
    if(!SetRect(&a,wide.left,wide.top,wide.right,wide.bottom)||!equal(a,wide))ExitProcess(81);
    if(!UnionRect(&out,&a,&small)||!equal(out,wide))ExitProcess(82);
    unsigned written=0;
    for(unsigned i=0;i<64;++i){
        int x=coordinate(),y=coordinate(),u=coordinate(),v=coordinate();
        if(!SetRect(&a,x,y,x+12,y+7)||!SetRect(&b,u,v,u+18,v+9))ExitProcess(83);
        rect expected={x<u?x:u,y<v?y:v,x+12>u+18?x+12:u+18,y+7>v+9?y+7:v+9};
        if(!UnionRect(&a,&a,&b)||!equal(a,expected))ExitProcess(84);
        rect empty={x,y,x-1,y+1};
        if(!UnionRect(&b,&empty,&b)||!equal(b,(rect){u,v,u+18,v+9}))ExitProcess(85);
        if(UnionRect(&out,&empty,&empty)||!equal(out,(rect){0}))ExitProcess(86);
    }
    static const char message[]="M14_RECT_API_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0)||
       written!=sizeof(message)-1)ExitProcess(87);
    ExitProcess(0);
}
