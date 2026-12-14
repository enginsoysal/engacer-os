#include <engine/storage.h>
#include <engine/usb_descriptor.h>
#include <engine/windows/wdm1413.h>
#ifdef ENGINE_M14
#include <engine/install/m6.h>
#endif
#ifdef ENGINE_M10
#include <engine/hardware10.h>
#include <engine/hid10.h>
#ifdef ENGINE_M14
#include <engine/windows/raw_input1413.h>
#endif
#endif
typedef struct {volatile uint64_t parameter;volatile uint32_t status,control;} trb;
typedef struct {trb *base;unsigned index,cycle;} ring;
enum { USB_VENDOR_INTERFACE1413=5 };
typedef struct {unsigned slot,port,kind,endpoint,packet,interval,parent,hub_port,route,depth,speed,hub_ports,rejected_children,tt_slot,tt_port,protocol;uint64_t input,output,buffer;ring control,interrupt,bulk_out,uas_status;uint64_t data,sectors;unsigned out_endpoint,bytes,tag,dead,storage_index,generation,uas,status_endpoint,uas_command_complete,uas_abort_data_stopped;uint64_t reads,wait_halts;uint8_t last[8];
#ifdef ENGINE_M10
unsigned wheel10;
#ifdef ENGINE_M14
w8_usb_interface1413 identity;
w8_usb_descriptors1413 descriptors;
struct {
    uint64_t trb,deadline;
    unsigned endpoint,length,completion,remaining;
} vendor_transfer;
#endif
#ifdef ENGINE_M11
unsigned gui_used11;
#endif
#endif
wdm1413_remove_lock transfer_lifetime;
} device;
#define USB_MAX_DEVICES 8
static device devices[USB_MAX_DEVICES];static unsigned device_count,active,context_size,event_index,event_cycle=1,mouse_dirty,mouse_buttons;static int mouse_x=600,mouse_y=80;
static int mouse_limit_x=1200,mouse_limit_y=650;
#ifdef ENGINE_M13
static uint64_t mouse_received_us13,pointer_us13;
uint64_t input13_pointer_us(void){return pointer_us13;}
#endif
#ifdef ENGINE_M9
static unsigned mouse_width9=1215,mouse_height9=674;
#endif
#ifdef ENGINE_M6
static unsigned mouse_press_pending;
#ifndef ENGINE_M11
static unsigned mouse_press_x,mouse_press_y;
#endif
#ifdef ENGINE_M11
typedef struct {uint64_t ms;unsigned x,y,buttons,modifiers;} mouse_edge11;
static mouse_edge11 mouse_edges11[16];static unsigned mouse_head11,mouse_tail11,mouse_block11;static uint64_t mouse_overflows11,pointer_ms11;static unsigned pointer_modifiers11;
uint64_t input11_pointer_ms(void){return pointer_ms11;}
unsigned input11_pointer_modifiers(void){return pointer_modifiers11&15u;}
#ifdef ENGINE_M14
unsigned input14_pointer_snapshot(void){return pointer_modifiers11;}
#endif
static unsigned pointer_snapshot145(void){
#ifdef ENGINE_M14
 return input14_snapshot();
#else
 return input11_modifiers();
#endif
}
#endif
#endif
static uint64_t mouse_events,key_events,irq_count,dma_pages;
static volatile uint32_t *op,*runtime,*doorbell;static uint64_t *dcbaa;static trb *events;static ring commands;
static unsigned controller_selected,initialization_status=B_ABSENT;
static unsigned transfer_remaining,bulk_waiting,controller_bdf,port_count,primary_streams;static unsigned pending_ports,pending_hubs,rejected_ports;
static uint64_t uas_abort_wait;static unsigned uas_abort_done,uas_abort_remaining;
static uint64_t uas_status_wait,uas_data_wait;static unsigned uas_status_done,uas_data_done,uas_status_remaining,uas_data_remaining;
static uint64_t command_wait,transfer_wait,control_data_wait;static unsigned command_done,transfer_done,completion_slot,control_data_done;
static inline uint32_t pci(unsigned bdf,unsigned reg){uint32_t v;uint32_t a=0x80000000u|(bdf<<8)|(reg&252);__asm__ volatile("outl %0,%1"::"a"(a),"Nd"((uint16_t)0xcf8));__asm__ volatile("inl %1,%0":"=a"(v):"Nd"((uint16_t)0xcfc));return v;}
static void pci_set(unsigned bdf,unsigned reg,uint32_t v){uint32_t a=0x80000000u|(bdf<<8)|(reg&252);__asm__ volatile("outl %0,%1"::"a"(a),"Nd"((uint16_t)0xcf8));__asm__ volatile("outl %0,%1"::"a"(v),"Nd"((uint16_t)0xcfc));}
static uint64_t page(void){uint64_t p=page_alloc();if(p)++dma_pages;return p;}
static int wait_clear(volatile uint32_t *r,unsigned bits){uint64_t end=m3_clock_ticks()+100;unsigned spins=0;while(*r&bits){if(m3_clock_ticks()>end||++spins==10000000)return 0;__asm__ volatile("pause");}return 1;}
static int wait_set(volatile uint32_t *r,unsigned bits){uint64_t end=m3_clock_ticks()+100;unsigned spins=0;while((*r&bits)!=bits){if(m3_clock_ticks()>end||++spins==10000000)return 0;__asm__ volatile("pause");}return 1;}
static void write64(volatile uint32_t *r,uint64_t value){r[0]=(uint32_t)value;r[1]=(uint32_t)(value>>32);}
static int ring_init(ring *r){r->base=(trb*)(uintptr_t)page();r->cycle=1;return !!r->base;}
static uint64_t push(ring *r,uint64_t parameter,uint32_t status,uint32_t control){
    if(r->index==255){trb *link=&r->base[255];link->parameter=(uint64_t)(uintptr_t)r->base;link->status=0;__asm__ volatile("mfence":::"memory");link->control=(6u<<10)|2|r->cycle;r->index=0;r->cycle^=1;}
    trb *t=&r->base[r->index++];t->parameter=parameter;t->status=status;__asm__ volatile("mfence":::"memory");t->control=control|r->cycle;return (uint64_t)(uintptr_t)t;
}
static char key(unsigned code,unsigned shifted){
#ifdef ENGINE_M10
 if(code>=4&&code<=56)return (char)input10_hid(code,shifted);
#endif
    if(code>=4&&code<=29)return (char)((shifted?'A':'a')+code-4);
    if(code>=30&&code<=39)return (shifted?"!@#$%^&*()":"1234567890")[code-30];
#ifdef ENGINE_M7
    if(code==41)return 27;
    if(code==80)return (char)128;if(code==79)return (char)129;if(code==74)return (char)130;
    if(code==77)return (char)131;if(code==76)return (char)132;if(code==82)return (char)133;if(code==81)return (char)134;
#endif
    if(code==40)return 10;if(code==42)return 8;if(code==43)return 9;if(code==44)return ' ';
    if(code>=45&&code<=56)return (shifted?"_+{}|~:\"~<>?":"-=[]\\#;'`,./")[code-45];return 0;
}
static void submit_input(device *d){push(&d->interrupt,d->buffer+512,d->packet,(1u<<10)|(1u<<5)|(1u<<2));__asm__ volatile("mfence":::"memory");doorbell[d->slot]=d->endpoint;}
#ifdef ENGINE_M6
#ifdef ENGINE_M14
static unsigned pointer_speed = POINTER_NORMAL;
static unsigned previous_pointer_speed = POINTER_NORMAL;
static int pointer_fraction_x, pointer_fraction_y;

unsigned usb_pointer_speed(void){
    return __atomic_load_n(&pointer_speed,__ATOMIC_RELAXED);
}

void usb_pointer_set_speed(unsigned speed){
    if(speed>=POINTER_SLOW&&speed<=POINTER_FAST)
        __atomic_store_n(&pointer_speed,speed,__ATOMIC_RELAXED);
}

/* Retain half-pixel motion across reports, including one-count deltas. */
static int relative_axis(int delta,int *fraction,int position,int limit,unsigned speed){
    int64_t scaled=(int64_t)delta*speed+*fraction;
    int64_t step=scaled/2;
    *fraction=(int)(scaled%2);
    if(step<=-position&&scaled<0)*fraction=0;
    if(step>=limit-position&&scaled>0)*fraction=0;
    if(step<-position)return -position;
    if(step>limit-position)return limit-position;
    return (int)step;
}
#endif

