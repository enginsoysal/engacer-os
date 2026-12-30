#ifndef ENGINE_WINDOWS_USB_INTERFACE1413_H
#define ENGINE_WINDOWS_USB_INTERFACE1413_H

#include <stdint.h>

enum { W8_USB_INTERFACE_OPEN1413, W8_USB_INTERFACE_QUERY1413, W8_USB_INTERFACE_CLOSE1413,
       W8_USB_INTERFACE_CURRENT1413, W8_USB_INTERFACE_LIST_VENDOR1413,
       W8_USB_INTERFACE_BULK_PIPES1413, W8_USB_INTERFACE_BULK1413,
       W8_USB_INTERFACE_LINK_STATE1413, W8_USB_INTERFACE_SUSPEND1413,
       W8_USB_INTERFACE_RESUME1413, W8_USB_INTERFACE_IDLE_TIMEOUT1413,
       W8_USB_INTERFACE_DRIPS_FLAGS1413, W8_USB_INTERFACE_DIRECTED_SUSPEND1413,
       W8_USB_INTERFACE_DESCRIPTORS1413, W8_USB_INTERFACE_BULK_BEGIN1413,
       W8_USB_INTERFACE_BULK_POLL1413, W8_USB_INTERFACE_BULK_CANCEL1413,
       W8_USB_INTERFACE_INSTANCE_LIST36 };
enum { W8_USB_DRIPS_SKIP_DEVICE1413=2 };
enum { W8_USB_LINK_ACTIVE1413=0, W8_USB_LINK_SUSPENDED1413=3 };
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

enum { W8_USB_DEVICE_DESCRIPTOR1413=18,W8_USB_CONFIGURATION_MAX1413=256 };
typedef struct {
 uint16_t configuration_length;
 uint8_t high_speed,reserved;
 uint8_t device[W8_USB_DEVICE_DESCRIPTOR1413],configuration[W8_USB_CONFIGURATION_MAX1413];
} w8_usb_descriptors1413;
_Static_assert(sizeof(w8_usb_descriptors1413)==278,"USB descriptor snapshot ABI");

enum { W8_USB_BULK_MAX1413=1024 };
typedef struct {
 uint8_t input,output;
 uint16_t reserved;
} w8_usb_bulk_pipes1413;
typedef struct {
 uint64_t buffer;
 uint32_t length,endpoint;
} w8_usb_bulk_request1413;
_Static_assert(sizeof(w8_usb_bulk_pipes1413)==4,"USB pipe addresses ABI");
_Static_assert(sizeof(w8_usb_bulk_request1413)==16,"USB bulk request ABI");

#endif
