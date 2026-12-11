/* Modern VirtIO GPU control queue for a secondary PCI display device. */
#include <engine/m3.h>
#include <engine/process.h>
#include <engine/ui/gpu1413.h>

enum { GPU1413_BRANCH=26,GPU1413_QUEUE=8,GPU1413_AVAIL=128,GPU1413_USED=512 };
typedef struct { uint64_t address; uint32_t length; uint16_t flags,next; } gpu1413_desc;
typedef struct { uint32_t type,flags; uint64_t fence; uint32_t context,padding; } gpu1413_header;
typedef struct { uint32_t offset,length,bar; } gpu1413_cap;
typedef struct {
    volatile uint8_t *common,*notify;
    uint64_t mapping,queue,packet,pixels[2],fence;
    uint16_t index;
    unsigned bdf,command,response_bytes;
    unsigned width[2],height[2],pixel_pages[2],resource[2];
} gpu1413_device;

_Static_assert(sizeof(gpu1413_desc)==16,"VirtIO split descriptor size");
_Static_assert(sizeof(gpu1413_header)==24,"VirtIO GPU header size");

static void gpu1413_pci_select(unsigned bdf,unsigned offset){
    uint32_t address=0x80000000u|(bdf<<8)|(offset&252);
    __asm__ volatile("outl %0,%1"::"a"(address),"Nd"((uint16_t)0xcf8));
}

static uint32_t gpu1413_pci(unsigned bdf,unsigned offset){
    uint32_t value;
    gpu1413_pci_select(bdf,offset);
    __asm__ volatile("inl %1,%0":"=a"(value):"Nd"((uint16_t)0xcfc));
    return value;
}

static void gpu1413_pci_command(unsigned bdf,uint16_t command){
    gpu1413_pci_select(bdf,4);
    __asm__ volatile("outw %0,%1"::"a"(command),"Nd"((uint16_t)0xcfc));
}

static void gpu1413_flush_mapping(void){
    uint64_t value;
    __asm__ volatile("mov %%cr3,%0; mov %0,%%cr3":"=r"(value)::"memory");
}

static unsigned gpu1413_wait_reset(volatile uint8_t *common){
    common[20]=0;
    uint64_t start=m3_clock_ticks();
    for(unsigned poll=0;poll<1000000;++poll){
        if(!common[20])return 1;
        if(m3_clock_ticks()-start>=50)break;
        __asm__ volatile("pause");
    }
    return 0;
}

static void gpu1413_release_pixels(gpu1413_device *gpu,unsigned slot){
    if(!gpu->pixels[slot])return;
    unsigned pages=gpu->pixel_pages[slot]?gpu->pixel_pages[slot]:1;
    for(unsigned i=0;i<pages;++i)page_free(gpu->pixels[slot]+(uint64_t)i*4096);
    gpu->pixels[slot]=0;
    gpu->pixel_pages[slot]=0;
}

static unsigned gpu1413_close(gpu1413_device *gpu){
    unsigned reset=!gpu->common||gpu1413_wait_reset(gpu->common);
    gpu1413_pci_command(gpu->bdf,(uint16_t)gpu->command);
    if(!reset){
        serial_text("M1413_GPU_DMA_QUARANTINED\n");
        return 0;
    }
    for(unsigned i=0;i<2;++i)gpu1413_release_pixels(gpu,i);
    if(gpu->packet)page_free(gpu->packet);
    if(gpu->queue)page_free(gpu->queue);
    if(gpu->mapping){
        ((uint64_t *)(uintptr_t)kernel_stack_branch())[GPU1413_BRANCH]=0;
        gpu1413_flush_mapping();
        page_free(gpu->mapping);
    }
    return 1;
}

