#ifndef ENGINE_USB_DESCRIPTOR_H
#define ENGINE_USB_DESCRIPTOR_H

#include <stddef.h>
#include <stdint.h>

static inline unsigned usb_descriptor_length(const uint8_t *descriptor,size_t remaining){
 if(remaining<2)return 0;
 unsigned length=descriptor[0];
 return length>=2&&length<=remaining?length:0;
}

#endif
