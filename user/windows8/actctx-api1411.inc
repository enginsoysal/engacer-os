typedef struct {
 unsigned size,flags;
 const WCHAR *source;
 uint16_t architecture,language;
 const WCHAR *directory,*resource,*application;
 HANDLE module;
} actctx_input1411;

/* Until assembly binding is available, only the null/default context can be active. */
#define ACTCTX_DEPTH1411 32
static uint64_t actctx_stacks1411[16][ACTCTX_DEPTH1411];
static unsigned actctx_depth1411[16];
static uint64_t actctx_cookie1411;

static void actctx_thread_exit1411(void){actctx_depth1411[tid142()&255]=0;}

static HANDLE MS f_CreateActCtxW(const actctx_input1411 *input){
 if(!input||sys8(W8_SYS_ACCESS,(uintptr_t)input,sizeof(*input),1,0,0)||
    input->size!=sizeof(*input)||(input->flags&~0xbfu)||
    (!input->source&&!(input->flags&128))){
  last8(87);return UINT64_MAX;
 }
 if(input->flags&128){
  if(!input->module||!(input->flags&8)||!input->resource){last8(14001);return UINT64_MAX;}
  unsigned error;
  pe8_find_resource(input->module,(const WCHAR*)(uintptr_t)24,input->resource,
                    input->flags&2?input->language:0x409,(input->flags&2)!=0,&error);
  last8(error?error:50);
 }else{
  unsigned attributes=f_GetFileAttributesW(input->source);
  if(attributes!=UINT32_MAX)last8(attributes&16?14001:50);
 }
 return UINT64_MAX;
}

static int MS f_ActivateActCtx(HANDLE context,uint64_t *cookie){
 if(context||!cookie||sys8(W8_SYS_ACCESS,(uintptr_t)cookie,sizeof(*cookie),2,0,0)){
  last8(87);return 0;
 }
 unsigned row=tid142()&255,depth=actctx_depth1411[row];
 if(depth==ACTCTX_DEPTH1411){last8(8);return 0;}
 uint64_t token=__atomic_add_fetch(&actctx_cookie1411,1,__ATOMIC_RELAXED);
 actctx_stacks1411[row][depth]=token;
 actctx_depth1411[row]=depth+1;
 *cookie=token;
 return 1;
}

static int MS f_DeactivateActCtx(unsigned flags,uint64_t cookie){
 unsigned row=tid142()&255,depth=actctx_depth1411[row],index=depth;
 if(flags&~1u){last8(87);return 0;}
 while(index&&actctx_stacks1411[row][index-1]!=cookie)--index;
 if(index&&(index==depth||flags)){
  actctx_depth1411[row]=index-1;return 1;
 }
#ifdef ENGINE_M14
 f_RaiseException(index?0xc015000fu:0xc0150010u,0,0,0);
#endif
 last8(87);return 0;
}

static void MS f_ReleaseActCtx(HANDLE context){
 (void)context; /* The default context has process lifetime. */
}

static int MS f_QueryActCtxW(unsigned flags,HANDLE context,const void*sub,unsigned info,
                             void*out,size_t capacity,size_t*used){
 unsigned selection=flags&0x7fffffffu;
 unsigned error=87;
 size_t length=0;
 if((selection==0||selection==4||selection==8||selection==16)&&
    !(selection==4&&context)&&!sub&&(!capacity||out)&&
    (!used||!sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)used,sizeof(*used),2,0,0))){
  if(used)*used=0;
  error=pe8_empty_activation_context(context,selection);
  if(!error){
   switch(info){
    case 1:length=16;break;
    case 2:length=64;break;
    case 5:length=12;break;
    case 6:error=50;break; /* Compatibility elements require an activation-context provider. */
    default:error=87;break;
   }
   if(!error){
    if(capacity<length){if(used)*used=(info==2?0:length);error=122;}
    else if(sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,length,2,0,0))error=998;
    else{memset(out,0,length);if(used)*used=length;return 1;}
   }
  }
 }
 last8(error);return 0;
}