static unsigned gpu1413_bind(gpu1413_device *gpu){
    const unsigned bdf=gpu->bdf;
    gpu1413_cap caps[3]={0};
    unsigned multiplier=0;
    if(!(gpu1413_pci(bdf,4)&(1u<<20)))return 0;
    unsigned next=gpu1413_pci(bdf,0x34)&252;
    for(unsigned visits=0;next>=0x40&&visits<48;++visits){
        unsigned word=gpu1413_pci(bdf,next),length=(word>>16)&255,type=word>>24;
        if((word&255)==9&&(type==1||type==2)){
            unsigned required=type==1?16:20;
            if(length<required||next>256-required||caps[type].length)return 0;
            caps[type]=(gpu1413_cap){gpu1413_pci(bdf,next+8),gpu1413_pci(bdf,next+12),
                                    gpu1413_pci(bdf,next+4)&255};
            if(type==2)multiplier=gpu1413_pci(bdf,next+16);
        }
        next=(word>>8)&252;
    }
    if(next||caps[1].length<56||caps[2].length<2||caps[1].bar>=6||
       caps[1].bar!=caps[2].bar)return 0;
    for(unsigned i=1;i<=2;++i)
        if(caps[i].offset>0x10000||caps[i].length>0x10000-caps[i].offset)return 0;
    unsigned bar=caps[1].bar,low=gpu1413_pci(bdf,16+bar*4);
    if(low&1)return 0;
    uint64_t physical=low&~15u;
    if((low&6)==4){
        if(bar==5)return 0;
        physical|=(uint64_t)gpu1413_pci(bdf,20+bar*4)<<32;
    }
    uint64_t *branch=(void *)(uintptr_t)kernel_stack_branch();
    if(physical<0x10000000||physical>UINT64_C(0x000ffffffff00000)||branch[GPU1413_BRANCH])return 0;
    gpu->mapping=page_alloc();
    if(!gpu->mapping)return 0;
    uint64_t *table=(void *)(uintptr_t)gpu->mapping;
    uint64_t aligned=physical&~UINT64_C(0x1fffff);
    table[0]=aligned|UINT64_C(0x800000000000009b);
    table[1]=(aligned+0x200000)|UINT64_C(0x800000000000009b);
    branch[GPU1413_BRANCH]=gpu->mapping|3;
    gpu1413_flush_mapping();
    volatile uint8_t *mapped=(void *)(uintptr_t)(UINT64_C(0xffff800000000000)+
                         GPU1413_BRANCH*UINT64_C(0x40000000)+(physical&0x1fffff));
    gpu1413_pci_command(bdf,(uint16_t)(gpu->command|0x402));
    volatile uint8_t *common=mapped+caps[1].offset;
    if(common[20]){
        serial_text("M1413_GPU_ALREADY_CONFIGURED status=");serial_hex(common[20]);serial_text("\n");
        return 0;
    }
    gpu->common=common;
    if(!gpu1413_wait_reset(common))return 0;
    common[20]=3;
    volatile uint32_t *config=(void *)common;
    config[0]=1;
    if(!(config[1]&1))return 0; /* VERSION_1 */
    config[0]=0;
    if(!(config[1]&1))return 0; /* VIRGL */
    config[2]=0;config[3]=1;
    config[2]=1;config[3]=1;
    common[20]=11;
    if(!(common[20]&8))return 0;
    volatile uint16_t *queue_config=(void *)(common+22);
    queue_config[0]=0;
    if(queue_config[1]<GPU1413_QUEUE||queue_config[3])return 0;
    uint64_t notification=(uint64_t)queue_config[4]*multiplier;
    if(notification>caps[2].length-2)return 0;
    gpu->notify=mapped+caps[2].offset+notification;
    gpu->queue=page_alloc();
    gpu->packet=page_alloc();
    if(!gpu->queue||!gpu->packet)return 0;
    memset((void *)(uintptr_t)gpu->queue,0,4096);
    queue_config[1]=GPU1413_QUEUE;
    queue_config[2]=UINT16_MAX;
    volatile uint64_t *rings=(void *)(common+32);
    rings[0]=gpu->queue;
    rings[1]=gpu->queue+GPU1413_AVAIL;
    rings[2]=gpu->queue+GPU1413_USED;
    gpu1413_pci_command(bdf,(uint16_t)(gpu->command|0x406));
    queue_config[3]=1;
    common[20]=15;
    return 1;
}

