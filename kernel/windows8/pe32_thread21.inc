/* IA-32 compatibility mode uses the cached descriptor base for FS.
 * Rebind it at each dispatch, including after a preemption. The GDT is
 * per CPU and interrupts are disabled during both transitions. */
typedef struct {uint32_t low,high;uint16_t selector;volatile uint64_t *entry;} fs_state21;
static void enter_fs21(fs_state21 *saved,uint32_t teb){
 struct __attribute__((packed)){uint16_t limit;uint64_t base;} table;
 __asm__ volatile("sgdt %0":"=m"(table));
 saved->entry=(volatile uint64_t*)(uintptr_t)table.base+8;
 __asm__ volatile("movw %%fs,%0":"=rm"(saved->selector));
 __asm__ volatile("rdmsr":"=a"(saved->low),"=d"(saved->high):"c"(0xc0000100u));
 /* One 4 KiB TEB. The page tables still enforce user access. */
 *saved->entry=UINT64_C(0x0040f30000000fff)|((uint64_t)(teb&0xffffff)<<16)|((uint64_t)(teb>>24)<<56);
 __asm__ volatile("movw %0,%%fs"::"r"((uint16_t)0x43):"memory");
}
static void leave_fs21(const fs_state21 *saved){
 __asm__ volatile("movw %0,%%fs"::"rm"(saved->selector):"memory");
 *saved->entry=0;
 __asm__ volatile("wrmsr"::"a"(saved->low),"d"(saved->high),"c"(0xc0000100u):"memory");
}