static void pointer_report(int dx,int dy,unsigned buttons,unsigned relative){
    (void)relative;
#ifdef ENGINE_M13
    mouse_received_us13=m3_clock_microseconds();
    input13_pointer(dx,dy,buttons);
#endif
#ifdef ENGINE_M14
    unsigned speed=usb_pointer_speed();
    if(!relative||speed!=previous_pointer_speed){
        pointer_fraction_x=pointer_fraction_y=0;
        previous_pointer_speed=speed;
    }
    if(relative){
        dx=relative_axis(dx,&pointer_fraction_x,mouse_x,mouse_limit_x,speed);
        dy=relative_axis(dy,&pointer_fraction_y,mouse_y,mouse_limit_y,speed);
    }
#endif
    mouse_x+=dx;mouse_y+=dy;if(mouse_x<0)mouse_x=0;if(mouse_y<0)mouse_y=0;if(mouse_x>mouse_limit_x)mouse_x=mouse_limit_x;if(mouse_y>mouse_limit_y)mouse_y=mouse_limit_y;
    unsigned old_buttons=mouse_buttons;mouse_buttons=buttons&7;
#ifdef ENGINE_M11
    if(mouse_block11&&!mouse_buttons)mouse_block11=0;
    if(mouse_buttons!=old_buttons&&!mouse_block11){unsigned next=(mouse_head11+1)&15,reported=mouse_buttons;
        if(next==mouse_tail11){mouse_head11=mouse_tail11=0;mouse_block11=mouse_buttons!=0;reported=0;++mouse_overflows11;input_feed(141);}
        mouse_edges11[mouse_head11]=(mouse_edge11){m3_clock_ticks()*10,(unsigned)mouse_x,(unsigned)mouse_y,reported,pointer_snapshot145()};mouse_head11=(mouse_head11+1)&15;mouse_press_pending=1;}
#else
    if((mouse_buttons&1)&&!(old_buttons&1)&&!mouse_press_pending){mouse_press_x=(unsigned)mouse_x;mouse_press_y=(unsigned)mouse_y;mouse_press_pending=1;}
#endif
    ++mouse_events;__atomic_store_n(&mouse_dirty,1,__ATOMIC_RELEASE);
}
void m6_pointer_report(int dx,int dy,unsigned buttons){
    pointer_report(dx,dy,buttons,1);
}
#ifdef ENGINE_M9
void m9_pointer_absolute(unsigned x,unsigned y,unsigned buttons){
 int target_x=(int)((uint64_t)x*(mouse_width9-1)/65535),target_y=(int)((uint64_t)y*(mouse_height9-1)/65535);
 pointer_report(target_x-mouse_x,target_y-mouse_y,buttons,0);
}
#endif
#endif
#ifdef ENGINE_M13
static void usb_keyboard_activity21(unsigned changed){unsigned held=0;for(unsigned i=0;i<device_count;++i){device*d=&devices[i];if(!d->slot||d->dead||d->kind!=1)continue;for(unsigned b=0;b<8;++b)held+=!!(d->last[0]&(1u<<b));for(unsigned k=2;k<8;++k)held+=d->last[k]>3;}input13_usb_keyboard(changed,held);}
#endif
static void input_complete(device *d,unsigned bytes){
    uint8_t *data=(uint8_t*)(uintptr_t)(d->buffer+512);if(d->kind==9){for(unsigned i=0;i<bytes;++i)if(data[i]){__atomic_fetch_or(&pending_hubs,1u<<(unsigned)(d-devices),__ATOMIC_RELEASE);break;}return;}
    if(d->kind==1&&bytes>=8){
#ifdef ENGINE_M14
        for(unsigned n=0;n<6;++n){
            unsigned old=d->last[n+2],now=data[n+2],had=0,has=0;
            for(unsigned i=2;i<8;++i){had|=d->last[i]==now;has|=data[i]==old;}
            if(old>3&&!has)w8_raw_keyboard1413((unsigned)(d-devices),d->generation,old,1);
            if(now>3&&!had)w8_raw_keyboard1413((unsigned)(d-devices),d->generation,now,0);
        }
#endif
#ifdef ENGINE_M13
unsigned changed21=memcmp(d->last,data,8)!=0;
#endif
#ifdef ENGINE_M11
input11_usb_modifiers(data[0]);
if((data[0]&0x88)&&!(d->last[0]&0x88))d->gui_used11=0;
if(!(data[0]&0x88)&&(d->last[0]&0x88)&&!d->gui_used11){input_feed(137);++key_events;}
if(!(data[0]&0x44)&&(d->last[0]&0x44)){input_feed(142);++key_events;}
#endif
for(unsigned i=2;i<8;++i)if(data[i]>3){unsigned old=0;for(unsigned j=2;j<8;++j)old|=d->last[j]==data[i];if(!old){
#ifdef ENGINE_M10
if(data[i]==57){input10_toggle_caps();continue;}
#endif
char c=key(data[i],data[0]&0x22);
#ifdef ENGINE_M14
unsigned character146=(uint8_t)c>=32&&(uint8_t)c<=126?(uint8_t)c:0;
#endif
#ifdef ENGINE_M7
#ifdef ENGINE_M10
if(data[0]&0x11){if(c>='a'&&c<='z')c=(char)(c-'a'+1);else if(c>='A'&&c<='Z')c=(char)(c-'A'+1);}
#else
if((data[0]&0x11)&&data[i]>=4&&data[i]<=29)c=(char)(data[i]-3);
#endif
if(data[i]==43)c=(char)((data[0]&0x44)?135:(data[0]&0x22)?136:9);
if(data[i]==67)c=(char)137;
#ifdef ENGINE_M11
if(data[0]&0x88){d->gui_used11=1;c=(char)(data[i]==80?146:data[i]==79?147:data[i]==82?148:data[i]==81?149:data[i]==8?150:
#ifdef ENGINE_M12
 data[i]==4?151:
#endif
 0);}
else if((data[0]&0x44)&&data[i]==43)c=(char)((data[0]&0x22)?143:135);
else if((data[0]&0x44)&&data[i]==61)c=(char)144;
else if((data[0]&0x44)&&data[i]==44)c=(char)145;
if(data[i]==41&&(data[0]&0x11))c=(char)137;
if(data[i]==59)c=(char)139;
#ifdef ENGINE_M12
if(data[i]==58)c=(char)153;if(data[i]==63)c=(char)152;
#endif
if(data[i]==67&&(data[0]&0x22))c=(char)140;
if(data[i]==101)c=(char)140;
#endif
#endif
if(c){
#ifdef ENGINE_M14
input_feed_key146((uint8_t)c,character146);
#else
input_feed((uint8_t)c);
#endif
++key_events;}}}memcpy(d->last,data,8);
#ifdef ENGINE_M13
usb_keyboard_activity21(changed21);
#endif
}
    if(d->kind==2&&bytes>=3){
#ifdef ENGINE_M14
        int wheel=d->wheel10&&bytes>=4?(int8_t)data[3]:0;
        w8_raw_mouse1413((unsigned)(d-devices),d->generation,(int8_t)data[1],(int8_t)data[2],
                         d->last[0]&7,data[0]&7,wheel);
        d->last[0]=data[0];
#endif
#ifdef ENGINE_M10
        if(d->wheel10&&bytes>=4&&(int8_t)data[3])input10_wheel((int8_t)data[3]);
#endif
#ifdef ENGINE_M6
        m6_pointer_report((int8_t)data[1],(int8_t)data[2],data[0]&7);
#else
        mouse_x+=(int8_t)data[1];mouse_y+=(int8_t)data[2];if(mouse_x<0)mouse_x=0;if(mouse_y<0)mouse_y=0;if(mouse_x>mouse_limit_x)mouse_x=mouse_limit_x;if(mouse_y>mouse_limit_y)mouse_y=mouse_limit_y;mouse_buttons=data[0]&7;++mouse_events;__atomic_store_n(&mouse_dirty,1,__ATOMIC_RELEASE);
#endif
    }
}
static void consume(void){
    for(unsigned bounded=0;bounded<256;++bounded){trb *e=&events[event_index];uint32_t ctrl=e->control;if((ctrl&1)!=event_cycle)break;__asm__ volatile("lfence":::"memory");uint64_t p=e->parameter;unsigned status=e->status,kind=(ctrl>>10)&63,cc=status>>24,slot=ctrl>>24;
        if(kind==33&&p==command_wait){command_done=cc;completion_slot=slot;}
        if(kind==32){if(uas_abort_wait&&p==uas_abort_wait){uas_abort_done=cc;uas_abort_remaining=status&0xffffff;}else if(uas_status_wait&&p==uas_status_wait){uas_status_done=cc;uas_status_remaining=status&0xffffff;}else if(uas_data_wait&&p==uas_data_wait){uas_data_done=cc;uas_data_remaining=status&0xffffff;}else if(control_data_wait&&p==control_data_wait){control_data_done=cc;}else if(transfer_wait&&p==transfer_wait){transfer_done=cc;transfer_remaining=status&0xffffff;}else for(unsigned i=0;i<device_count;++i){device *d=&devices[i];
#if defined(ENGINE_M10) && defined(ENGINE_M14)
            if(d->vendor_transfer.trb&&p==d->vendor_transfer.trb&&d->slot==slot&&
               ((ctrl>>16)&31)==d->vendor_transfer.endpoint){
                d->vendor_transfer.completion=cc;
                d->vendor_transfer.remaining=status&0xffffff;
                break;
            }
#endif
            if(!d->dead&&(d->kind==1||d->kind==2||d->kind==9)&&d->slot==slot&&((ctrl>>16)&31)==d->endpoint){if((cc==1||cc==13)&&(status&0xffffff)<=d->packet){input_complete(d,d->packet-(status&0xffffff));submit_input(d);}else{serial_text("M4_USB_ENDPOINT_ERROR\n");}break;}}}
        if(kind==34){unsigned n=(unsigned)(p>>24)&255;if(n&&n<=port_count&&n<=32){__atomic_fetch_or(&pending_ports,1u<<(n-1),__ATOMIC_RELEASE);volatile uint32_t *port=op+0x100+(n-1)*4;unsigned state=*port;if(state&(1u<<17))rejected_ports&=~(1u<<(n-1));*port=(state&0x200)|(state&0xfe0000);}}
        if(++event_index==256){event_index=0;event_cycle^=1;}
    }
    write64(runtime+14,(uint64_t)(uintptr_t)&events[event_index]|8);runtime[8]=3;op[1]=8;
}
static unsigned command_ex(uint64_t pointer,uint32_t status,uint32_t flags){command_done=0;command_wait=push(&commands,pointer,status,flags);__asm__ volatile("mfence":::"memory");doorbell[0]=0;uint64_t end=m3_clock_ticks()+100;unsigned spins=0;while(!command_done){consume();if(m3_clock_ticks()>end||++spins==10000000)return 0;__asm__ volatile("pause");}return command_done==1;}
static unsigned command(uint64_t pointer,uint32_t flags){return command_ex(pointer,0,flags);}
static unsigned control(device *d,unsigned type,unsigned request,unsigned value,unsigned index,unsigned size){
    if((type&128)&&size)memset((void*)(uintptr_t)d->buffer,0,size);
    uint64_t setup=(uint64_t)type|((uint64_t)request<<8)|((uint64_t)value<<16)|((uint64_t)index<<32)|((uint64_t)size<<48);
    push(&d->control,setup,8,(2u<<10)|(1u<<6)|((size?(type&128?3u:2u):0u)<<16));
    control_data_done=0;
    control_data_wait=size?push(&d->control,d->buffer,size,(3u<<10)|((type&128)?(1u<<16)|(1u<<2):0)):0;
    transfer_done=0;transfer_remaining=0;
    transfer_wait=push(&d->control,0,0,(4u<<10)|(1u<<5)|((!size||!(type&128))?1u<<16:0));
    __asm__ volatile("mfence":::"memory");doorbell[d->slot]=1;
    uint64_t end=m3_clock_ticks()+100;
    unsigned spins=0;
    while(!transfer_done){
        consume();
        if((control_data_done&&control_data_done!=1&&control_data_done!=13)||
           m3_clock_ticks()>end||++spins==10000000)break;
        __asm__ volatile("pause");
    }
    control_data_wait=0;transfer_wait=0;
    return transfer_done==1&&!transfer_remaining&&(!control_data_done||control_data_done==1);
}
#if defined(ENGINE_M10) && defined(ENGINE_M14)
/* Recognize the bounded single-interface vendor profile independently of VID/PID.
 * The native controller keeps endpoint zero; no foreign data endpoint is armed here. */
typedef struct {unsigned number,in,out,in_packet,out_packet,bulk_count;} vendor_interface;
static unsigned vendor_interface1413(const uint8_t *data,unsigned total,vendor_interface *interface){
    if(data[4]!=1)return 0;
    unsigned seen=0,endpoints=0,expected=0,addresses=0;
    for(unsigned off=9;off<total;){
        unsigned len=usb_descriptor_length(data+off,total-off);
        if(!len)return 0;
        const uint8_t *descriptor=data+off;
        if(descriptor[1]==4){
            if(seen||len<9||descriptor[3]||descriptor[5]!=0xff)return 0;
            seen=1;
            interface->number=descriptor[2];
            expected=descriptor[4];
        }else if(descriptor[1]==5){
            if(!seen||len<7)return 0;
            unsigned address=descriptor[2],number=address&15,type=descriptor[3]&3;
            if(!number||(address&0x70)||(type!=2&&type!=3))return 0;
            unsigned bit=1u<<(2*number+(address>>7));
            if(addresses&bit)return 0;
            addresses|=bit;
            if(type==2){
                ++interface->bulk_count;
                unsigned packet=descriptor[4]|((unsigned)descriptor[5]<<8);
                if(address&128){
                    interface->in=number;interface->in_packet=packet;
                }else{
                    interface->out=number;interface->out_packet=packet;
                }
            }
            ++endpoints;
        }
        off+=len;
    }
    return seen&&endpoints==expected;
}

