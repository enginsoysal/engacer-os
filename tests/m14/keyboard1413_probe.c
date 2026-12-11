/* Reuse the native keyboard caller after checking a previously empty message queue. */
#include <stdint.h>
#ifdef TEST_USB_INTERFACE
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
#endif

#ifndef TEST_MOUSE_X
#define TEST_MOUSE_X 3
#endif
#ifndef TEST_MOUSE_Y
#define TEST_MOUSE_Y (-2)
#endif

#define TEST_RAW_KEYBOARD
static void raw_register_probe(uint64_t);
static void raw_data_probe(int64_t);
#define entry chord_entry
#include "chords146_native.c"
#undef entry

typedef struct {uint64_t handle;uint32_t type,reserved;} raw_device;
typedef struct {uint32_t size,type,details[6];} raw_info;
__declspec(dllimport) unsigned GetRawInputDeviceList(raw_device *,unsigned *,unsigned);
__declspec(dllimport) unsigned GetRawInputDeviceInfoW(uint64_t,unsigned,void *,unsigned *);

__declspec(dllimport) int RegisterRawInputDevices(const void *,unsigned,unsigned);
__declspec(dllimport) unsigned GetRawInputData(uint64_t,unsigned,void *,unsigned *,unsigned);

static void raw_register_probe(uint64_t window){
    struct {uint16_t page,usage;uint32_t flags;uint64_t window;} request[2]={{1,6,0,window},{1,2,0,window}};
    check(RegisterRawInputDevices(request,2,sizeof(*request)),"Raw Input registration failed");
}

static void raw_data_probe(int64_t token){
    union {
        struct {uint32_t type,size;uint64_t device,wparam;uint16_t scan,flags,reserved,key;
                uint32_t message,extra;} keyboard;
        struct {uint32_t type,size;uint64_t device,wparam;uint16_t flags,reserved,button_flags,button_data;
                uint32_t buttons;int32_t x,y;uint32_t extra;} mouse;
    } report;
    unsigned bytes=0;
    check(!GetRawInputData((uint64_t)token,0x10000003,0,&bytes,24)&&
          (bytes==sizeof(report.keyboard)||bytes==sizeof(report.mouse)),
          "unexpected raw input packet size");
    check(GetRawInputData((uint64_t)token,0x10000003,&report,&bytes,24)==bytes&&report.keyboard.device,
          "raw input packet rejected");
    if(report.keyboard.type==1){
        check(bytes==sizeof(report.keyboard)&&report.keyboard.scan,"raw keyboard packet malformed");
        if(report.keyboard.key=='C'&&report.keyboard.message==0x100&&report.keyboard.scan==0x2e)
            say("M1413_RAW_KEYBOARD_PACKET_PASS\n");
    }else{
        check(!report.mouse.type&&bytes==sizeof(report.mouse),"raw mouse packet malformed");
        if(!report.mouse.flags&&report.mouse.x==TEST_MOUSE_X&&report.mouse.y==TEST_MOUSE_Y)
            say("M1413_RAW_MOUSE_PACKET_PASS\n");
        if(report.mouse.button_flags&0x10)say("M1413_RAW_MOUSE_MIDDLE_DOWN\n");
        if(report.mouse.button_flags&0x20)say("M1413_RAW_MOUSE_MIDDLE_UP\n");
        if((report.mouse.button_flags&0x400)&&report.mouse.button_data==120)
            say("M1413_RAW_MOUSE_WHEEL_PASS\n");
    }
}

#ifdef TEST_RAW_HOTPLUG
__declspec(dllimport) void Sleep(unsigned);

#ifdef TEST_USB_INTERFACE
static int64_t usb_interface(unsigned operation,uint64_t token,w8_usb_interface1413 *out,unsigned length){
    register uint64_t fourth __asm__("r10") = length;
    register uint64_t fifth __asm__("r8") = 0;
    uint64_t call=W8_SYS_USB_INTERFACE1413;
    __asm__ volatile("int $0x80" : "+a"(call)
                     : "D"((uint64_t)operation),"S"(token),"d"((uintptr_t)out),
                       "r"(fourth),"r"(fifth) : "memory","rcx","r11");
    return (int64_t)call;
}

static void check_usb_interface(uint64_t session,unsigned protocol,uint64_t serial){
    w8_usb_interface1413 identity;
    check(!usb_interface(W8_USB_INTERFACE_QUERY1413,session,&identity,sizeof(identity)),
          "USB interface query failed");
    check(identity.vendor==0x0627&&identity.product==1&&!identity.revision&&
          !identity.interface_number&&identity.interface_count==1&&identity.boot_protocol==protocol,
          "USB interface identity differed from the QEMU descriptor");
    check(identity.port&&!identity.route&&identity.serial_units==16,"USB identity lacked the serial or root port");
    static const char digits[]="0123456789abcdef";
    for(unsigned i=0;i<16;++i)
        check(identity.serial[i]==(uint16_t)digits[(serial>>(60-4*i))&15u],
              "USB serial differed from the configured QEMU device");
    check(usb_interface(W8_USB_INTERFACE_QUERY1413,session^(UINT64_C(1)<<32),
                        &identity,sizeof(identity))==-6,"USB interface accepted a foreign session");
    check(usb_interface(W8_USB_INTERFACE_QUERY1413,session,&identity,sizeof(identity)-1)==-87,
          "USB interface accepted a short output");
}
#endif

