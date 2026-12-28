typedef unsigned U;typedef __UINTPTR_TYPE__ H;
typedef U (__cdecl *Control)(U,U);
int _fltused=0;
static void capture(U*r,Control c,U value,U mask){
 unsigned short cw;U mx;int a,b,sa,sb;double pos=1.5,neg=-1.5;
 r[0]=value;r[1]=mask;r[2]=c(value,mask);
 __asm__ volatile ("fnstcw %0\n\tstmxcsr %1" : "=m"(cw),"=m"(mx)::"memory");
 r[3]=cw;r[4]=mx;
 __asm__ volatile ("fldl %4\n\tfistpl %0\n\tfldl %5\n\tfistpl %1\n\tcvtsd2si %4,%2\n\tcvtsd2si %5,%3" : "=m"(a),"=m"(b),"=r"(sa),"=r"(sb):"m"(pos),"m"(neg):"st","memory");
 r[5]=a;r[6]=b;r[7]=sa;r[8]=sb;r[9]=c(0,0);
}
static void run(U*r,Control c){
 U init=c(0,0);
 capture(r,c,0,0);capture(r+10,c,0x100,0x300);capture(r+20,c,0x200,0x300);capture(r+30,c,0x300,0x300);
 capture(r+40,c,0,0x300);capture(r+50,c,0,0x10);capture(r+60,c,0x10,0x10);capture(r+70,c,init,0x310);
}