static unsigned gpu1413_submit(gpu1413_device *gpu,const void *request,unsigned bytes,
                               unsigned response,uint64_t fence){
    uint8_t *packet=(void *)(uintptr_t)gpu->packet;
    gpu1413_header *reply=(void *)(packet+2048);
    gpu->response_bytes=0;
    memcpy(packet,request,bytes);
    memset(reply,0,2048);
    gpu1413_header *header=(void *)packet;
    header->fence=fence;
    header->flags=fence?1:0;
    gpu1413_desc *descriptors=(void *)(uintptr_t)gpu->queue;
    descriptors[0]=(gpu1413_desc){gpu->packet,bytes,1,1};
    descriptors[1]=(gpu1413_desc){gpu->packet+2048,2048,2,0};
    volatile uint16_t *available=(void *)(uintptr_t)(gpu->queue+GPU1413_AVAIL);
    volatile uint16_t *used=(void *)(uintptr_t)(gpu->queue+GPU1413_USED);
    available[0]=1;
    available[2+(gpu->index%GPU1413_QUEUE)]=0;
    __asm__ volatile("mfence":::"memory");
    available[1]=gpu->index+1;
    __asm__ volatile("mfence":::"memory");
    *(volatile uint16_t *)gpu->notify=0;
    uint64_t start=m3_clock_ticks();
    for(unsigned poll=0;poll<10000000;++poll){
        if(used[1]!=gpu->index){
            __asm__ volatile("lfence":::"memory");
            volatile uint32_t *entry=(void *)(used+2+(gpu->index%GPU1413_QUEUE)*4);
            unsigned completed=(uint16_t)(used[1]-gpu->index)==1&&entry[0]==0&&
                entry[1]>=sizeof(*reply)&&entry[1]<=2048&&reply->type==response&&
                (!fence||(reply->flags&1&&reply->fence==fence));
            ++gpu->index;
            if(completed)gpu->response_bytes=entry[1];
            if(!completed){
                serial_text("M1413_GPU_RESPONSE request=");serial_hex(header->type);
                serial_text(" reply=");serial_hex(reply->type);serial_text("\n");
            }
            return completed;
        }
        if((gpu->common[20]&0xc0)||m3_clock_ticks()-start>=100)break;
        __asm__ volatile("pause");
    }
    serial_text("M1413_GPU_TIMEOUT request=");serial_hex(header->type);serial_text("\n");
    return 0;
}

static unsigned gpu1413_bind_target(gpu1413_device *gpu,unsigned context,unsigned resource,
                                    unsigned width,unsigned height,uint64_t pixels,unsigned pages){
    const struct { gpu1413_header h; uint32_t fields[12]; } texture={
        .h={.type=0x204,.context=context},
        .fields={resource,2,1,2,width,height,1,1,0,0,0,0}};
    const struct { gpu1413_header h; uint32_t id,pad; } attach={
        .h={.type=0x202,.context=context},.id=resource};
    const struct { gpu1413_header h; uint32_t id,count; uint64_t address; uint32_t size,pad; } backing={
        .h={.type=0x106},.id=resource,.count=1,.address=pixels,.size=pages*4096};
    const struct { gpu1413_header h; uint32_t bytes,pad,commands[10]; } surface={
        .h={.type=0x207,.context=context},.bytes=10*4,
        .commands={(5u<<16)|(8u<<8)|1u,resource,resource,1,0,0,(3u<<16)|5u,1,0,resource}};
    return gpu1413_submit(gpu,&texture,sizeof(texture),0x1100,0)&&
           gpu1413_submit(gpu,&attach,sizeof(attach),0x1100,0)&&
           gpu1413_submit(gpu,&backing,sizeof(backing),0x1100,0)&&
           gpu1413_submit(gpu,&surface,sizeof(surface),0x1100,0);
}

static unsigned gpu1413_create_surface(gpu1413_device *gpu,unsigned slot){
    unsigned id=slot+1;
    const struct { gpu1413_header h; uint32_t count,init; char name[64]; } context={
        .h={.type=0x200,.context=id},.count=7,.name="Engacer"};
    if(!gpu1413_submit(gpu,&context,sizeof(context),0x1100,0)||
       !gpu1413_bind_target(gpu,id,id,gpu->width[slot],gpu->height[slot],
                           gpu->pixels[slot],gpu->pixel_pages[slot]))return 0;
    gpu->resource[slot]=id;
    return 1;
}

static unsigned gpu1413_drop_target(gpu1413_device *gpu,unsigned context,unsigned resource){
    const struct { gpu1413_header h; uint32_t bytes,pad,commands[2]; } surface={
        .h={.type=0x207,.context=context},.bytes=8,.commands={(1u<<16)|(8u<<8)|3u,resource}};
    const struct { gpu1413_header h; uint32_t id,pad; } detach={
        .h={.type=0x203,.context=context},.id=resource};
    const struct { gpu1413_header h; uint32_t id,pad; } unref={
        .h={.type=0x102},.id=resource};
    return gpu1413_submit(gpu,&surface,sizeof(surface),0x1100,0)&&
           gpu1413_submit(gpu,&detach,sizeof(detach),0x1100,0)&&
           gpu1413_submit(gpu,&unref,sizeof(unref),0x1100,++gpu->fence);
}

/* Encode a normalized color component without disturbing the caller's FPU state. */
static uint32_t gpu1413_color(unsigned value){
    if(!value)return 0;
    unsigned exponent=127;
    while(value<255){value<<=1;--exponent;}
    return (exponent<<23)+((uint32_t)(((uint64_t)value<<23)+127)/255)-0x800000;
}

