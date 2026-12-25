typedef unsigned U;
static volatile U attach, calls;
static volatile U *volatile observed;
static void *volatile instance;

#if KIND==5
__declspec(dllimport) U __stdcall GetStdHandle(int);
__declspec(dllimport) U __stdcall WriteFile(U,const void*,U,U*,void*);
static void report(U reason,U base){
    char text[20];
    text[0]='R';
    for(U i=0;i<2;++i){
        U x=i?base:reason;
        text[1+i*9]=' ';
        for(U j=0;j<8;j++)text[2+i*9+j]="0123456789abcdef"[(x>>(28-4*j))&15];
    }
    text[19]='\n';
    U n;
    WriteFile(GetStdHandle(-11),text,20,&n,0);
}
#endif
int __stdcall DllMain(void *module,U reason,void *reserved){
#if KIND==5
    report(reason,(U)module);
    if(reason==1)return 0;
#endif
    if(reason==1){++attach;instance=module;}
    if(reason==0&&observed){
        volatile U *p=observed;
        p[KIND==2?6:5]=++p[0];
    }
    return 1;
}

#if KIND==2
__declspec(dllexport) U Mix(U x,volatile U *p){
    observed=p;
    p[1]=attach;
    p[3]=++calls;
    p[8]=(U)instance;
    return (x*2654435761u+calls)^0x173bedc5;
}
#elif KIND==3
__declspec(dllimport) U Mix(U,volatile U*);
__declspec(dllexport) U Fold(U x,volatile U *p){
    observed=p;
    p[2]=attach;
    p[4]=++calls;
    p[7]=(U)instance;
    return Mix(x^0x536927c1,p)+calls*113u;
}
#else
__declspec(dllexport) U WrongWidth(U x,volatile U *p){
    observed=p;
    return x^attach^calls;
}
#endif