static void usb_serial1413(device *d,unsigned index){
    if(!index||!control(d,128,6,0x300,0,4))return;
    const uint8_t *descriptor=(const uint8_t *)(uintptr_t)d->buffer;
    if(descriptor[0]<4||(descriptor[0]&1)||descriptor[1]!=3)return;
    unsigned language=descriptor[2]|((unsigned)descriptor[3]<<8);
    if(!language||!control(d,128,6,0x300|index,language,2))return;
    unsigned bytes=descriptor[0];
    if(bytes<4||(bytes&1)||descriptor[1]!=3||bytes>2+2*W8_USB_SERIAL_MAX1413||
       !control(d,128,6,0x300|index,language,bytes)||
       descriptor[0]!=bytes||descriptor[1]!=3)return;
    unsigned units=(bytes-2)/2;
    for(unsigned i=0;i<units;++i)
        if(!descriptor[2+2*i]&&!descriptor[3+2*i])return;
    for(unsigned i=0;i<units;++i)
        d->identity.serial[i]=descriptor[2+2*i]|((unsigned)descriptor[3+2*i]<<8);
    d->identity.serial_units=(uint8_t)units;
}
#endif
static uint32_t *context(uint64_t address,unsigned n){return (uint32_t*)(uintptr_t)(address+(uint64_t)n*context_size);}
static unsigned bulk_pair_configure(device*,unsigned,unsigned,unsigned,unsigned);
static unsigned mass_probe(unsigned);
static unsigned uas_configure(device*,const unsigned*,const unsigned*,const unsigned*);
static unsigned uas_scsi(device*,const uint8_t*,unsigned,unsigned);
static void release_device(unsigned);
static unsigned hub_prepare(device*);
static unsigned hub_scan(unsigned);
static unsigned enumerate_path(unsigned port_number,unsigned index,unsigned parent,unsigned hub_port,unsigned child_speed){
    device *d=&devices[index];d->storage_index=STORAGE_MAX;unsigned speed=child_speed;d->parent=parent;d->hub_port=hub_port;
    if(parent==USB_MAX_DEVICES){volatile uint32_t *port=op+0x100+port_number*4;unsigned state=*port;speed=(state>>10)&15;if(!(state&1))return 0;*port=(state&0x200)|16|(0x7fu<<17);if(!wait_clear(port,16)||!(*port&2))return 0;}
    else{device *hub=&devices[parent];if(hub->depth>=5||!hub_port||hub_port>15)return 0;d->route=hub->route|(hub_port<<(hub->depth*4));d->depth=hub->depth+1;if(speed<=2){if(hub->speed==3){d->tt_slot=hub->slot;d->tt_port=hub_port;}else{d->tt_slot=hub->tt_slot;d->tt_port=hub->tt_port;}}}d->speed=speed;
    if(!command(0,9u<<10))return 0;
    wdm1413_remove_init(&d->transfer_lifetime);
    d->slot=completion_slot;if(index>=device_count)device_count=index+1;d->port=port_number+1;d->input=page();d->output=page();d->buffer=page();if(!d->input||!d->output||!d->buffer||!ring_init(&d->control)||!ring_init(&d->interrupt))return 0;
    dcbaa[d->slot]=d->output;uint32_t *input=context(d->input,0),*slot=context(d->input,1),*ep=context(d->input,2);input[1]=3;slot[0]=d->route|(speed<<20)|(1u<<27);slot[1]=(port_number+1)<<16;slot[2]=d->tt_slot|(d->tt_port<<8);
    unsigned packet=speed==3?64:speed>=4?512:8;ep[1]=(packet<<16)|(4u<<3)|(3u<<1);ep[2]=(uint32_t)(uintptr_t)d->control.base|1;ep[4]=8;
    if(!command(d->input,(11u<<10)|(d->slot<<24)))return 0;
    if(!control(d,128,6,0x100,0,18))return 0;
    uint8_t *data=(uint8_t*)(uintptr_t)d->buffer;
    if(data[0]!=18||data[1]!=1)return 0;
#if defined(ENGINE_M10) && defined(ENGINE_M14)
    memcpy(d->descriptors.device,data,sizeof(d->descriptors.device));
    d->identity.vendor=data[8]|((unsigned)data[9]<<8);
    d->identity.product=data[10]|((unsigned)data[11]<<8);
    d->identity.revision=data[12]|((unsigned)data[13]<<8);
    unsigned serial_index=data[16];
#endif
    d->protocol=data[6];unsigned actual=data[7];if(speed>=4){if(actual!=9)return 0;actual=512;}else if((speed==2&&actual!=8)||(speed==3&&actual!=64)||(speed==1&&actual!=8&&actual!=16&&actual!=32&&actual!=64))return 0;
    if(actual!=packet){input[1]=2;ep[1]=(actual<<16)|(4u<<3)|(3u<<1);if(!command(d->input,(13u<<10)|(d->slot<<24)))return 0;}
    if(!control(d,128,6,0x200,0,9))return 0;unsigned total=(unsigned)data[2]|((unsigned)data[3]<<8),configuration=data[5];if(total<9||total>256||!control(d,128,6,0x200,0,total))return 0;
#if defined(ENGINE_M10) && defined(ENGINE_M14)
    if(data[0]!=9||data[1]!=2||!data[4])return 0;
    d->identity.interface_count=data[4];
    vendor_interface vendor={0};
    if(vendor_interface1413(data,total,&vendor)){
        if(data[2]+((unsigned)data[3]<<8)!=total||data[5]!=configuration)return 0;
        d->descriptors.configuration_length=(uint16_t)total;
        memcpy(d->descriptors.configuration,data,total);
        if(!configuration||!control(d,0,9,configuration,0,0)||
           !control(d,0x80,8,0,0,1)||data[0]!=configuration)return 0;
        d->identity.interface_number=(uint8_t)vendor.number;
        /* USB 2.0 bulk packet sizes. Other profiles retain only endpoint zero. */
        if(vendor.bulk_count==2&&vendor.in&&vendor.out&&(speed==1||speed==3)&&
           (speed==3?(vendor.in_packet==512&&vendor.out_packet==512):
            ((vendor.in_packet==8||vendor.in_packet==16||vendor.in_packet==32||vendor.in_packet==64)&&
             (vendor.out_packet==8||vendor.out_packet==16||vendor.out_packet==32||vendor.out_packet==64)))&&
           !bulk_pair_configure(d,vendor.in,vendor.out,vendor.in_packet,vendor.out_packet))return 0;
        usb_serial1413(d,serial_index);
        d->kind=USB_VENDOR_INTERFACE1413;
        serial_text("M1413_USB_VENDOR_CONFIGURED vid=");serial_hex(d->identity.vendor);
        serial_text(" pid=");serial_hex(d->identity.product);
        serial_text(" configuration=");serial_hex(configuration);serial_text("\n");
        return 1;
    }
#endif
    unsigned interface=0,alternate=0,kind=0,endpoint=0,maxpacket=0,interval=0,out_endpoint=0,out_packet=0,uas_address[5]={0},uas_packet[5]={0},uas_stream[5]={0},last_address=0,last_packet=0,last_streams=0;
#ifdef ENGINE_M10
 unsigned report_length10=0;
#endif
    for(unsigned off=0;off<total;){unsigned len=usb_descriptor_length(data+off,total-off);if(!len)return 0;unsigned type=data[off+1];if(type==4&&len>=9){interface=data[off+2];alternate=data[off+3];kind=data[off+5]==3&&data[off+6]==1?data[off+7]:data[off+5]==8&&data[off+6]==6&&data[off+7]==80?3:data[off+5]==8&&data[off+6]==6&&data[off+7]==98?4:data[off+5]==9?9:0;}
#ifdef ENGINE_M10
        if((kind==1||kind==2)&&type==0x21&&len>=9&&data[off+6]==0x22)report_length10=(unsigned)data[off+7]|((unsigned)data[off+8]<<8);
#endif
        if(kind==4&&type==5&&len>=7){if((data[off+3]&3)!=2)return 0;last_address=data[off+2];last_packet=(unsigned)data[off+4]|((unsigned)data[off+5]<<8);last_streams=0;}
        if(kind==4&&type==0x30&&len>=6){last_streams=data[off+3]&31;for(unsigned i=1;i<=4;++i)if(uas_address[i]==last_address)uas_stream[i]=last_streams;}
        if(kind==4&&type==0x24&&len>=4){unsigned pipe=data[off+2];if(!pipe||pipe>4||uas_address[pipe]||!last_address||!last_packet)return 0;uas_address[pipe]=last_address;uas_packet[pipe]=last_packet;uas_stream[pipe]=last_streams;}
        if(type==5&&len>=7&&kind==3&&(data[off+3]&3)==2){unsigned address=data[off+2],packet=(unsigned)data[off+4]|((unsigned)data[off+5]<<8);if(address&128){endpoint=address&15;maxpacket=packet;}else{out_endpoint=address&15;out_packet=packet;}}
        if(type==5&&len>=7&&(kind==1||kind==2||kind==9)&&(data[off+2]&128)&&(data[off+3]&3)==3){endpoint=data[off+2]&15;maxpacket=(unsigned)data[off+4]|((unsigned)data[off+5]<<8);interval=data[off+6];break;}off+=len;}
#if defined(ENGINE_M10) && defined(ENGINE_M14)
    d->identity.interface_number=(uint8_t)interface;
#endif
    if(kind==4){d->kind=3;d->uas=1;if(!control(d,0,9,configuration,0,0)||(alternate&&!control(d,1,11,alternate,interface,0))||!uas_configure(d,uas_address,uas_packet,uas_stream))return 0;serial_text("M45_USB_UAS_ONLINE speed=");serial_hex(d->speed);serial_text(" streams=");serial_hex(d->speed==4);serial_text("\n");return 1;}
    if(kind==3){if(!endpoint||!out_endpoint||!maxpacket||!out_packet||maxpacket>1024||out_packet>1024||!speed||speed==2||speed>4||(speed==1&&(maxpacket>64||out_packet>64))||(speed==3&&(maxpacket>512||out_packet>512)))return 0;d->kind=3;if(!control(d,0,9,configuration,0,0)||!bulk_pair_configure(d,endpoint,out_endpoint,maxpacket,out_packet))return 0;if(index>=device_count)device_count=index+1;return 1;}
    if((kind!=1&&kind!=2&&kind!=9)||!endpoint||!maxpacket||maxpacket>64||!interval||(speed>=3&&interval>16))return 0;d->kind=kind;d->endpoint=endpoint*2+1;d->packet=maxpacket;d->interval=interval;
    if(!control(d,0,9,configuration,0,0)||((kind==1||kind==2)&&!control(d,0x21,11,0,interface,0)))return 0;
#ifdef ENGINE_M10
    if((kind==1||kind==2)&&report_length10&&report_length10<=256&&
       control(d,0x81,6,0x2200,interface,report_length10)){
        const uint8_t *report=(void *)(uintptr_t)d->buffer;
        hid1413_caps caps;
        if(hid1413_report_caps(report,report_length10,&caps)){
            serial_text("M1413_USB_HID_REPORT usage_page=");serial_hex(caps.usage_page);
            serial_text(" usage=");serial_hex(caps.usage);
            serial_text(" input=");serial_hex(caps.input_bytes);
            serial_text(" output=");serial_hex(caps.output_bytes);serial_text("\n");
        }
        if(kind==2&&maxpacket>=4&&hid10_boot_wheel(report,report_length10)&&
           control(d,0x21,11,1,interface,0)){
            d->wheel10=1;
            serial_text("M10_USB_WHEEL_DESCRIPTOR_VERIFIED\n");
        }
    }
#endif
    /* SET_IDLE is optional for boot mice; interrupt completion still reports changes. */
    if(d->kind==1&&!control(d,0x21,10,0,interface,0))return 0;
#if defined(ENGINE_M10) && defined(ENGINE_M14)
    if(kind==1||kind==2)usb_serial1413(d,serial_index);
#endif
    memset((void*)(uintptr_t)d->input,0,4096);input=context(d->input,0);slot=context(d->input,1);memcpy(slot,(void*)(uintptr_t)d->output,context_size);slot[0]=(slot[0]&~(31u<<27))|(d->endpoint<<27);input[1]=1|(1u<<d->endpoint);
    ep=context(d->input,d->endpoint+1);unsigned exponent=0;if(speed<=2){unsigned n=interval;while(n>1){++exponent;n>>=1;}exponent+=3;}else exponent=interval-1;
    ep[0]=exponent<<16;ep[1]=(maxpacket<<16)|(7u<<3)|(3u<<1);ep[2]=(uint32_t)(uintptr_t)d->interrupt.base|1;ep[4]=(maxpacket<<16)|maxpacket;
    if(!command(d->input,(12u<<10)|(d->slot<<24)))return 0;if(index>=device_count)device_count=index+1;if(kind==9){if(!hub_prepare(d))return 0;serial_text("M45_USB_HUB_ONLINE\n");}else serial_text(kind==1?"M4_USB_KEYBOARD_ONLINE\n":"M4_USB_MOUSE_ONLINE\n");return 1;
}
static unsigned enumerate(unsigned root,unsigned index){return enumerate_path(root,index,USB_MAX_DEVICES,0,0);}
static unsigned usb_start(void){
    unsigned bdf=0;uint64_t base=0;for(unsigned b=0;b<256&&!base;++b)for(unsigned d=0;d<32&&!base;++d){unsigned first=(b<<8)|(d<<3);if((pci(first,0)&65535)==65535)continue;unsigned count=(pci(first,12)&0x800000)?8:1;for(unsigned f=0;f<count;++f)if((pci(first|f,8)>>8)==0x0c0330){bdf=first|f;uint32_t bar=pci(bdf,16);if((bar&1))continue;base=bar&~15u;if((bar&6)==4)base|=(uint64_t)pci(bdf,20)<<32;break;}}
    controller_bdf=bdf;controller_selected=!!base;serial_text("M4_XHCI_BAR=");serial_hex(base);serial_text("\n");if(base<0x10000000||base>UINT64_C(0x000ffffffff00000))return B_UNSUPPORTED;
    uint64_t mapping=page();if(!mapping)return B_IO;uint64_t aligned=base&~UINT64_C(0x1fffff);((uint64_t*)(uintptr_t)mapping)[0]=aligned|UINT64_C(0x800000000000009b);((uint64_t*)(uintptr_t)mapping)[1]=(aligned+0x200000)|UINT64_C(0x800000000000009b);
    ((uint64_t*)(uintptr_t)kernel_stack_branch())[1]=mapping|3;base=UINT64_C(0xffff800040000000)+(base&0x1fffff);
    uint64_t cr3;__asm__ volatile("movq %%cr3,%0;movq %0,%%cr3":"=r"(cr3)::"memory");pci_set(bdf,4,(pci(bdf,4)&65535)|6);
    volatile uint32_t *cap=(volatile uint32_t*)(uintptr_t)base;op=(volatile uint32_t*)(uintptr_t)(base+(cap[0]&255));runtime=(volatile uint32_t*)(uintptr_t)(base+(cap[6]&~31u));doorbell=(volatile uint32_t*)(uintptr_t)(base+(cap[5]&~3u));context_size=(cap[4]&4)?64:32;primary_streams=(cap[4]>>12)&15;
    unsigned ext=(cap[4]>>16)*4;for(unsigned n=0;ext&&n<64;++n){if(ext>0xfff0)return B_UNSUPPORTED;volatile uint32_t *x=(volatile uint32_t*)(uintptr_t)(base+ext);unsigned header=*x;if((header&255)==1){*x=header|(1u<<24);if(!wait_clear(x,1u<<16))return B_TIMEOUT;x[1]=0;}
        unsigned next=(header>>8)&255;if(!next)break;ext+=next*4;}
    op[0]&=~1u;if(!wait_set(op+1,1))return B_TIMEOUT;op[0]=2;if(!wait_clear(op,2)||!wait_clear(op+1,1u<<11))return B_TIMEOUT;
    unsigned cap_pointer=pci(bdf,0x34)&252,msi=0,msix=0;for(unsigned n=0;cap_pointer&&n<48;++n){unsigned h=pci(bdf,cap_pointer);if((h&255)==5)msi=cap_pointer;if((h&255)==17)msix=cap_pointer;cap_pointer=(h>>8)&252;}
    volatile uint32_t *lapic=(volatile uint32_t*)(uintptr_t)0xfee00000;unsigned message=0xfee00000|((lapic[8]>>24)<<12);
    serial_text("M4_XHCI_MSI=");serial_hex(msi);serial_text(" msix=");serial_hex(msix);serial_text("\n");
    if(msix){unsigned table=pci(bdf,msix+4);serial_text("M4_XHCI_MSIX_TABLE=");serial_hex(table);serial_text("\n");if((table&7)||(table&~7u)>0xfff0)return B_UNSUPPORTED;volatile uint32_t *entry=(volatile uint32_t*)(uintptr_t)(base+(table&~7u));entry[3]=1;entry[0]=message;entry[1]=0;entry[2]=145;__asm__ volatile("mfence":::"memory");entry[3]=0;pci_set(bdf,msix,(pci(bdf,msix)|(1u<<31))&~(1u<<30));}
    else if(msi){unsigned m=pci(bdf,msi),wide=m&(1u<<23);pci_set(bdf,msi+4,message);if(wide)pci_set(bdf,msi+8,0);pci_set(bdf,msi+(wide?12:8),145);pci_set(bdf,msi,(m&~(7u<<20))|(1u<<16));}
    else return B_UNSUPPORTED;pci_set(bdf,4,(pci(bdf,4)&65535)|0x406);
    dcbaa=(uint64_t*)(uintptr_t)page();events=(trb*)(uintptr_t)page();uint64_t erst=page();if(!dcbaa||!events||!erst||!ring_init(&commands))return B_IO;
    unsigned scratchpads=((cap[2]>>27)&31)|((cap[2]>>16)&0x3e0);if(scratchpads>8)return B_UNSUPPORTED;if(scratchpads){uint64_t *p=(uint64_t*)(uintptr_t)page();if(!p)return B_IO;dcbaa[0]=(uint64_t)(uintptr_t)p;for(unsigned i=0;i<scratchpads;++i)if(!(p[i]=page()))return B_IO;}
    ((uint64_t*)(uintptr_t)erst)[0]=(uint64_t)(uintptr_t)events;((uint32_t*)(uintptr_t)erst)[2]=256;
    write64(op+12,(uint64_t)(uintptr_t)dcbaa);write64(op+6,(uint64_t)(uintptr_t)commands.base|1);op[14]=cap[1]&255;runtime[10]=1;write64(runtime+12,erst);write64(runtime+14,(uint64_t)(uintptr_t)events);runtime[9]=4000;runtime[8]=1;op[0]=1;
    if(!wait_clear(op+1,1))return B_TIMEOUT;unsigned ports=cap[1]>>24;port_count=ports>32?32:ports;
    for(unsigned i=0,attempts=0;i<port_count&&attempts<2*USB_MAX_DEVICES;++i)if(op[0x100+i*4]&1){++attempts;unsigned before=0;while(before<USB_MAX_DEVICES&&(devices[before].slot||devices[before].generation>=0xffffff))++before;if(before==USB_MAX_DEVICES)break;if(!enumerate(i,before)){rejected_ports|=1u<<i;serial_text("M4_USB_PORT_UNSUPPORTED port=");serial_hex(i+1);serial_text("\n");release_device(before);}}
    for(unsigned i=0;i<device_count;++i)if(devices[i].kind==9)(void)hub_scan(i);
    active=1;for(unsigned i=0;i<device_count;++i)if(devices[i].slot&&!devices[i].dead&&(devices[i].kind==1||devices[i].kind==2||devices[i].kind==9))submit_input(&devices[i]);runtime[8]=3;op[0]=5;for(unsigned i=0;i<device_count;++i)if(devices[i].kind==3)(void)mass_probe(i);unsigned online=0;for(unsigned i=0;i<device_count;++i)online+=devices[i].slot&&!devices[i].dead;return online?B_OK:B_ABSENT;
}
unsigned usb_init(void){initialization_status=usb_start();return initialization_status;}
void usb_hardware_inventory(unsigned bdf){
    if(!controller_selected||bdf!=controller_bdf){console_text("USB controller unbound: one-controller profile or unavailable BAR\n");return;}
    console_text("USB controller initialization status: ");console_decimal(initialization_status);console_text("; IRQ/event engine: ");console_text(active?"active\n":"inactive\n");console_text("USB rejected root-port mask: ");console_hex(rejected_ports);console_text("\n");
    for(unsigned i=0;i<device_count;++i){device *d=&devices[i];if(!d->slot)continue;console_text("USB device ");console_decimal(i);console_text(" root port ");console_decimal(d->port);console_text(" route ");console_hex(d->route);console_text(d->kind==9?" hub":d->kind==1?" keyboard":d->kind==2?" mouse":d->kind==3?(d->uas?" UAS":" BOT"):d->kind==USB_VENDOR_INTERFACE1413?" vendor interface":" unclassified");
        const storage_disk *disk=d->storage_index<STORAGE_MAX?storage_get(d->storage_index):0;console_text(d->dead?" - quarantined; DMA retained\n":d->kind==3?(disk&&disk->readable?
#ifdef ENGINE_M10
(storage_writable(disk)?" - read/write/flush available\n":" - read-only transfer verified\n")
#else
" - read-only transfer verified\n"
#endif
:" - storage unavailable\n"):d->kind==USB_VENDOR_INTERFACE1413?(d->endpoint?" - configured, bulk pipes available\n":" - configured, endpoint zero only\n"):" - driver bound\n");if(d->kind==9){console_text("USB rejected hub-port mask: ");console_hex(d->rejected_children);console_text("\n");}}
}
unsigned usb_irq(uint64_t *frame){if(active&&bulk_waiting&&frame[15]==32){out8(0x20,0x20);return 1;}if(!active||frame[15]!=145)return 0;++irq_count;consume();*(volatile uint32_t*)(uintptr_t)0xfee000b0=0;return 1;}
unsigned usb_mouse_pending(void){return __atomic_load_n(&mouse_dirty,__ATOMIC_ACQUIRE);}
void usb_mouse_draw(void){
#ifndef ENGINE_M6
__atomic_store_n(&mouse_dirty,0,__ATOMIC_RELEASE);
#endif
extern void display_mouse(unsigned,unsigned);display_mouse((unsigned)mouse_x,(unsigned)mouse_y);}
void usb_info(void){
#ifdef ENGINE_M11
serial_text("M11_POINTER_QUEUE_OVERFLOWS=");serial_hex(mouse_overflows11);serial_text("\n");
#endif
unsigned online=0;for(unsigned i=0;i<device_count;++i)online+=devices[i].slot&&!devices[i].dead;console_text("USB devices=");console_hex(online);console_text(" driver pages=");console_hex(dma_pages);console_text(" IRQs=");console_hex(irq_count);console_text("\nUSB keys=");console_hex(key_events);console_text(" mouse events=");console_hex(mouse_events);console_text(" buttons=");console_hex(mouse_buttons);console_text("\n");page_stats memory=pages_stats();console_text("Managed current bytes=");console_hex(memory.current_pages*4096);console_text(" peak bytes=");console_hex(memory.peak_pages*4096);console_text("\n");}