static unsigned gpu1413_clear(gpu1413_device *gpu,unsigned slot,uint32_t color){
    unsigned id=slot+1;
    const struct { gpu1413_header h; uint32_t bytes,pad,commands[9]; } clear={
        .h={.type=0x207,.context=id},.bytes=9*4,
        .commands={(8u<<16)|7u,4,gpu1413_color((color>>16)&255),
                   gpu1413_color((color>>8)&255),gpu1413_color(color&255),
                   gpu1413_color(color>>24),0,0,0}};
    return gpu1413_submit(gpu,&clear,32+sizeof(clear.commands),0x1100,++gpu->fence);
}

/* A 1x1 color texture and a nearest-neighbor blit work on hosts without
 * CLEAR_TEXTURE. The temporary resource never needs guest DMA backing. */
static unsigned gpu1413_fill_rect(gpu1413_device *gpu,unsigned slot,unsigned x,unsigned y,
                                  unsigned width,unsigned height,uint32_t color){
    enum { solid=5,bgra=1,write_inline=9,blit=16 };
    unsigned context=slot+1;
    const struct { gpu1413_header h; uint32_t fields[12]; } texture={
        .h={.type=0x204,.context=context},
        .fields={solid,2,bgra,2,1,1,1,1,0,0,0,0}};
    const struct { gpu1413_header h; uint32_t id,pad; } attach={
        .h={.type=0x202,.context=context},.id=solid};
    const struct { gpu1413_header h; uint32_t bytes,pad,commands[35]; } submit={
        .h={.type=0x207,.context=context},.bytes=35*4,
        .commands={
            (12u<<16)|write_inline,solid,0,0,4,4,0,0,0,1,1,1,color,
            (21u<<16)|blit,15,0,0,
            gpu->resource[slot],0,bgra,x,y,0,width,height,1,
            solid,0,bgra,0,0,0,1,1,1}};
    const struct { gpu1413_header h; uint32_t id,pad; } detach={
        .h={.type=0x203,.context=context},.id=solid};
    const struct { gpu1413_header h; uint32_t id,pad; } unref={
        .h={.type=0x102},.id=solid};
    return gpu1413_submit(gpu,&texture,sizeof(texture),0x1100,0)&&
           gpu1413_submit(gpu,&attach,sizeof(attach),0x1100,0)&&
           gpu1413_submit(gpu,&submit,32+sizeof(submit.commands),0x1100,++gpu->fence)&&
           gpu1413_submit(gpu,&detach,sizeof(detach),0x1100,0)&&
           gpu1413_submit(gpu,&unref,sizeof(unref),0x1100,++gpu->fence);
}

static unsigned gpu1413_transfer(gpu1413_device *gpu,unsigned slot){
    unsigned id=slot+1;
    const struct { gpu1413_header h; uint32_t box[6]; uint64_t offset; uint32_t id,level,stride,layer; } readback={
        .h={.type=0x206,.context=id},.box={0,0,0,gpu->width[slot],gpu->height[slot],1},
        .id=gpu->resource[slot],.stride=gpu->width[slot]*4,.layer=gpu->width[slot]*gpu->height[slot]*4};
    memset((void *)(uintptr_t)gpu->pixels[slot],0,gpu->pixel_pages[slot]*4096);
    return gpu1413_submit(gpu,&readback,sizeof(readback),0x1100,++gpu->fence);
}

static unsigned gpu1413_readback(gpu1413_device *gpu,unsigned slot,uint32_t color){
    if(!gpu1413_transfer(gpu,slot))return 0;
    const uint32_t *pixels=(void *)(uintptr_t)gpu->pixels[slot];
    for(unsigned i=0;i<16;++i)if(pixels[i]!=color){
        serial_text("M1413_GPU_PIXEL index=");serial_hex(i);
        serial_text(" value=");serial_hex(pixels[i]);serial_text("\n");
        return 0;
    }
    return 1;
}

static unsigned gpu1413_destroy_surface(gpu1413_device *gpu,unsigned slot){
    unsigned id=slot+1;
    const gpu1413_header destroy={.type=0x201,.context=id};
    const struct { gpu1413_header h; uint32_t id,pad; } unref={
        .h={.type=0x102},.id=gpu->resource[slot]};
    if(!gpu1413_submit(gpu,&destroy,sizeof(destroy),0x1100,0)||
       !gpu1413_submit(gpu,&unref,sizeof(unref),0x1100,++gpu->fence))return 0;
    gpu1413_release_pixels(gpu,slot);
    return 1;
}