static unsigned wait_devices(raw_device *devices,unsigned expected){
    for(unsigned attempt=0;attempt<500;++attempt){
        unsigned count=4;
        unsigned found=GetRawInputDeviceList(devices,&count,sizeof(raw_device));
        if(found==expected)return 1;
        Sleep(10);
    }
    return 0;
}
#endif

void entry(void){
    check(GetKeyState(0x11)==0,"new queue observed Control before receiving input");
    say("M1413_PRIVATE_KEY_QUEUE_PASS\n");
    raw_device devices[4];
    unsigned count=0;
    check(!GetRawInputDeviceList(0,&count,sizeof(raw_device))&&count==2,
          "unexpected USB Raw Input device count");
    count=1;
    check(GetRawInputDeviceList(devices,&count,sizeof(raw_device))==(unsigned)-1&&count==2,
          "short Raw Input list was not rejected");
    check(GetRawInputDeviceList(devices,&count,sizeof(raw_device))==2,
          "cannot enumerate Raw Input devices");
    unsigned types=0;
    for(unsigned i=0;i<count;++i){
        raw_info info={.size=sizeof(info)};
        unsigned bytes=0;
        check(!GetRawInputDeviceInfoW(devices[i].handle,0x2000000b,0,&bytes)&&bytes==sizeof(info),
              "unexpected Raw Input information size");
        check(GetRawInputDeviceInfoW(devices[i].handle,0x2000000b,&info,&bytes)==sizeof(info)&&
              info.type==devices[i].type&&info.type<2,
              "cannot query Raw Input device type");
        types|=1u<<info.type;
        check(GetRawInputDeviceInfoW(devices[i].handle^(UINT64_C(1)<<32),0x2000000b,&info,&bytes)==(unsigned)-1,
              "foreign process token accepted by Raw Input");
    }
    check(types==3,"USB keyboard and mouse were not both listed");
#ifdef TEST_RAW_HOTPLUG
    uint64_t mouse=devices[devices[0].type==0?0:1].handle;
    uint64_t keyboard=devices[devices[0].type==1?0:1].handle;
#ifdef TEST_USB_INTERFACE
    int64_t key_session=usb_interface(W8_USB_INTERFACE_OPEN1413,keyboard,0,0);
    check(key_session>0,"USB keyboard bind failed");
    check_usb_interface((uint64_t)key_session,1,TEST_USB_SERIAL_0);
    check(usb_interface(W8_USB_INTERFACE_OPEN1413,mouse,0,0)==-170,
          "second bind silently replaced the live interface");
    check(!usb_interface(W8_USB_INTERFACE_CLOSE1413,(uint64_t)key_session,0,0),
          "USB keyboard close failed");
    int64_t mouse_session=usb_interface(W8_USB_INTERFACE_OPEN1413,mouse,0,0);
    check(mouse_session>0&&mouse_session!=key_session,"USB mouse bind failed");
    check_usb_interface((uint64_t)mouse_session,2,TEST_USB_SERIAL_1);
    say("M1413_USB_INTERFACE_DESCRIPTOR_PASS\n");
#endif
#endif
    say("M1413_RAW_INPUT_DEVICE_INFO_PASS\n");
#ifdef TEST_RAW_HOTPLUG
    check(wait_devices(devices,1)&&devices[0].handle==keyboard,"USB mouse did not detach independently");
    raw_info stale={.size=sizeof(stale)};
    unsigned bytes=sizeof(stale);
    check(GetRawInputDeviceInfoW(mouse,0x2000000b,&stale,&bytes)==(unsigned)-1,
          "disconnected Raw Input handle remained valid");
#ifdef TEST_USB_INTERFACE
    w8_usb_interface1413 removed;
    check(usb_interface(W8_USB_INTERFACE_QUERY1413,(uint64_t)mouse_session,&removed,sizeof(removed))==-6,
          "removed USB interface remained queryable");
#endif
    say("M1413_RAW_MOUSE_DISCONNECTED_PASS\n");
    check(wait_devices(devices,2),"USB mouse did not reconnect");
    uint64_t replacement=devices[devices[0].type==0?0:1].handle;
    bytes=sizeof(stale);
    check(replacement!=mouse&&GetRawInputDeviceInfoW(mouse,0x2000000b,&stale,&bytes)==(unsigned)-1,
          "old Raw Input handle accepted after reconnect");
    bytes=sizeof(stale);
    check(GetRawInputDeviceInfoW(replacement,0x2000000b,&stale,&bytes)==sizeof(stale)&&!stale.type,
          "replacement Raw Input handle rejected");
#ifdef TEST_USB_INTERFACE
    check(usb_interface(W8_USB_INTERFACE_QUERY1413,(uint64_t)mouse_session,&removed,sizeof(removed))==-6,
          "replacement revived stale USB session");
    check(usb_interface(W8_USB_INTERFACE_OPEN1413,mouse,0,0)==-6,"stale USB token reopened");
    int64_t new_session=usb_interface(W8_USB_INTERFACE_OPEN1413,replacement,0,0);
    check(new_session>0&&new_session!=mouse_session,"replacement USB bind failed");
    check_usb_interface((uint64_t)new_session,2,TEST_USB_SERIAL_2);
    check(!usb_interface(W8_USB_INTERFACE_CLOSE1413,(uint64_t)new_session,0,0),
          "replacement USB interface close failed");
    say("M1413_USB_INTERFACE_GENERATION_PASS\n");
#endif
    say("M1413_RAW_MOUSE_RECONNECTED_PASS\n");
#endif
    chord_entry();
}