static unsigned bulk_pair_configure(device *d,unsigned in,unsigned out,unsigned in_packet,unsigned out_packet){
    d->endpoint=in*2+1;d->out_endpoint=out*2;d->storage_index=STORAGE_MAX;d->data=page();if(!d->data||!ring_init(&d->bulk_out))return 0;
    memset((void*)(uintptr_t)d->input,0,4096);uint32_t *input=context(d->input,0),*slot=context(d->input,1);memcpy(slot,(void*)(uintptr_t)d->output,context_size);unsigned top=d->endpoint>d->out_endpoint?d->endpoint:d->out_endpoint;slot[0]=(slot[0]&~(31u<<27))|(top<<27);input[1]=1|(1u<<d->endpoint)|(1u<<d->out_endpoint);
    for(unsigned i=0;i<2;++i){unsigned endpoint=i?d->out_endpoint:d->endpoint,packet=i?out_packet:in_packet;uint32_t *ep=context(d->input,endpoint+1);ring *r=i?&d->bulk_out:&d->interrupt;ep[1]=(packet<<16)|((i?2u:6u)<<3)|(3u<<1);ep[2]=(uint32_t)(uintptr_t)r->base|1;ep[4]=1024;}
    return command(d->input,(12u<<10)|(d->slot<<24));
}
static unsigned usb_root_present(const device *d){
    return d->port&&d->port<=port_count&&(op[0x100+(d->port-1)*4]&1);
}
static unsigned bulk_endpoint(device *d,ring *r,unsigned endpoint,uint64_t address,unsigned length,unsigned allow_short,unsigned *actual){
    uint64_t flags;__asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");
    if(!usb_root_present(d)||!wdm1413_remove_acquire(&d->transfer_lifetime)){
        if(flags&512)__asm__ volatile("sti":::"memory");
        return B_ABSENT;
    }
    transfer_done=0;transfer_remaining=0;transfer_wait=push(r,address,length,(1u<<10)|(1u<<5)|(1u<<2));bulk_waiting=1;
    uint8_t mask=in8(0x21);out8(0x21,mask&~1u);__asm__ volatile("mfence":::"memory");doorbell[d->slot]=endpoint;uint64_t end=m3_clock_ticks()+200;unsigned spins=0,status=B_OK;
    while(!transfer_done&&usb_root_present(d)){if(m3_clock_ticks()>=end||++spins==10000000){status=B_TIMEOUT;break;}if(active){++d->wait_halts;__asm__ volatile("sti;hlt;cli":::"memory");}else{consume();__asm__ volatile("pause");}}
    if(!usb_root_present(d)){
        /* The desktop still owns Disable Slot and DMA reclamation. */
        status=B_ABSENT;
        serial_text("M1413_USB_TRANSFER_DISCONNECTED\n");
    }
    if(!status&&((transfer_done!=1&&transfer_done!=13)||transfer_remaining>length||(!allow_short&&transfer_remaining)))status=B_IO;if(status){serial_text("M45_USB_TRANSFER_ERROR completion=");serial_hex(transfer_done);serial_text(" remaining=");serial_hex(transfer_remaining);serial_text(" expected_bytes=");serial_hex(length);serial_text(" endpoint=");serial_hex(endpoint);serial_text("\n");}transfer_wait=0;bulk_waiting=0;
    (void)wdm1413_remove_release(&d->transfer_lifetime);
    out8(0x21,mask);if(flags&512)__asm__ volatile("sti":::"memory");if(!status&&actual)*actual=length-transfer_remaining;return status;
}
static unsigned bulk(device *d,unsigned input,uint64_t address,unsigned length){return bulk_endpoint(d,input?&d->interrupt:&d->bulk_out,input?d->endpoint:d->out_endpoint,address,length,0,0);}
static void be32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(v>>(24-i*8));}
static void be64(uint8_t *p,uint64_t v){for(unsigned i=0;i<8;++i)p[i]=(uint8_t)(v>>(56-i*8));}
static uint32_t from_be32(const uint8_t *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static unsigned scsi_direction(device *d,const uint8_t *cdb,unsigned cdb_bytes,unsigned length,unsigned writing){
    if(d->dead||!cdb_bytes||cdb_bytes>16||length>4096)return B_DENIED;
    if(d->uas){
        if(writing)return B_UNSUPPORTED;
        if(!usb_root_present(d)||!wdm1413_remove_acquire(&d->transfer_lifetime))return B_ABSENT;
        unsigned status=uas_scsi(d,cdb,cdb_bytes,length);
        (void)wdm1413_remove_release(&d->transfer_lifetime);
        return status;
    }
    uint8_t *cbw=(void*)(uintptr_t)(d->buffer+512),*csw=(void*)(uintptr_t)(d->buffer+576);memset(cbw,0,31);memset(csw,0,13);uint32_t signature=0x43425355,tag=++d->tag;memcpy(cbw,&signature,4);memcpy(cbw+4,&tag,4);memcpy(cbw+8,&length,4);cbw[12]=length&&!writing?128:0;cbw[14]=(uint8_t)cdb_bytes;memcpy(cbw+15,cdb,cdb_bytes);
    unsigned status=bulk(d,0,d->buffer+512,31);if(!status&&length)status=bulk(d,!writing,d->data,length);if(!status)status=bulk(d,1,d->buffer+576,13);
    uint32_t actual_signature,actual_tag,residue;memcpy(&actual_signature,csw,4);memcpy(&actual_tag,csw+4,4);memcpy(&residue,csw+8,4);if(!status&&csw[12]){serial_text("M45_USB_SCSI_STATUS=");serial_hex(csw[12]);serial_text(" opcode=");serial_hex(cdb[0]);serial_text("\n");}if(!status){if(actual_signature!=0x53425355||actual_tag!=tag||residue>length||csw[12]>2)status=B_IO;else if(csw[12]==1)return B_ABSENT;else if(residue||csw[12])status=B_IO;}
    if(status){d->dead=1;serial_text("M45_USB_BOT_QUARANTINED status=");serial_hex(status);serial_text("\n");}return status;
}
static unsigned scsi_retry(device*,const uint8_t*,unsigned,unsigned);
static unsigned scsi(device*d,const uint8_t*c,unsigned n,unsigned bytes){return scsi_direction(d,c,n,bytes,0);}
#ifdef ENGINE_M10
static device *mass_current10(unsigned token){unsigned index=token&255;return index<device_count&&devices[index].generation==(token>>8)&&devices[index].slot&&devices[index].kind==3&&!devices[index].dead?&devices[index]:0;}
static unsigned mass_io10(unsigned token,uint64_t lba,void*buffer,unsigned bytes,unsigned writing){
 device*d=mass_current10(token);if(!d)return B_ABSENT;if(!buffer||!bytes||bytes>4096||bytes%d->bytes||lba>=d->sectors||bytes/d->bytes>d->sectors-lba)return B_DENIED;if(d->uas&&writing)return B_UNSUPPORTED;
 uint8_t cdb[16]={0};unsigned n=10;if(lba<=UINT32_MAX){cdb[0]=writing?0x2a:0x28;be32(cdb+2,(uint32_t)lba);cdb[7]=(uint8_t)((bytes/d->bytes)>>8);cdb[8]=(uint8_t)(bytes/d->bytes);}else{n=16;cdb[0]=writing?0x8a:0x88;be64(cdb+2,lba);be32(cdb+10,bytes/d->bytes);}
 if(writing)memcpy((void*)(uintptr_t)d->data,buffer,bytes);unsigned status=writing?scsi_direction(d,cdb,n,bytes,1):scsi_retry(d,cdb,n,bytes);if(!status&&!writing)memcpy(buffer,(void*)(uintptr_t)d->data,bytes);return status;
}
static unsigned mass_flush10(unsigned token){device*d=mass_current10(token);if(!d)return B_ABSENT;uint8_t cdb[10]={0x35};return scsi_retry(d,cdb,10,0);}
#endif
static unsigned scsi_retry(device *d,const uint8_t *cdb,unsigned cdb_bytes,unsigned length){
    for(unsigned attempt=0;attempt<3;++attempt){unsigned status=scsi(d,cdb,cdb_bytes,length);if(status!=B_ABSENT||d->dead)return status;uint8_t sense[6]={3,0,0,0,18,0};if(scsi(d,sense,6,18))return B_IO;const uint8_t *data=(void*)(uintptr_t)d->data;unsigned response=data[0]&127,key=response==0x70||response==0x71?data[2]&15:response==0x72||response==0x73?data[1]&15:255;serial_text("M45_USB_SCSI_SENSE key=");serial_hex(key);serial_text("\n");if(key!=6)return B_IO;}
    return B_IO;
}
static unsigned mass_read(unsigned context_index,uint64_t lba,void *buffer){
    unsigned index=context_index&255,generation=context_index>>8;if(index>=device_count)return B_DENIED;device *d=&devices[index];if(d->generation!=generation)return B_DENIED;if(d->kind!=3||d->dead||lba>=d->sectors)return B_DENIED;uint8_t cdb[16]={0};unsigned length=10;
    if(lba<=UINT32_MAX){cdb[0]=0x28;be32(cdb+2,(uint32_t)lba);cdb[8]=1;}else{cdb[0]=0x88;be64(cdb+2,lba);be32(cdb+10,1);length=16;}unsigned status=scsi_retry(d,cdb,length,d->bytes);if(!status){memcpy(buffer,(void*)(uintptr_t)d->data,d->bytes);++d->reads;}return status;
}
static unsigned mass_probe(unsigned index){
    device *d=&devices[index];uint8_t cdb[16]={0x12,0,0,0,36};unsigned status=scsi_retry(d,cdb,6,36);if(status)return status;uint8_t *data=(void*)(uintptr_t)d->data;if((data[0]&31)!=0)return B_UNSUPPORTED;
    memset(cdb,0,16);cdb[0]=0x25;if((status=scsi_retry(d,cdb,10,8)))return status;uint64_t last=from_be32(data);d->bytes=from_be32(data+4);
    if(last==UINT32_MAX){memset(cdb,0,16);cdb[0]=0x9e;cdb[1]=0x10;be32(cdb+10,32);if((status=scsi_retry(d,cdb,16,32)))return status;last=((uint64_t)from_be32(data)<<32)|from_be32(data+4);d->bytes=from_be32(data+8);}
    if(last==UINT64_MAX||(d->bytes!=512&&d->bytes!=4096))return B_UNSUPPORTED;d->sectors=last+1;d->storage_index=storage_count();storage_disk item={STORAGE_USB,controller_bdf,d->port,d->bytes,1,0,d->sectors,(d->generation<<8)|index,0};
#ifdef ENGINE_M10
    unsigned writable=0;if(!d->uas&&d->bytes==512){uint8_t mode[6]={0x1a,8,0x3f,0,4,0};if(!scsi_retry(d,mode,6,4)&&!(((uint8_t*)(uintptr_t)d->data)[2]&128)&&!mass_flush10(item.context))writable=1;}
    status=storage_register_io(item,mass_read,writable?mass_io10:0,writable?mass_flush10:0);
    if(!status)for(unsigned i=0;i<storage_count();++i){const storage_disk*r=storage_get(i);if(r->transport==STORAGE_USB&&r->bdf==item.bdf&&r->context==item.context){d->storage_index=i;break;}}
    const storage_disk*registered=d->storage_index<storage_count()?storage_get(d->storage_index):0;serial_text(!registered||!registered->readable?"M10_USB_UNAVAILABLE\n":storage_writable(registered)?"M10_USB_WRITABLE\n":"M10_USB_READ_ONLY\n");
#else
    status=storage_register(item,mass_read);
#endif
    serial_text("M45_USB_MASS_STORAGE_READY status=");serial_hex(status);serial_text("\n");return status;
}

static void release_device(unsigned index){
    device *d=&devices[index];
#if defined(ENGINE_M10) && defined(ENGINE_M14)
    if(d->vendor_transfer.trb){
        /* Disconnect hands outstanding DMA ownership to Disable Slot below. */
        d->vendor_transfer.trb=0;
        (void)wdm1413_remove_release(&d->transfer_lifetime);
    }
#endif
    if(!wdm1413_remove_begin(&d->transfer_lifetime))return;
#ifdef ENGINE_M11
    if(d->slot&&(d->kind==1||d->kind==2)){input11_usb_modifiers(0);input_feed(141);if(d->kind==2){mouse_head11=mouse_tail11=mouse_press_pending=mouse_buttons=mouse_block11=0;__atomic_store_n(&mouse_dirty,1,__ATOMIC_RELEASE);}}
#endif
    d->dead=1;
#ifdef ENGINE_M13
    if(d->kind==1)usb_keyboard_activity21(1);if(d->kind==2)input13_pointer(0,0,0);
#endif
    if(d->kind==3&&d->storage_index<STORAGE_MAX)storage_unavailable(d->storage_index);
    if(d->slot){if(!command(0,(10u<<10)|(d->slot<<24))){serial_text("M45_USB_DISABLE_FAILED_DMA_RETAINED\n");return;}consume();dcbaa[d->slot]=0;__asm__ volatile("mfence":::"memory");}
    uint64_t pages[]={d->input,d->output,d->buffer,(uint64_t)(uintptr_t)d->control.base,(uint64_t)(uintptr_t)d->interrupt.base,(uint64_t)(uintptr_t)d->bulk_out.base,d->data,(uint64_t)(uintptr_t)d->uas_status.base};for(unsigned i=0;i<8;++i)if(pages[i]){page_free(pages[i]);--dma_pages;}
    unsigned generation=d->generation+1;memset(d,0,sizeof(*d));d->generation=generation;d->storage_index=STORAGE_MAX;
}
unsigned usb_work_pending(void){return active&&(__atomic_load_n(&pending_ports,__ATOMIC_ACQUIRE)||__atomic_load_n(&pending_hubs,__ATOMIC_ACQUIRE));}
static unsigned descendant(unsigned child,unsigned parent){for(unsigned n=0;n<5&&devices[child].parent<USB_MAX_DEVICES;++n){child=devices[child].parent;if(child==parent)return 1;}return 0;}
static void release_tree(unsigned index){
    for(int depth=5;depth>=0;--depth)for(unsigned i=0;i<device_count;++i)if(devices[i].slot&&devices[i].depth==(unsigned)depth&&(i==index||descendant(i,index))){unsigned child_left=0;for(unsigned j=0;j<device_count;++j)child_left|=devices[j].slot&&j!=i&&descendant(j,i);if(child_left){devices[i].dead=1;serial_text("M45_USB_TREE_DISABLE_FAILED_DMA_RETAINED\n");}else release_device(i);}
}
void usb_process_changes(void){
    uint64_t flags;__asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");unsigned pending=__atomic_exchange_n(&pending_ports,0,__ATOMIC_ACQ_REL),hubs=__atomic_exchange_n(&pending_hubs,0,__ATOMIC_ACQ_REL),added=0;op[0]&=~4u;active=0;
    for(unsigned port=0;port<port_count&&port<32;++port)if(pending&(1u<<port)){
        unsigned present=op[0x100+port*4]&1,found=0;for(unsigned i=0;i<device_count;++i)if(devices[i].slot&&devices[i].port==port+1&&devices[i].parent==USB_MAX_DEVICES){found=1;if(!present){release_tree(i);serial_text("M45_USB_DISCONNECTED port=");serial_hex(port+1);serial_text("\n");}}
        if(present&&!found&&!(rejected_ports&(1u<<port))){unsigned index=0;while(index<USB_MAX_DEVICES&&(devices[index].slot||devices[index].generation>=0xffffff))++index;if(index==USB_MAX_DEVICES){serial_text("M45_USB_DEVICE_QUOTA\n");continue;}
            if(enumerate(port,index)){added|=1u<<index;if(devices[index].kind==9)added|=hub_scan(index);serial_text("M45_USB_CONNECTED port=");serial_hex(port+1);serial_text("\n");}else{rejected_ports|=1u<<port;serial_text("M45_USB_ATTACH_UNSUPPORTED\n");release_device(index);}}
    }
    for(unsigned i=0;i<device_count;++i)if((hubs&(1u<<i))&&devices[i].slot&&!devices[i].dead&&devices[i].kind==9)added|=hub_scan(i);
    active=1;runtime[8]=3;op[0]|=4;for(unsigned i=0;i<device_count;++i)if((added&(1u<<i))&&devices[i].slot&&!devices[i].dead){if(devices[i].kind==3)(void)mass_probe(i);else if(devices[i].kind!=USB_VENDOR_INTERFACE1413)submit_input(&devices[i]);}if(flags&512)__asm__ volatile("sti":::"memory");
}
void usb_storage_diagnostics(void){for(unsigned i=0;i<device_count;++i)if(devices[i].kind==3){serial_text("M45_USB_STORAGE_STATS reads=");serial_hex(devices[i].reads);serial_text(" wait_halts=");serial_hex(devices[i].wait_halts);serial_text(" driver_pages=");serial_hex(dma_pages);serial_text("\n");}}

static unsigned hub_prepare(device *d){
    if(d->speed>3||!control(d,0xa0,6,0x2900,0,7))return 0;uint8_t *bytes=(void*)(uintptr_t)d->buffer;if(bytes[0]<7||bytes[1]!=0x29||!bytes[2]||bytes[2]>15)return 0;d->hub_ports=bytes[2];unsigned power_ticks=((unsigned)bytes[5]*2+9)/10+1,think=(bytes[3]>>5)&3;
    memset((void*)(uintptr_t)d->input,0,4096);uint32_t *input=context(d->input,0),*slot=context(d->input,1);input[1]=1;memcpy(slot,(void*)(uintptr_t)d->output,context_size);slot[0]|=1u<<26;if(d->speed==3&&d->protocol==2)slot[0]|=1u<<25;slot[1]=(slot[1]&0xffffff)|(d->hub_ports<<24);slot[2]=(slot[2]&~(3u<<16))|(think<<16);if(!command(d->input,(13u<<10)|(d->slot<<24)))return 0;
    for(unsigned port=1;port<=d->hub_ports;++port)if(!control(d,0x23,3,8,port,0))return 0;uint64_t until=m3_clock_ticks()+power_ticks;unsigned spins=0;while(m3_clock_ticks()<until&&++spins<20000000)__asm__ volatile("pause");return m3_clock_ticks()>=until;
}
static unsigned hub_scan(unsigned index){
    device *hub=&devices[index];unsigned added=0;
    if(!control(hub,0xa0,0,0,0,4)){serial_text("M45_USB_HUB_STATUS_FAILED\n");return 0;}uint8_t *hub_data=(void*)(uintptr_t)hub->buffer;unsigned hub_status=(unsigned)hub_data[0]|((unsigned)hub_data[1]<<8),hub_changes=(unsigned)hub_data[2]|((unsigned)hub_data[3]<<8);for(unsigned bit=0;bit<2;++bit)if(hub_changes&(1u<<bit))(void)control(hub,0x20,1,bit,0,0);if(hub_status&3){for(unsigned i=0;i<device_count;++i)if(devices[i].slot&&devices[i].parent==index)release_tree(i);serial_text("M45_USB_HUB_POWER_OR_OVERCURRENT_FAULT\n");return 0;}

    for(unsigned port=1;port<=hub->hub_ports;++port){if(!control(hub,0xa3,0,0,port,4)){serial_text("M45_USB_HUB_STATUS_FAILED\n");continue;}uint8_t *data=(void*)(uintptr_t)hub->buffer;unsigned status=(unsigned)data[0]|((unsigned)data[1]<<8),changes=(unsigned)data[2]|((unsigned)data[3]<<8),found=0;
        for(unsigned bit=0;bit<5;++bit)if(changes&(1u<<bit))(void)control(hub,0x23,1,16+bit,port,0);
        for(unsigned i=0;i<device_count;++i)if(devices[i].slot&&devices[i].parent==index&&devices[i].hub_port==port){found=1;if(!(status&1)){release_tree(i);serial_text("M45_USB_HUB_CHILD_DISCONNECTED\n");}}
        if(changes&1)hub->rejected_children&=~(1u<<port);if(!(status&1)||found||(hub->rejected_children&(1u<<port)))continue;unsigned child=0;while(child<USB_MAX_DEVICES&&(devices[child].slot||devices[child].generation>=0xffffff))++child;if(child==USB_MAX_DEVICES){serial_text("M45_USB_DEVICE_QUOTA\n");continue;}if(hub->depth>=5||!control(hub,0x23,3,4,port,0))continue;
        uint64_t end=m3_clock_ticks()+100;unsigned spins=0;do{if(!control(hub,0xa3,0,0,port,4))break;data=(void*)(uintptr_t)hub->buffer;status=(unsigned)data[0]|((unsigned)data[1]<<8);if(!(status&16))break;__asm__ volatile("pause");}while(m3_clock_ticks()<end&&++spins<1000000);
        if((status&19)!=3){serial_text("M45_USB_HUB_RESET_FAILED\n");continue;}(void)control(hub,0x23,1,20,port,0);unsigned speed=(status&0x200)?2:(status&0x400)?3:1;
        if(enumerate_path(hub->port-1,child,index,port,speed)){added|=1u<<child;if(devices[child].kind==9)added|=hub_scan(child);serial_text("M45_USB_HUB_CHILD_CONNECTED\n");}else{hub->rejected_children|=1u<<port;serial_text("M45_USB_HUB_CHILD_UNSUPPORTED\n");release_device(child);}
    }return added;
}

/* One read command at a time. Protocol buffer regions: CDB 512, Sense 1024,
 * abort response 1536, stream contexts 2048/2112, abort TRB ring 3072.
 * No region is reused while a controller can still own its transfer. */
static unsigned uas_configure(device *d,const unsigned *address,const unsigned *packet,const unsigned *streams){
    if(d->speed!=3&&d->speed!=4)return 0;if(d->speed==4&&(!primary_streams||!streams[2]||!streams[3]))return 0;unsigned seen=0;
    for(unsigned i=1;i<=4;++i){if(!(address[i]&15)||(address[i]&~143u)||packet[i]!=(d->speed==4?1024u:512u)||((i==2||i==3)!=!!(address[i]&128)))return 0;unsigned endpoint=(address[i]&15)*2+!!(address[i]&128);if(seen&(1u<<endpoint))return 0;seen|=1u<<endpoint;}
    d->out_endpoint=(address[1]&15)*2;d->status_endpoint=(address[2]&15)*2+1;d->endpoint=(address[3]&15)*2+1;d->data=page();if(!d->data||!ring_init(&d->bulk_out)||!ring_init(&d->uas_status))return 0;
    memset((void*)(uintptr_t)d->input,0,4096);uint32_t *input=context(d->input,0),*slot=context(d->input,1);memcpy(slot,(void*)(uintptr_t)d->output,context_size);unsigned top=0;unsigned endpoints[]={d->out_endpoint,d->status_endpoint,d->endpoint};ring *rings[]={&d->bulk_out,&d->uas_status,&d->interrupt};input[1]=1;
    for(unsigned i=0;i<3;++i){unsigned endpoint=endpoints[i];if(endpoint>top)top=endpoint;input[1]|=1u<<endpoint;uint32_t *ep=context(d->input,endpoint+1);ep[1]=((d->speed==4?1024u:512u)<<16)|((i?6u:2u)<<3)|(3u<<1);ep[2]=(uint32_t)(uintptr_t)rings[i]->base|1;ep[4]=1024;if(d->speed==4&&i){uint64_t array=d->buffer+2048+(i-1)*64;memset((void*)(uintptr_t)array,0,64);((uint64_t*)(uintptr_t)array)[2]=(uint64_t)(uintptr_t)rings[i]->base|3;if(i==1)((uint64_t*)(uintptr_t)array)[4]=(d->buffer+3072)|3;ep[0]=(1u<<10)|(1u<<15);ep[2]=(uint32_t)array;}}
    slot[0]=(slot[0]&~(31u<<27))|(top<<27);return command(d->input,(12u<<10)|(d->slot<<24));
}
static unsigned uas_scsi_ss(device*,unsigned,unsigned*,unsigned*);
static unsigned uas_abort_task(device*);
static unsigned uas_quiesce(device*);
static unsigned uas_scsi(device *d,const uint8_t *cdb,unsigned cdb_bytes,unsigned length){
    uint8_t *iu=(void*)(uintptr_t)(d->buffer+512),*status=(void*)(uintptr_t)(d->buffer+1024);
    for(unsigned attempt=0;attempt<3;++attempt){d->uas_command_complete=0;memset(iu,0,32);iu[0]=1;iu[3]=1;memcpy(iu+16,cdb,cdb_bytes);unsigned actual=0,data_received=!length,s=0;if(d->speed==4)s=uas_scsi_ss(d,length,&actual,&data_received);else{s=bulk_endpoint(d,&d->bulk_out,d->out_endpoint,d->buffer+512,32,0,0);if(!s)d->uas_command_complete=1;}
        if(!s&&d->speed!=4){memset(status,0,512);s=bulk_endpoint(d,&d->uas_status,d->status_endpoint,d->buffer+1024,512,1,&actual);}
        if(!s&&d->speed!=4&&actual>=4&&status[0]==6){if(actual!=4||status[1]||status[2]||status[3]!=1||!length)s=B_IO;else{s=bulk_endpoint(d,&d->interrupt,d->endpoint,d->data,length,0,0);if(!s){data_received=1;memset(status,0,512);s=bulk_endpoint(d,&d->uas_status,d->status_endpoint,d->buffer+1024,512,1,&actual);}}}
        if(s&&!usb_root_present(d)){
            /* Disable Slot in the desktop owns cancellation of remaining DMA. */
            d->dead=1;
            serial_text("M1413_USB_UAS_DISCONNECTED\n");
            return B_ABSENT;
        }
        if(s){if(s==B_TIMEOUT&&d->uas_command_complete){unsigned recovery=uas_abort_task(d);serial_text(recovery?"M45_USB_UAS_ABORT_FAILED\n":"M45_USB_UAS_ABORT_COMPLETED\n");}unsigned stopped=uas_quiesce(d);serial_text(stopped?"M45_USB_UAS_STOP_FAILED_DMA_RETAINED\n":"M45_USB_UAS_ENDPOINTS_STOPPED\n");d->dead=1;serial_text("M45_USB_UAS_TRANSPORT_QUARANTINED status=");serial_hex(s);serial_text("\n");return s;}
        if(actual<16||status[0]!=3||status[1]||status[2]||status[3]!=1||status[4]||status[5]){d->dead=1;return B_IO;}unsigned sense_bytes=((unsigned)status[14]<<8)|status[15];if(sense_bytes>actual-16){d->dead=1;return B_IO;}
        if(!status[6]){if(!data_received){d->dead=1;return B_IO;}return B_OK;}if(status[6]!=2||sense_bytes<3)return B_IO;unsigned response=status[16]&127,key=response==0x70||response==0x71?status[18]&15:response==0x72||response==0x73?status[17]&15:255;serial_text("M45_USB_UAS_SENSE key=");serial_hex(key);serial_text("\n");if(key!=6)return B_IO;
    }return B_IO;
}

static unsigned uas_cancel_data(device *d,unsigned completion){
    unsigned opcode=completion==6?14:15;if(!command(0,(opcode<<10)|(d->endpoint<<16)|(d->slot<<24)))return B_IO;
    ring *r=&d->interrupt;if(r->index==255){r->index=0;r->cycle^=1;}uint64_t next=(uint64_t)(uintptr_t)&r->base[r->index]|2|r->cycle;
    if(!command_ex(next,1u<<16,(16u<<10)|(d->endpoint<<16)|(d->slot<<24)))return B_IO;serial_text("M45_USB_UAS_PENDING_DATA_CANCELLED\n");return B_OK;
}
static unsigned uas_scsi_ss(device *d,unsigned length,unsigned *actual,unsigned *received){
    uint64_t flags;__asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");uint8_t *sense=(void*)(uintptr_t)(d->buffer+1024);memset(sense,0,512);uas_status_done=uas_data_done=uas_status_remaining=uas_data_remaining=0;
    uas_status_wait=push(&d->uas_status,d->buffer+1024,512,(1u<<10)|(1u<<5)|(1u<<2));uas_data_wait=length?push(&d->interrupt,d->data,length,(1u<<10)|(1u<<5)|(1u<<2)):0;__asm__ volatile("mfence":::"memory");doorbell[d->slot]=(1u<<16)|d->status_endpoint;if(length)doorbell[d->slot]=(1u<<16)|d->endpoint;
    uint8_t mask=in8(0x21);out8(0x21,mask&~1u);unsigned status=bulk_endpoint(d,&d->bulk_out,d->out_endpoint,d->buffer+512,32,0,0);if(!status)d->uas_command_complete=1;bulk_waiting=1;uint64_t end=m3_clock_ticks()+200;
    while(!status){
        if(!usb_root_present(d)){status=B_ABSENT;break;}
        if(uas_status_done){__asm__ volatile("lfence":::"memory");if((uas_status_done!=1&&uas_status_done!=13)||uas_status_remaining>512){status=B_IO;break;}*actual=512-uas_status_remaining;
            if(*actual<16||sense[0]!=3||sense[1]||sense[2]||sense[3]!=1||sense[4]||sense[5]){status=B_IO;break;}
            if(sense[6]||!length||uas_data_done)break;
        }
        if(uas_data_done&&uas_data_done!=1&&uas_data_done!=13&&uas_data_done!=6){status=B_IO;break;}
        if(m3_clock_ticks()>=end){status=B_TIMEOUT;break;}++d->wait_halts;__asm__ volatile("sti;hlt;cli":::"memory");
    }
    if(!status&&length){
        if(sense[6]){if(!uas_data_done||uas_data_done==6)status=uas_cancel_data(d,uas_data_done);}
        else if((uas_data_done!=1&&uas_data_done!=13)||uas_data_remaining)status=B_IO;
        else *received=1;
    }
    uas_status_wait=uas_data_wait=0;bulk_waiting=0;out8(0x21,mask);if(flags&512)__asm__ volatile("sti":::"memory");return status;
}

static unsigned uas_abort_task(device *d){
    uint64_t flags;__asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");uint8_t *iu=(void*)(uintptr_t)(d->buffer+512),*response=(void*)(uintptr_t)(d->buffer+1536);memset(iu,0,16);memset(response,0,512);iu[0]=5;iu[3]=2;iu[4]=1;iu[7]=1;unsigned status=B_OK,actual=0;
    if(d->speed==4){
        ring *rings[]={&d->interrupt,&d->uas_status};unsigned endpoints[]={d->endpoint,d->status_endpoint};
        for(unsigned i=0;i<2;++i){ring *r=rings[i];if(!command(0,(15u<<10)|(endpoints[i]<<16)|(d->slot<<24))){status=B_IO;break;}if(!i)d->uas_abort_data_stopped=1;if(r->index==255){r->index=0;r->cycle^=1;}uint64_t next=(uint64_t)(uintptr_t)&r->base[r->index]|2|r->cycle;if(!command_ex(next,1u<<16,(16u<<10)|(endpoints[i]<<16)|(d->slot<<24))){status=B_IO;break;}}
        if(!status&&!command_ex((d->buffer+3072)|3,2u<<16,(16u<<10)|(d->status_endpoint<<16)|(d->slot<<24)))status=B_IO;
        ring abort_ring={(void*)(uintptr_t)(d->buffer+3072),0,1};uas_abort_done=uas_abort_remaining=0;if(!status)uas_abort_wait=push(&abort_ring,d->buffer+1536,512,(1u<<10)|(1u<<5)|(1u<<2));__asm__ volatile("mfence":::"memory");if(!status)doorbell[d->slot]=(2u<<16)|d->status_endpoint;
    }else{
        ring *rings[]={&d->uas_status,&d->interrupt};unsigned endpoints[]={d->status_endpoint,d->endpoint};
        for(unsigned i=0;i<2&&!status;++i){ring *r=rings[i];if(!command(0,(15u<<10)|(endpoints[i]<<16)|(d->slot<<24))){status=B_IO;break;}if(i)d->uas_abort_data_stopped=1;if(r->index==255){r->index=0;r->cycle^=1;}uint64_t next=(uint64_t)(uintptr_t)&r->base[r->index]|r->cycle;if(!command_ex(next,0,(16u<<10)|(endpoints[i]<<16)|(d->slot<<24)))status=B_IO;}
    }
    uint8_t mask=in8(0x21);out8(0x21,mask&~1u);if(!status)status=bulk_endpoint(d,&d->bulk_out,d->out_endpoint,d->buffer+512,16,0,0);bulk_waiting=1;
    if(d->speed==4){uint64_t end=m3_clock_ticks()+200;while(!status&&!uas_abort_done){if(!usb_root_present(d)){status=B_ABSENT;break;}if(m3_clock_ticks()>=end){status=B_TIMEOUT;break;}++d->wait_halts;__asm__ volatile("sti;hlt;cli":::"memory");}if(!status){if((uas_abort_done!=1&&uas_abort_done!=13)||uas_abort_remaining>512)status=B_IO;else actual=512-uas_abort_remaining;}}
    else for(unsigned drain=0;!status&&drain<3;++drain){memset(response,0,512);status=bulk_endpoint(d,&d->uas_status,d->status_endpoint,d->buffer+1536,512,1,&actual);bulk_waiting=1;if(status||(actual>=4&&response[2]==0&&response[3]==2))break;}
    if(!status&&(actual!=8||response[0]!=4||response[1]||response[2]||response[3]!=2||(response[7]!=0&&response[7]!=8)))status=B_IO;
    uas_abort_wait=0;bulk_waiting=0;out8(0x21,mask);if(flags&512)__asm__ volatile("sti":::"memory");return status;
}

static unsigned uas_quiesce(device *d){uint64_t flags;__asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");unsigned endpoints[]={d->endpoint,d->status_endpoint,d->out_endpoint},status=B_OK;for(unsigned i=0;i<3;++i)if(!(i==0&&d->uas_abort_data_stopped)&&!command(0,(15u<<10)|(endpoints[i]<<16)|(d->slot<<24)))status=B_IO;if(flags&512)__asm__ volatile("sti":::"memory");return status;}

#ifdef ENGINE_M6
void usb_mouse_limits(unsigned w,unsigned h){
#ifdef ENGINE_M9
 if(w&&h){mouse_width9=w;mouse_height9=h;}
#endif
#ifdef ENGINE_M12
 mouse_limit_x=w?(int)w-1:0;mouse_limit_y=h?(int)h-1:0;
#elif defined(ENGINE_M73)
 extern unsigned ui73_scale(void);unsigned cw=15*ui73_scale()/2,ch=24*ui73_scale()/2;mouse_limit_x=w>cw?(int)(w-cw):0;mouse_limit_y=h>ch?(int)(h-ch):0;
#else
 mouse_limit_x=w>9?(int)w-9:0;mouse_limit_y=h>15?(int)h-15:0;
#endif
}
void usb_mouse_peek145(unsigned*x,unsigned*y,unsigned*b){
 uint64_t flags;__asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");*x=(unsigned)mouse_x;*y=(unsigned)mouse_y;*b=
#ifdef ENGINE_M11
 mouse_block11?0:
#endif
 mouse_buttons;
#ifdef ENGINE_M73
 extern unsigned ui73_scale(void);unsigned factor=ui73_scale();*x=*x*2/factor;*y=*y*2/factor;
#endif
 if(flags&512)__asm__ volatile("sti":::"memory");
}
void usb_mouse_state(unsigned*x,unsigned*y,unsigned*b){
    /* Snapshot the BSP-routed IRQ state without losing a press/release during repaint. */
    uint64_t flags;__asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
#ifdef ENGINE_M13
    pointer_us13=mouse_received_us13;
#endif
#ifdef ENGINE_M11
    if(mouse_head11!=mouse_tail11){mouse_edge11 edge=mouse_edges11[mouse_tail11];mouse_tail11=(mouse_tail11+1)&15;*x=edge.x;*y=edge.y;*b=edge.buttons;pointer_ms11=edge.ms;pointer_modifiers11=edge.modifiers;
#ifdef ENGINE_M14
 pointer_modifiers11|=(edge.buttons&7u)<<20;
#endif
#ifdef ENGINE_M13
    /* Button edges already carry an IRQ receipt timestamp rounded down to
       10 ms. Its latency is a conservative upper bound, not extra precision. */
    pointer_us13=edge.ms*1000;
#endif
    mouse_press_pending=mouse_head11!=mouse_tail11;__atomic_store_n(&mouse_dirty,1,__ATOMIC_RELEASE);}
#else
    if(mouse_press_pending){*x=mouse_press_x;*y=mouse_press_y;*b=mouse_buttons|1u;mouse_press_pending=0;__atomic_store_n(&mouse_dirty,1,__ATOMIC_RELEASE);}
#endif
    else{
#ifdef ENGINE_M11
 pointer_ms11=m3_clock_ticks()*10;pointer_modifiers11=pointer_snapshot145();
#ifdef ENGINE_M14
 pointer_modifiers11|=((mouse_block11?0:mouse_buttons)&7u)<<20;
#endif
#endif
 *x=(unsigned)mouse_x;*y=(unsigned)mouse_y;*b=
#ifdef ENGINE_M11
 mouse_block11?0:
#endif
 mouse_buttons;__atomic_store_n(&mouse_dirty,0,__ATOMIC_RELEASE);}
#ifdef ENGINE_M73
    extern unsigned ui73_scale(void);unsigned factor=ui73_scale();*x=*x*2/factor;*y=*y*2/factor;
#endif
    if(flags&512)__asm__ volatile("sti":::"memory");
}
#endif

#ifdef ENGINE_M10
#ifdef ENGINE_M14
static device *usb_vendor_current1413(unsigned index,unsigned generation){
    if(index>=device_count)return 0;
    device *d=devices+index;
    return d->slot&&!d->dead&&d->kind==USB_VENDOR_INTERFACE1413&&
           d->generation==generation&&usb_root_present(d)?d:0;
}

enum {
    XHCI_LINK_U0=0, XHCI_LINK_U3=3, XHCI_LINK_RESUME=15,
    XHCI_PORT_LINK_MASK=15u<<5, XHCI_PORT_LINK_WRITE=1u<<16,
    XHCI_PORT_WRITE_PRESERVE=(1u<<9)|(3u<<14)|(7u<<25),
    XHCI_PORT_ENABLED=3, XHCI_USB2_RESUME_US=20000
};

static unsigned vendor_port_link1413(uint32_t status){return (status&XHCI_PORT_LINK_MASK)>>5;}

static void vendor_port_write1413(volatile uint32_t *port,unsigned link){
    *port=(*port&XHCI_PORT_WRITE_PRESERVE)|XHCI_PORT_LINK_WRITE|(link<<5);
}

static unsigned vendor_port_wait1413(volatile uint32_t *port,unsigned link){
    uint64_t end=m3_clock_microseconds()+100000;
    do{
        uint32_t status=*port;
        if((status&XHCI_PORT_ENABLED)!=XHCI_PORT_ENABLED)return B_ABSENT;
        if(vendor_port_link1413(status)==link)return B_OK;
        __asm__ volatile("pause");
    }while(m3_clock_microseconds()<end);
    return B_TIMEOUT;
}

static unsigned vendor_port_resume1413(device *d,volatile uint32_t *port){
    uint32_t status=*port;
    if((status&XHCI_PORT_ENABLED)!=XHCI_PORT_ENABLED)return B_ABSENT;
    unsigned link=vendor_port_link1413(status);
    if(link==XHCI_LINK_U0)return B_OK;
    if(link!=XHCI_LINK_U3&&link!=XHCI_LINK_RESUME)return B_IO;
    if(link==XHCI_LINK_U3)vendor_port_write1413(port,XHCI_LINK_RESUME);
    uint64_t until=m3_clock_microseconds()+XHCI_USB2_RESUME_US;
    while(m3_clock_microseconds()<until){
        if((*port&XHCI_PORT_ENABLED)!=XHCI_PORT_ENABLED)return B_ABSENT;
        __asm__ volatile("pause");
    }
    vendor_port_write1413(port,XHCI_LINK_U0);
    unsigned result=vendor_port_wait1413(port,XHCI_LINK_U0);
    if(!result){
        doorbell[d->slot]=1;
        if(d->endpoint)doorbell[d->slot]=d->endpoint;
        if(d->out_endpoint)doorbell[d->slot]=d->out_endpoint;
    }
    return result;
}

static unsigned vendor_port_suspend1413(device *d,volatile uint32_t *port){
    uint32_t status=*port;
    if((status&XHCI_PORT_ENABLED)!=XHCI_PORT_ENABLED)return B_ABSENT;
    unsigned link=vendor_port_link1413(status);
    if(link==XHCI_LINK_U3)return B_OK;
    if(link!=XHCI_LINK_U0||bulk_waiting||d->vendor_transfer.trb)return B_IO;
    const unsigned endpoints[]={d->out_endpoint,d->endpoint,1};
    for(unsigned i=0;i<sizeof(endpoints)/sizeof(endpoints[0]);++i){
        unsigned endpoint=endpoints[i];
        if(!endpoint)continue;
        volatile const uint32_t *ctx=context(d->output,endpoint);
        unsigned state=*ctx&7u;
        if(state==3)continue;
        if(state!=1||!command(0,(15u<<10)|(endpoint<<16)|(1u<<23)|(d->slot<<24))){
            d->dead=1;
            return B_IO;
        }
    }
    if((*port&XHCI_PORT_ENABLED)!=XHCI_PORT_ENABLED)return B_ABSENT;
    vendor_port_write1413(port,XHCI_LINK_U3);
    unsigned result=vendor_port_wait1413(port,XHCI_LINK_U3);
    if(result==B_TIMEOUT)d->dead=1;
    return result;
}

unsigned usb_vendor_link1413(unsigned index,unsigned generation,unsigned operation,unsigned *state){
    device *d=usb_vendor_current1413(index,generation);
    if(!d)return B_ABSENT;
    if(d->parent!=USB_MAX_DEVICES||(d->speed!=1&&d->speed!=3))return B_UNSUPPORTED;
    volatile uint32_t *port=op+0x100+(d->port-1)*4;
    switch(operation){
    case W8_USB_INTERFACE_LINK_STATE1413:{
        uint32_t status=*port;
        if((status&XHCI_PORT_ENABLED)!=XHCI_PORT_ENABLED)return B_ABSENT;
        *state=vendor_port_link1413(status);
        return B_OK;
    }
    case W8_USB_INTERFACE_SUSPEND1413:return vendor_port_suspend1413(d,port);
    case W8_USB_INTERFACE_RESUME1413:return vendor_port_resume1413(d,port);
    default:return B_DENIED;
    }
}

unsigned usb_vendor_descriptors1413(unsigned index,unsigned generation,w8_usb_descriptors1413 *descriptors){
    device *d=usb_vendor_current1413(index,generation);
    if(!d)return B_ABSENT;
    *descriptors=d->descriptors;
    descriptors->high_speed=d->speed==3;
    return B_OK;
}

unsigned usb_vendor_pipes1413(unsigned index,unsigned generation,w8_usb_bulk_pipes1413 *pipes){
    device *d=usb_vendor_current1413(index,generation);
    if(!d)return B_ABSENT;
    if(!d->endpoint||!d->out_endpoint)return B_UNSUPPORTED;
    *pipes=(w8_usb_bulk_pipes1413){.input=(uint8_t)(128+d->endpoint/2),.output=(uint8_t)(d->out_endpoint/2)};
    return B_OK;
}

/* The endpoint owns its TD until both stop and dequeue commands complete. */
static unsigned vendor_retire_td1413(device *d,ring *transfer_ring,unsigned endpoint){
    if(!usb_root_present(d))return 0;
    uint64_t flags;
    __asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");
    unsigned selector=(endpoint<<16)|(d->slot<<24);
    unsigned stopped=command(0,(15u<<10)|selector);
    if(stopped){
        if(transfer_ring->index==255){
            transfer_ring->index=0;
            transfer_ring->cycle^=1;
        }
        uint64_t next=(uint64_t)(uintptr_t)&transfer_ring->base[transfer_ring->index]|transfer_ring->cycle;
        stopped=command(next,(16u<<10)|selector);
    }
    if(flags&512)__asm__ volatile("sti":::"memory");
    return stopped;
}

unsigned usb_vendor_async1413(unsigned index,unsigned generation,unsigned operation,
                              unsigned endpoint,void *buffer,unsigned length,unsigned *transferred){
    if(index>=device_count)return B_ABSENT;
    device *d=&devices[index];
    if(d->generation!=generation||d->kind!=USB_VENDOR_INTERFACE1413||!d->slot)return B_ABSENT;
    if(operation==W8_USB_INTERFACE_BULK_BEGIN1413){
        if(!usb_vendor_current1413(index,generation))return B_ABSENT;
        if(d->vendor_transfer.trb)return USB_VENDOR_BUSY1413;
        unsigned input=!!(endpoint&128),selected=input?d->endpoint:d->out_endpoint;
        if(!selected)return B_UNSUPPORTED;
        if(endpoint!=selected/2+(input?128:0)||!length||length>W8_USB_BULK_MAX1413)return B_DENIED;
        if(d->parent==USB_MAX_DEVICES){
            unsigned status=vendor_port_resume1413(d,op+0x100+(d->port-1)*4);
            if(status)return status;
        }
        if(!wdm1413_remove_acquire(&d->transfer_lifetime))return B_ABSENT;
        if(!input)memcpy((void *)(uintptr_t)d->data,buffer,length);
        d->vendor_transfer.endpoint=selected;
        d->vendor_transfer.length=length;
        d->vendor_transfer.completion=d->vendor_transfer.remaining=0;
        d->vendor_transfer.deadline=m3_clock_ticks()+200;
        ring *transfer_ring=input?&d->interrupt:&d->bulk_out;
        d->vendor_transfer.trb=push(transfer_ring,d->data,length,(1u<<10)|(1u<<5)|(1u<<2));
        __asm__ volatile("mfence":::"memory");
        doorbell[d->slot]=selected;
        serial_text("M1413_USB_TD_SUBMITTED\n");
        return USB_VENDOR_PENDING1413;
    }
    if(!d->vendor_transfer.trb)return B_ABSENT;
    unsigned selected=d->vendor_transfer.endpoint,input=selected&1;
    unsigned cancel=operation==W8_USB_INTERFACE_BULK_CANCEL1413;
    if(!cancel&&(endpoint!=selected/2+(input?128:0)||length!=d->vendor_transfer.length))return B_DENIED;
    consume();
    unsigned completion=d->vendor_transfer.completion,remaining=d->vendor_transfer.remaining;
    unsigned status=B_OK;
    if(!usb_root_present(d)){
        /* The port worker disables the slot before freeing its DMA pages. */
        d->dead=1;
        status=B_ABSENT;
    }else if(!completion){
        if(!cancel&&m3_clock_ticks()<d->vendor_transfer.deadline)return USB_VENDOR_PENDING1413;
        ring *transfer_ring=input?&d->interrupt:&d->bulk_out;
        if(!vendor_retire_td1413(d,transfer_ring,selected)){
            d->dead=1;
            status=B_IO;
        }else{
            status=cancel?USB_VENDOR_CANCELLED1413:B_TIMEOUT;
            if(cancel)serial_text("M1413_USB_TD_CANCELLED\n");
        }
    }else if((completion!=1&&completion!=13)||remaining>d->vendor_transfer.length||(!input&&remaining)){
        d->dead=1;
        status=B_IO;
    }else if(cancel&&transferred){
        return USB_VENDOR_BUSY1413;
    }else if(!cancel){
        *transferred=d->vendor_transfer.length-remaining;
        if(input&&*transferred)memcpy(buffer,(const void *)(uintptr_t)d->data,*transferred);
    }
    d->vendor_transfer.trb=0;
    (void)wdm1413_remove_release(&d->transfer_lifetime);
    return status;
}

unsigned usb_vendor_bulk1413(unsigned index,unsigned generation,unsigned endpoint,void *buffer,
                             unsigned length,unsigned *transferred){
    device *d=usb_vendor_current1413(index,generation);
    if(!d)return B_ABSENT;
    if(d->vendor_transfer.trb)return USB_VENDOR_BUSY1413;
    unsigned input=!!(endpoint&128);
    unsigned selected=input?d->endpoint:d->out_endpoint;
    if(!selected)return B_UNSUPPORTED;
    if(endpoint!=selected/2+(input?128:0)||!length||length>W8_USB_BULK_MAX1413)return B_DENIED;
    if(d->parent==USB_MAX_DEVICES){
        unsigned power=vendor_port_resume1413(d,op+0x100+(d->port-1)*4);
        if(power)return power;
    }
    void *bounce=(void *)(uintptr_t)d->data;
    if(!input)memcpy(bounce,buffer,length);
    ring *transfer_ring=input?&d->interrupt:&d->bulk_out;
    unsigned status=bulk_endpoint(d,transfer_ring,selected,d->data,length,input,transferred);
    if(status){
        if(status!=B_TIMEOUT||!vendor_retire_td1413(d,transfer_ring,selected)){
            /* An unresolved TD can still own the ring and bounce page until Disable Slot. */
            d->dead=1;
        }
        return status;
    }
    if(input)memcpy(buffer,bounce,*transferred);
    return B_OK;
}

unsigned usb_interface_snapshot1413(unsigned index,usb_interface1413 *snapshot){
    if(index>=device_count)return 0;
    const device *d=devices+index;
    if(!d->slot||d->dead||!d->kind)return 0;
    snapshot->generation=d->generation;
    snapshot->vendor=d->kind==USB_VENDOR_INTERFACE1413;
    snapshot->identity=d->identity;
    snapshot->identity.controller_bdf=controller_bdf;
    snapshot->identity.port=d->port;
    snapshot->identity.route=d->route;
    snapshot->identity.boot_protocol=(uint8_t)(d->kind==USB_VENDOR_INTERFACE1413?0:d->kind);
    return 1;
}
#endif
usb10_info usb10_current(void){usb10_info s={.active=active,.bdf=controller_bdf,.status=initialization_status,.pages=dma_pages,.keys=key_events,.motion=mouse_events};for(unsigned i=0;i<device_count;++i){device*d=&devices[i];if(!d->slot||d->dead)continue;s.keyboards+=d->kind==1;s.mice+=d->kind==2;s.disks+=d->kind==3;s.hubs+=d->kind==9;}return s;}
unsigned usb10_eject(unsigned disk,unsigned token){
 device*d=mass_current10(token);if(!d||d->storage_index!=disk)return B_ABSENT;
 const storage_disk*r=storage_get(disk);if(r&&storage_writable(r)&&mass_flush10(token))return B_IO;
 unsigned index=(unsigned)(d-devices),parent=d->parent,port=d->port,child=d->hub_port;release_tree(index);if(devices[index].slot)return B_IO;
 if(parent<USB_MAX_DEVICES)devices[parent].rejected_children|=1u<<child;else rejected_ports|=1u<<(port-1);
 serial_text("M10_USB_SAFE_TO_REMOVE\n");return B_OK;
}
#endif