static unsigned gpu1413_rect_probe(gpu1413_device *gpu){
    if(!gpu1413_fill_rect(gpu,0,1,2,2,1,0xff0000ffu)||!gpu1413_transfer(gpu,0))return 0;
    const uint32_t *pixels=(void *)(uintptr_t)gpu->pixels[0];
    for(unsigned i=0;i<16;++i){
        uint32_t expected=(i==9||i==10)?0xff0000ffu:0xffff0000u;
        if(pixels[i]!=expected){
            serial_text("M1413_GPU_RECT_MISMATCH index=");serial_hex(i);
            serial_text(" value=");serial_hex(pixels[i]);serial_text("\n");
            return 0;
        }
    }
    serial_text("M1413_GPU_RECT verified_pixels=16\n");
    return 1;
}

static unsigned gpu1413_render(gpu1413_device *gpu){
    for(unsigned i=0;i<2;++i){
        gpu->width[i]=gpu->height[i]=4;
        gpu->pixel_pages[i]=1;
        gpu->pixels[i]=page_alloc();
    }
    if(!gpu->pixels[0]||!gpu->pixels[1]||
       !gpu1413_create_surface(gpu,0)||!gpu1413_create_surface(gpu,1)||
       !gpu1413_clear(gpu,0,0xffff0000u)||!gpu1413_clear(gpu,1,0xff00ff00u)||
       !gpu1413_readback(gpu,0,0xffff0000u)||!gpu1413_readback(gpu,1,0xff00ff00u)||
       !gpu1413_rect_probe(gpu)||
       !gpu1413_destroy_surface(gpu,0)||!gpu1413_readback(gpu,1,0xff00ff00u)||
       !gpu1413_destroy_surface(gpu,1))return 0;
    serial_text("M1413_VIRGL_CONTEXTS contexts=2 verified_pixels=48 fences=10\n");
    return 1;
}

static unsigned gpu1413_compute_supported(gpu1413_device *gpu){
    enum { virgl2=2, capabilities_offset=392, compute_bit=1u<<7 };
    const struct { gpu1413_header h; uint32_t id,version; } request={
        .h={.type=0x109},.id=virgl2,.version=2};
    if(!gpu1413_submit(gpu,&request,sizeof(request),0x1103,0)||
       gpu->response_bytes<sizeof(gpu1413_header)+capabilities_offset+4)return 0;
    const uint8_t *reply=(const void *)(uintptr_t)(gpu->packet+2048);
    uint32_t features;
    memcpy(&features,reply+sizeof(gpu1413_header)+capabilities_offset,sizeof(features));
    serial_text("M1413_VIRGL_CAPS flags=");serial_hex(features);serial_text("\n");
    return (features&compute_bit)!=0;
}

