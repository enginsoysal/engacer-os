#ifndef ENGINE_WINDOWS_USB_INTERFACE1413_H
#define ENGINE_WINDOWS_USB_INTERFACE1413_H

#include <stdint.h>

enum { W8_USB_INTERFACE_OPEN1413, W8_USB_INTERFACE_QUERY1413, W8_USB_INTERFACE_CLOSE1413,
       W8_USB_INTERFACE_CURRENT1413, W8_USB_INTERFACE_LIST_VENDOR1413 };
enum { W8_USB_SERIAL_MAX1413=126 };
typedef struct {
 uint32_t controller_bdf,port,route;
 uint16_t vendor,product,revision;
 uint8_t interface_number,boot_protocol,interface_count,serial_units;
 uint16_t serial[W8_USB_SERIAL_MAX1413];
 uint16_t reserved;
} w8_usb_interface1413;
_Static_assert(sizeof(w8_usb_interface1413)==276,"USB interface snapshot ABI");

typedef struct {
 uint64_t device;
 w8_usb_interface1413 identity;
 uint32_t reserved;
} w8_usb_vendor_device1413;
_Static_assert(sizeof(w8_usb_vendor_device1413)==288,"USB vendor list ABI");

#endif
