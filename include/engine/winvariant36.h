#pragma once
/* Automation scalars, BSTR and borrowed BYREF payloads. Refuse owning
 * object and array values until the corresponding lifetime is supported. */
static unsigned variant_check36(unsigned vt){
 unsigned kind=vt&0xfffu;
 if((vt&0x9000u)||kind==15||(kind>23&&kind!=36)||(!kind&&(vt&0x6000u))||
    (kind==1&&(vt&0x6000u)))return 0x80020008u;
 if(vt&0x4000u)return 0;
 if((vt&0x2000u)||kind==9||kind==13||kind==36)return 0x80004001u;
 return 0;
}