static unsigned gpu1413_compute(gpu1413_device *gpu,unsigned seed){
    enum { context_id=1,buffer_id=1,shader_id=1,compute_stage=5,words=4,bytes=words*4 };
    // TGSI integer temporaries pass through GLSL float registers. Use normal
    // float bit patterns for output so ANGLE cannot flush them to zero.
    const uint32_t first_result=0x3f800000u+seed;
    char shader[]=
        "COMP\n"
        "PROPERTY CS_FIXED_BLOCK_WIDTH 4\n"
        "PROPERTY CS_FIXED_BLOCK_HEIGHT 1\n"
        "PROPERTY CS_FIXED_BLOCK_DEPTH 1\n"
        "DCL SV[0], THREAD_ID\n"
        "DCL BUFFER[0]\n"
        "DCL TEMP[0..1]\n"
        "IMM[0] UINT32 {0, 4, 1065353216, 0}\n"
        "UMUL TEMP[0].x, SV[0].xxxx, IMM[0].yyyy\n"
        "UADD TEMP[1].x, SV[0].xxxx, IMM[0].zzzz\n"
        "STORE BUFFER[0].x, TEMP[0].xxxx, TEMP[1].xxxx\n"
        "END\n";
    for(unsigned i=0;i+10<sizeof(shader);++i){
        if(memcmp(shader+i,"1065353216",10))continue;
        uint32_t digits=first_result;
        for(unsigned j=0;j<10;++j){shader[i+9-j]=(char)('0'+digits%10);digits/=10;}
        break;
    }
    enum { text_words=(sizeof(shader)+3)/4 };
    gpu->pixels[0]=page_alloc();
    if(!gpu->pixels[0])return 0;
    memset((void *)(uintptr_t)gpu->pixels[0],0,4096);
    const struct { gpu1413_header h; uint32_t count,init; char name[64]; } context={
        .h={.type=0x200,.context=context_id},.count=7,.name="Engacer"};
    const struct { gpu1413_header h; uint32_t fields[12]; } buffer={
        .h={.type=0x204,.context=context_id},
        .fields={buffer_id,0,64,1u<<14,bytes,1,1,1,0,0,0,0}};
    const struct { gpu1413_header h; uint32_t id,pad; } attach={
        .h={.type=0x202,.context=context_id},.id=buffer_id};
    const struct { gpu1413_header h; uint32_t id,count; uint64_t address; uint32_t size,pad; } backing={
        .h={.type=0x106},.id=buffer_id,.count=1,.address=gpu->pixels[0],.size=4096};
    struct { gpu1413_header h; uint32_t size,pad,header[6],text[text_words],commands[20]; } dispatch={
        .h={.type=0x207,.context=context_id},.size=(6+text_words+20)*4,
        .header={((5u+text_words)<<16)|(4u<<8)|1u,shader_id,compute_stage,sizeof(shader),256,0},
        .commands={
            (2u<<16)|31u,shader_id,compute_stage,
            (5u<<16)|34u,compute_stage,0,0,bytes,buffer_id,
            (8u<<16)|37u,words,1,1,1,1,1,0,0,
            (1u<<16)|36u,UINT32_MAX
        }};
    memcpy(dispatch.text,shader,sizeof(shader));
    struct { gpu1413_header h; uint32_t box[6]; uint64_t offset; uint32_t id,level,stride,layer; } transfer={
        .h={.type=0x205,.context=context_id},.box={0,0,0,bytes,1,1},
        .id=buffer_id,.stride=bytes,.layer=bytes};
    if(!gpu1413_submit(gpu,&context,sizeof(context),0x1100,0)||
       !gpu1413_submit(gpu,&buffer,sizeof(buffer),0x1100,0)||
       !gpu1413_submit(gpu,&attach,sizeof(attach),0x1100,0)||
       !gpu1413_submit(gpu,&backing,sizeof(backing),0x1100,0))return 0;
    gpu->resource[0]=buffer_id;
    uint32_t *results=(void *)(uintptr_t)gpu->pixels[0];
    for(unsigned i=0;i<words;++i)results[i]=0x12345670u+i;
    if(!gpu1413_submit(gpu,&transfer,sizeof(transfer),0x1100,++gpu->fence))return 0;
    memset(results,0,bytes);
    transfer.h.type=0x206;
    if(!gpu1413_submit(gpu,&transfer,sizeof(transfer),0x1100,++gpu->fence))return 0;
    for(unsigned i=0;i<words;++i)if(results[i]!=0x12345670u+i){
        serial_text("M1413_GPU_BUFFER_ROUNDTRIP_MISMATCH index=");serial_hex(i);
        serial_text(" value=");serial_hex(results[i]);serial_text("\n");
        return 0;
    }
    // A distinct guest value distinguishes failed DMA from unchanged GPU output.
    for(unsigned i=0;i<words;++i)results[i]=0xabcdef10u+i;
    if(!gpu1413_submit(gpu,&dispatch,32+dispatch.size,0x1100,++gpu->fence)||
       !gpu1413_submit(gpu,&transfer,sizeof(transfer),0x1100,++gpu->fence))return 0;
    unsigned matches=1;
    for(unsigned i=0;i<words;++i)if(results[i]!=first_result+i){
        serial_text("M1413_GPU_COMPUTE_MISMATCH index=");serial_hex(i);
        serial_text(" value=");serial_hex(results[i]);serial_text("\n");
        matches=0;
    }
    if(!matches)return 0;
    uint32_t observed[words];
    memcpy(observed,results,sizeof(observed));
    if(!gpu1413_destroy_surface(gpu,0))return 0;
    serial_text("M1413_VIRGL_COMPUTE seed=");serial_hex(seed);
    serial_text(" values=");
    for(unsigned i=0;i<words;++i){
        if(i)serial_text(",");
        serial_hex(observed[i]);
    }
    serial_text(" fences=");serial_hex(gpu->fence);serial_text("\n");
    return 1;
}

static unsigned gpu1413_find(gpu1413_device *gpu){
    if(((uint64_t *)(uintptr_t)kernel_stack_branch())[GPU1413_BRANCH])
        return 0;
    for(unsigned slot=0;slot<32;++slot){
        unsigned bdf=slot<<3;
        if(gpu1413_pci(bdf,0)!=0x10501af4u||(gpu1413_pci(bdf,8)>>16)!=0x0380)continue;
        *gpu=(gpu1413_device){.bdf=bdf,.command=gpu1413_pci(bdf,4)&65535};
        return 1;
    }
    return 0;
}

