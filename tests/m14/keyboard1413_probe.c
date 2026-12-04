/* Reuse the native keyboard caller after checking a previously empty message queue. */
#include <stdint.h>

#define entry chord_entry
#include "chords146_native.c"
#undef entry

typedef struct {uint64_t handle;uint32_t type,reserved;} raw_device;
typedef struct {uint32_t size,type,details[6];} raw_info;
__declspec(dllimport) unsigned GetRawInputDeviceList(raw_device *,unsigned *,unsigned);
__declspec(dllimport) unsigned GetRawInputDeviceInfoW(uint64_t,unsigned,void *,unsigned *);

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
    say("M1413_RAW_INPUT_DEVICE_INFO_PASS\n");
    chord_entry();
}
