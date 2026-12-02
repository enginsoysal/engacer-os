/* Keep both Windows address windows disjoint from the kernel and each other. */
#include <assert.h>
#include <engine/windows8.h>

int main(void){
 assert(W8_X86_BASE>=UINT64_C(0x40000000));
 assert(W8_X86_LIMIT<UINT64_C(0x100000000));
 assert((W8_X86_BASE>>30)==((W8_X86_LIMIT-1)>>30));
 assert(w8_user_range1410(1,W8_X86_BASE,4096));
 assert(w8_user_range1410(1,W8_X86_LIMIT-4096,4096));
 assert(!w8_user_range1410(1,W8_X86_BASE-1,1));
 assert(!w8_user_range1410(1,W8_X86_LIMIT,0));
 assert(!w8_user_range1410(1,W8_X86_LIMIT-4096,4097));
 assert(!w8_user_range1410(1,W8_X86_BASE,UINT64_MAX));
 assert(!w8_user_range1410(1,W8_BASE,1));
 assert(w8_user_range1410(0,W8_BASE,W8_LIMIT-W8_BASE));
 assert(!w8_user_range1410(0,W8_X86_BASE,1));
 assert(!w8_user_range1410(0,W8_LIMIT-1,2));
 assert((W8_FIXED_PE_BASE1412>>21)==((W8_FIXED_PE_LIMIT1412-1)>>21));
 assert(!w8_user_range1410(0,W8_FIXED_PE_BASE1412-1,1));
 assert(!w8_user_range1410(0,W8_FIXED_PE_LIMIT1412,1));
 assert(!w8_user_range1410(0,W8_FIXED_PE_LIMIT1412-4096,4097));
 assert(!w8_user_range1410(0,W8_FIXED_PE_BASE1412,UINT64_MAX));
 assert(!w8_user_range1410(1,W8_FIXED_PE_BASE1412,4096));
#if defined(ENGINE_M14) && !defined(ENGINE_SETUP_MEDIA75)
 assert(w8_user_range1410(0,W8_FIXED_PE_BASE1412,W8_FIXED_PE_LIMIT1412-W8_FIXED_PE_BASE1412));
#else
 assert(!w8_user_range1410(0,W8_FIXED_PE_BASE1412,4096));
#endif
 return 0;
}