static gpu1413_device gpu1413_windows;
static struct { uint64_t owner,handle; } gpu1413_contexts[2];
static uint64_t gpu1413_handle=0x141300000LL;
static unsigned gpu1413_lock;

static unsigned gpu1413_try_lock(void){
    return !__atomic_exchange_n(&gpu1413_lock,1,__ATOMIC_ACQUIRE);
}

static void gpu1413_unlock(void){
    __atomic_store_n(&gpu1413_lock,0,__ATOMIC_RELEASE);
}

static unsigned gpu1413_close_device(void){
    unsigned reset=gpu1413_close(&gpu1413_windows);
    gpu1413_windows=(gpu1413_device){0};
    memset(gpu1413_contexts,0,sizeof(gpu1413_contexts));
    return reset;
}

int64_t gpu1413_open(uint64_t owner,unsigned width,unsigned height){
    if(!owner)return -5;
    if(!width&&!height)width=height=4;
    if(!width||!height||width>GPU1413_MAX_WIDTH||height>GPU1413_MAX_HEIGHT)return -87;
    unsigned pages=(width*height*4+4095)/4096;
    if(!gpu1413_try_lock())return -170;
    int64_t result=-170;
    unsigned slot=gpu1413_contexts[0].owner?1:0;
    if(!gpu1413_contexts[slot].owner&&gpu1413_handle<INT64_MAX){
        if(!gpu1413_windows.queue&&!gpu1413_find(&gpu1413_windows))result=-50;
        else if(!gpu1413_windows.queue&&!gpu1413_bind(&gpu1413_windows)){
            gpu1413_close_device();
            result=-1117;
        }else if(!(gpu1413_windows.pixels[slot]=pages_alloc_run(pages))){
            if(!gpu1413_contexts[0].owner&&!gpu1413_contexts[1].owner)gpu1413_close_device();
            result=-8;
        }else{
            gpu1413_windows.width[slot]=width;
            gpu1413_windows.height[slot]=height;
            gpu1413_windows.pixel_pages[slot]=pages;
            if(!gpu1413_create_surface(&gpu1413_windows,slot)){
                gpu1413_close_device();
                result=-1117;
            }else{
                gpu1413_contexts[slot].owner=owner;
                result=(int64_t)(gpu1413_contexts[slot].handle=++gpu1413_handle);
            }
        }
    }
    gpu1413_unlock();
    return result;
}

static int gpu1413_owned_slot(uint64_t owner,uint64_t handle){
    for(unsigned i=0;i<2;++i)
        if(owner&&handle&&gpu1413_contexts[i].owner==owner&&gpu1413_contexts[i].handle==handle)return (int)i;
    return -1;
}

int64_t gpu1413_resize_owned(uint64_t owner,uint64_t handle,unsigned width,unsigned height){
    if(!width||!height||width>GPU1413_MAX_WIDTH||height>GPU1413_MAX_HEIGHT)return -87;
    if(!gpu1413_try_lock())return -170;
    int slot=gpu1413_owned_slot(owner,handle);
    if(slot<0){gpu1413_unlock();return -6;}
    gpu1413_device *gpu=&gpu1413_windows;
    if(gpu->width[slot]==width&&gpu->height[slot]==height){gpu1413_unlock();return 0;}

    unsigned pages=(width*height*4+4095)/4096;
    uint64_t pixels=pages_alloc_run(pages);
    if(!pixels){gpu1413_unlock();return -8;}
    unsigned context=(unsigned)slot+1;
    unsigned previous=gpu->resource[slot],resource=previous==context?context+2:context;
    if(!gpu1413_bind_target(gpu,context,resource,width,height,pixels,pages)||
       !gpu1413_clear(gpu,(unsigned)slot,0)||
       !gpu1413_drop_target(gpu,context,previous)){
        if(gpu1413_close_device())
            for(unsigned i=0;i<pages;++i)page_free(pixels+(uint64_t)i*4096);
        gpu1413_unlock();
        return -1117;
    }
    gpu1413_release_pixels(gpu,(unsigned)slot);
    gpu->width[slot]=width;
    gpu->height[slot]=height;
    gpu->pixels[slot]=pixels;
    gpu->pixel_pages[slot]=pages;
    gpu->resource[slot]=resource;
    gpu1413_unlock();
    return 0;
}

