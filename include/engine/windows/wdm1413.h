#ifndef ENGINE_WINDOWS_WDM1413_H
#define ENGINE_WINDOWS_WDM1413_H

#include <stddef.h>
#include <stdint.h>

/* Layouts for the x64 request boundary. Address fields are guest values. */
typedef struct {
    union {
        int32_t status;
        uint64_t pointer;
    } result;
    uint64_t information;
} wdm1413_io_status;

typedef struct {
    uint8_t major_function, minor_function, flags, control;
    uint32_t reserved_alignment;
    union {
        struct {
            uint32_t output_length, reserved_output_alignment;
            uint32_t input_length, reserved_input_alignment;
            uint32_t code, reserved_code_alignment;
            uint64_t type3_input_buffer;
        } device_control;
        uint64_t reserved_parameters[4];
    } parameters;
    uint64_t device_object, file_object, completion_routine, context;
} wdm1413_io_stack;

typedef struct {
    int16_t type;
    uint16_t size;
    uint32_t reserved_alignment;
    uint64_t mdl_address;
    uint32_t flags, reserved_flags_alignment;
    uint64_t system_buffer;
    uint64_t reserved_thread_list[2];
    wdm1413_io_status io_status;
    int8_t requestor_mode;
    uint8_t pending_returned;
    int8_t stack_count, current_location;
    uint8_t cancel, cancel_irql;
    uint8_t reserved_completion_state[34];
    uint64_t cancel_routine, user_buffer;
    uint64_t reserved_tail[11];
} wdm1413_irp;

_Static_assert(sizeof(wdm1413_io_status) == 16, "x64 IO_STATUS_BLOCK size");
_Static_assert(offsetof(wdm1413_io_status, information) == 8, "x64 IO_STATUS_BLOCK.Information");
_Static_assert(sizeof(wdm1413_io_stack) == 72, "x64 IO_STACK_LOCATION size");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control) == 8, "x64 I/O parameters");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control.input_length) == 16, "x64 control input length");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control.code) == 24, "x64 control code");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control.type3_input_buffer) == 32, "x64 control buffer");
_Static_assert(offsetof(wdm1413_io_stack, device_object) == 40, "x64 I/O device object");
_Static_assert(offsetof(wdm1413_io_stack, completion_routine) == 56, "x64 completion routine");
_Static_assert(sizeof(wdm1413_irp) == 208, "x64 IRP size");
_Static_assert(offsetof(wdm1413_irp, mdl_address) == 8, "x64 IRP.MdlAddress");
_Static_assert(offsetof(wdm1413_irp, system_buffer) == 24, "x64 IRP.AssociatedIrp.SystemBuffer");
_Static_assert(offsetof(wdm1413_irp, io_status) == 48, "x64 IRP.IoStatus");
_Static_assert(offsetof(wdm1413_irp, current_location) == 67, "x64 IRP.CurrentLocation");
_Static_assert(offsetof(wdm1413_irp, cancel) == 68, "x64 IRP.Cancel");
_Static_assert(offsetof(wdm1413_irp, cancel_routine) == 104, "x64 IRP.CancelRoutine");
_Static_assert(offsetof(wdm1413_irp, user_buffer) == 112, "x64 IRP.UserBuffer");

#endif
