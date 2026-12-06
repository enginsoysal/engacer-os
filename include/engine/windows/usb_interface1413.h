#ifndef ENGINE_WINDOWS_USB_INTERFACE1413_H
#define ENGINE_WINDOWS_USB_INTERFACE1413_H

#include <stdint.h>

enum { W8_USB_INTERFACE_OPEN1413, W8_USB_INTERFACE_QUERY1413, W8_USB_INTERFACE_CLOSE1413 };
typedef struct {
 uint16_t vendor,product,revision;
 uint8_t interface_number,boot_protocol;
} w8_usb_interface1413;
_Static_assert(sizeof(w8_usb_interface1413)==8,"USB interface snapshot ABI");

#endif