int64_t gpu1413_clear_owned(uint64_t owner,uint64_t handle,uint32_t color){
    if(!gpu1413_try_lock())return -170;
    int slot=gpu1413_owned_slot(owner,handle);
    int64_t status=-6;
    if(slot>=0){
        status=0;
        if(!gpu1413_clear(&gpu1413_windows,(unsigned)slot,color)){
            gpu1413_close_device();
            status=-1117;
        }
    }
    gpu1413_unlock();
    return status;
}

int64_t gpu1413_rect_owned(uint64_t owner,uint64_t handle,const gpu1413_rect *rect){
    if(!gpu1413_try_lock())return -170;
    int slot=gpu1413_owned_slot(owner,handle);
    int64_t status=-6;
    if(slot>=0){
        gpu1413_device *gpu=&gpu1413_windows;
        unsigned width=gpu->width[slot],height=gpu->height[slot];
        if(rect->x>=width||rect->y>=height||!rect->width||!rect->height||
           rect->width>width-rect->x||rect->height>height-rect->y)status=-87;
        else if(gpu1413_fill_rect(gpu,(unsigned)slot,rect->x,rect->y,rect->width,rect->height,rect->bgra))
            status=0;
        else{
            gpu1413_close_device();
            status=-1117;
        }
    }
    gpu1413_unlock();
    return status;
}

int64_t gpu1413_read_owned(uint64_t owner,uint64_t handle,uint64_t target,
                           unsigned pixels,gpu1413_copy_out copy){
    if(!gpu1413_try_lock())return -170;
    int slot=gpu1413_owned_slot(owner,handle);
    int64_t status=-6;
    if(slot>=0){
        if(pixels!=gpu1413_windows.width[slot]*gpu1413_windows.height[slot])status=-87;
        else if(gpu1413_transfer(&gpu1413_windows,(unsigned)slot)){
            void *source=(void *)(uintptr_t)gpu1413_windows.pixels[slot];
            status=copy(target,source,pixels*4,1)?-998:0;
        }else{
            gpu1413_close_device();
            status=-1117;
        }
    }
    gpu1413_unlock();
    return status;
}

static int64_t gpu1413_close_slot(unsigned slot){
    unsigned destroyed=gpu1413_destroy_surface(&gpu1413_windows,slot);
    gpu1413_contexts[slot].owner=gpu1413_contexts[slot].handle=0;
    if(!destroyed||(!gpu1413_contexts[0].owner&&!gpu1413_contexts[1].owner))
        destroyed=gpu1413_close_device()&&destroyed;
    return destroyed?0:-1117;
}

int64_t gpu1413_close_owned(uint64_t owner,uint64_t handle){
    if(!gpu1413_try_lock())return -170;
    int slot=gpu1413_owned_slot(owner,handle);
    int64_t result=slot<0?-6:gpu1413_close_slot((unsigned)slot);
    gpu1413_unlock();
    return result;
}

void gpu1413_release(uint64_t owner){
    /* Only the Windows worker changes context ownership. With a live context,
       the terminal can hold the lock only long enough to reject its self-test. */
    if(!owner||(gpu1413_contexts[0].owner!=owner&&gpu1413_contexts[1].owner!=owner))return;
    while(!gpu1413_try_lock())__asm__ volatile("pause");
    for(unsigned slot=0;slot<2;++slot)
        if(gpu1413_contexts[slot].owner==owner)(void)gpu1413_close_slot(slot);
    gpu1413_unlock();
}

static const char *gpu1413_selftest(unsigned compute,unsigned seed){
    if(!gpu1413_try_lock())return "The GPU is in use.\n";
    if(gpu1413_windows.queue){
        gpu1413_unlock();
        return "The GPU is in use by a Windows process.\n";
    }
    gpu1413_device gpu;
    const char *message="No secondary VirtIO GPU was found.\n";
    if(gpu1413_find(&gpu)){
        unsigned bound=gpu1413_bind(&gpu),supported=bound&&(!compute||gpu1413_compute_supported(&gpu));
        unsigned passed=supported&&(compute?gpu1413_compute(&gpu,seed):gpu1413_render(&gpu));
        unsigned reset=gpu1413_close(&gpu);
        if(bound&&compute&&!supported&&reset)message="The VirGL device did not advertise compute shaders.\n";
        else if(passed&&reset)message=compute?"VirtIO GPU verified four compute results.\n":
                                              "VirtIO GPU verified both contexts and independent teardown.\n";
        else message="VirtIO GPU test failed. See the serial log.\n";
    }
    gpu1413_unlock();
    return message;
}
