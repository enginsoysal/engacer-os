typedef unsigned U;typedef __UINTPTR_TYPE__ H;
#ifndef _WIN64
volatile U snap[48];
volatile H proc;
volatile U observed[8];
void __cdecl raise_inside(void);
int __cdecl catch_one(U*record,void*frame,void*context,void*dispatch){
 snap[40]=snap[40]*10+1;observed[0]++;observed[1]=record[0];observed[2]=(U)frame;observed[3]=!!context;
 return 0;
}
int __cdecl catch_two(U*record,void*frame,void*context,void*dispatch){
 snap[40]=snap[40]*10+2;observed[4]++;observed[5]=record[0];observed[6]=(U)frame;observed[7]=!!context;
 return 1;
}
__declspec(naked) void observe(void){
 __asm__ volatile(
 "pushl %ebx\n\tpushl %esi\n\tpushl %edi\n\t"
 "movl %esp,_snap\n\tmovl %ebp,_snap+4\n\tmovl %fs:0,%ecx\n\tmovl %ecx,_snap+8\n\t"
 "movl $_catch_one,%eax\n\tmovl %eax,_snap+12\n\tcalll *_proc\n\t1: movl $1b,_snap+48\n\t"
 "movl %esp,_snap+16\n\tmovl %ebp,_snap+20\n\tmovl %eax,_snap+24\n\tmovl %fs:0,%ecx\n\tmovl %ecx,_snap+28\n\t"
 "movl %esp,%esi\n\tmovl $_snap+32,%edi\n\tmovl $4,%ecx\n\tcld\n\trep movsl\n\t"
 "movl %esp,_snap+64\n\tmovl %ebp,_snap+68\n\tmovl %fs:0,%ecx\n\tmovl %ecx,_snap+72\n\t"
 "movl $_catch_two,%eax\n\tmovl %eax,_snap+76\n\tcalll *_proc\n\t2: movl $2b,_snap+112\n\t"
 "movl %esp,_snap+80\n\tmovl %ebp,_snap+84\n\tmovl %eax,_snap+88\n\tmovl %fs:0,%ecx\n\tmovl %ecx,_snap+92\n\t"
 "movl %esp,%esi\n\tmovl $_snap+96,%edi\n\tmovl $4,%ecx\n\trep movsl\n\t"
 "calll _raise_inside\n\t"
 "movl _snap+72,%eax\n\tmovl %eax,%fs:0\n\tmovl _snap+64,%esp\n\tmovl _snap+68,%ebp\n\t"
 "movl %esp,_snap+128\n\tmovl %ebp,_snap+132\n\tmovl %fs:0,%eax\n\tmovl %eax,_snap+136\n\t"
 "movl _snap+8,%eax\n\tmovl %eax,%fs:0\n\tmovl _snap,%esp\n\tmovl _snap+4,%ebp\n\t"
 "movl %esp,_snap+144\n\tmovl %ebp,_snap+148\n\tmovl %fs:0,%eax\n\tmovl %eax,_snap+152\n\t"
 "popl %edi\n\tpopl %esi\n\tpopl %ebx\n\tretl\n\t");
}
#endif
