typedef void (__stdcall *Init)(void*);
typedef U (__stdcall *Clear)(void*);
typedef U (__stdcall *Copy)(void*,const void*);
typedef W *(__stdcall *Allocate)(const W*,U);
typedef U (__stdcall *Size)(const W*);
typedef struct {U guard[2];W vt; W reserve[3];H val;H extra;} Cell;
_Static_assert(sizeof(Cell)==(sizeof(H)==4?24:32),"ABI");
static _Alignas(8) U source[10],target[10];
static void fill(U *a,U value){
 for(U i=0;i<10;i++)a[i]=value;
}
static void snapshot(U *r,U *a){
 for(U i=0;i<10;i++)r[i]=a[i];
}
static void measure(H dll,U *r){
 Init init=(Init)GetProcAddress(dll,"VariantInit");
 Clear clear=(Clear)GetProcAddress(dll,"VariantClear");
 Copy copy=(Copy)GetProcAddress(dll,"VariantCopy");
 Allocate alloc=(Allocate)GetProcAddress(dll,"SysAllocStringLen");
 Size len=(Size)GetProcAddress(dll,"SysStringLen");
 r[0]=init&&clear&&copy&&alloc&&len;
 if(!r[0])return;
 r[1]=(H)init==GetProcAddress(dll,(const char*)8);
 r[2]=(H)clear==GetProcAddress(dll,(const char*)9);
 r[3]=(H)copy==GetProcAddress(dll,(const char*)10);
 if(!r[1]||!r[2]||!r[3])return;
 init=(Init)GetProcAddress(dll,(const char*)8);
 clear=(Clear)GetProcAddress(dll,(const char*)9);
 copy=(Copy)GetProcAddress(dll,(const char*)10);
 Cell *s=(Cell*)source,*t=(Cell*)target;
 fill(source,0xababababu);
 init(&s->vt);snapshot(r+8,source);
 fill(source,0xababababu);s->vt=3;source[4]=0x8ac32f72u;
 r[4]=clear(&s->vt);snapshot(r+18,source);
 s->vt=0xffff;r[5]=clear(&s->vt);snapshot(r+28,source);
 fill(target,0x55555555);t->vt=3;
 r[6]=copy(&t->vt,&s->vt);snapshot(r+38,target);
 s->vt=3;r[7]=copy(&t->vt,&s->vt);snapshot(r+48,target);
 s->vt=5;source[4]=0;source[5]=0xc00c0000;
 r[58]=copy(&t->vt,&s->vt);snapshot(r+59,target);
 r[69]=copy(&t->vt,&t->vt);snapshot(r+70,target);
 static const W data[]={0x2665,0,0x6587,0xd83d,0xde80};
 s->vt=8;s->val=(H)alloc(data,5);
 if(!s->val)return;
 r[80]=copy(&t->vt,&s->vt);
 r[81]=t->vt;r[82]=!!t->val;r[83]=t->val!=s->val;
 if(r[80]||r[81]!=8||!r[82]||!r[83])return;
 H same=t->val;
 r[84]=copy(&t->vt,&t->vt);r[85]=same==t->val;
 ((W*)s->val)[0]=7;
 r[86]=clear(&s->vt);r[87]=s->vt;
 r[88]=len((W*)t->val);
 for(U i=0;i<6;i++)r[89+i]=((W*)t->val)[i];
 r[95]=clear(&t->vt);r[96]=t->vt;
 W *shared=alloc(data,5);
 if(!shared)return;
 s->vt=0x4008;s->val=(H)&shared;
 r[97]=copy(&t->vt,&s->vt);
 r[98]=t->vt;r[99]=t->val==s->val;
 r[100]=clear(&s->vt);r[101]=clear(&t->vt);
 r[102]=len(shared);r[103]=shared[2];
 s->vt=8;s->val=(H)shared;
 r[104]=clear(&s->vt);r[105]=1;
}

