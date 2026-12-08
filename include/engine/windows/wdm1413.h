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
        struct {
            uint64_t provider_id,data_path;
            uint32_t buffer_size,reserved_alignment;
            uint64_t buffer;
        } wmi;
        struct {
            uint32_t system_context, reserved_context_alignment;
            uint32_t type, reserved_type_alignment;
            uint32_t state, reserved_state_alignment;
            uint32_t shutdown_type, reserved_shutdown_alignment;
        } power;
        uint64_t reserved_parameters[4];
    } parameters;
    uint64_t device_object, file_object, completion_routine, context;
} wdm1413_io_stack;

typedef struct {
    int16_t type;
    uint16_t size;
    uint32_t reserved_alignment;
    uint64_t mdl_address;
    uint32_t flags, private_system_wake; /* Host metadata in ABI padding. */
    uint64_t system_buffer;
    uint64_t reserved_thread_list[2];
    wdm1413_io_status io_status;
    int8_t requestor_mode;
    uint8_t pending_returned;
    int8_t stack_count, current_location;
    uint8_t cancel, cancel_irql;
    uint8_t reserved_completion_state[34];
    uint64_t cancel_routine, user_buffer;
    uint64_t reserved_tail[8],current_stack,original_file_object,reserved_tail_end;
} wdm1413_irp;

/* Guest-visible driver, device and MDL headers. Reserved regions are opaque
   until their corresponding runtime contracts are implemented. */
typedef struct {
    uint8_t format_id[16];
    uint32_t property_id;
} wdm1413_property_key;

typedef struct wdm1413_list_entry {
    struct wdm1413_list_entry *next,*previous;
} wdm1413_list_entry;
_Static_assert(sizeof(wdm1413_list_entry)==16,"Windows x64 doubly linked list entry");

typedef struct {
    uint16_t length,maximum_length;
    uint32_t reserved_alignment;
    uint64_t buffer;
} wdm1413_unicode_string;

typedef struct {
    int16_t type;
    uint16_t size;
    uint32_t alignment;
    uint64_t device_object, reserved_vpb, fs_context, fs_context2;
    uint64_t reserved_cache[2];
    int32_t final_status;
    uint32_t reserved_alignment;
    uint64_t reserved_related_file;
    uint8_t reserved_access[8];
    uint32_t flags, reserved_padding;
    wdm1413_unicode_string name;
    uint64_t reserved_tail[14];
} wdm1413_file_object;

_Static_assert(sizeof(wdm1413_file_object)==0xd8,"Windows x64 file object size");
_Static_assert(offsetof(wdm1413_file_object,fs_context)==0x18,"Windows x64 file context offset");
_Static_assert(offsetof(wdm1413_file_object,name)==0x58,"Windows x64 file name offset");


typedef struct {
    int16_t type,size;
    uint32_t reserved_align;
    uint64_t device_object;
    uint32_t flags,reserved_flags_align;
    uint64_t driver_start;
    uint32_t driver_size,reserved_size_align;
    uint64_t driver_section,driver_extension;
    wdm1413_unicode_string driver_name;
    uint64_t hardware_database,fast_io_dispatch,driver_init,driver_start_io,driver_unload;
    uint64_t major_function[28];
} wdm1413_driver_object;

typedef struct {
    int16_t type;
    uint16_t size;
    int32_t reference_count;
    uint64_t driver_object,next_device,attached_device,current_irp,timer;
    uint32_t flags,characteristics;
    uint64_t vpb,device_extension;
    uint32_t device_type;
    int8_t stack_size;
    uint8_t reserved_stack_align[3];
    uint64_t reserved_queue[9];
    uint32_t alignment_requirement,reserved_align;
    uint64_t reserved_dispatch_state[14];
    uint64_t security_descriptor;
    uint64_t reserved_device_lock[3];
    uint16_t sector_size,reserved_sector;
    uint32_t reserved_extension_align;
    uint64_t device_object_extension,reserved;
} __attribute__((aligned(16))) wdm1413_device_object;

typedef struct {
    uint64_t next;
    int16_t size,flags;
    uint32_t reserved_alignment;
    uint64_t process,mapped_system_va,start_va;
    uint32_t byte_count,byte_offset;
} wdm1413_mdl;

typedef struct {
    union {
        struct { uint8_t removed,reserved[3]; int32_t io_count; };
        uint64_t state;
    };
    uint64_t reserved_remove_event[3];
} wdm1413_remove_lock;

/* x64 FAST_MUTEX fields used by the private driver synchronization adapter. */
typedef struct {
    int32_t count;
    uint32_t reserved_alignment;
    uint64_t owner;
} wdm1413_fast_mutex_state;

static inline unsigned wdm1413_fast_mutex_try(wdm1413_fast_mutex_state *lock,uint64_t thread){
    int32_t expected=1;
    if(!__atomic_compare_exchange_n(&lock->count,&expected,0,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))
        return 0;
    __atomic_store_n(&lock->owner,thread,__ATOMIC_RELAXED);
    return 1;
}

static inline unsigned wdm1413_fast_mutex_release(wdm1413_fast_mutex_state *lock,uint64_t thread){
    if(__atomic_load_n(&lock->owner,__ATOMIC_RELAXED)!=thread||
       __atomic_load_n(&lock->count,__ATOMIC_RELAXED)!=0)return 0;
    __atomic_store_n(&lock->owner,0,__ATOMIC_RELAXED);
    __atomic_store_n(&lock->count,1,__ATOMIC_RELEASE);
    return 1;
}

/* An owner reference keeps the object alive until removal closes admission. */
static inline void wdm1413_remove_init(wdm1413_remove_lock *lock){
    __atomic_store_n(&lock->state,UINT64_C(1)<<32,__ATOMIC_RELEASE);
}

static inline unsigned wdm1413_remove_acquire(wdm1413_remove_lock *lock){
    uint64_t state=__atomic_load_n(&lock->state,__ATOMIC_ACQUIRE);
    do{
        if((state&1)||!(state>>32)||(state>>32)>=INT32_MAX)return 0;
    }while(!__atomic_compare_exchange_n(&lock->state,&state,state+(UINT64_C(1)<<32),
                                        1,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
    return 1;
}

static inline unsigned wdm1413_remove_release(wdm1413_remove_lock *lock){
    uint64_t state=__atomic_load_n(&lock->state,__ATOMIC_ACQUIRE),next;
    do{
        if((state>>32)<=((state&1)?0u:1u))return 0;
        next=state-(UINT64_C(1)<<32);
    }while(!__atomic_compare_exchange_n(&lock->state,&state,next,1,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
    return next==1;
}

static inline unsigned wdm1413_remove_close(wdm1413_remove_lock *lock,unsigned release_caller){
    uint64_t state=__atomic_load_n(&lock->state,__ATOMIC_ACQUIRE),next;
    do{
        unsigned count=(unsigned)(state>>32);
        if(state&1){
            if(!release_caller||!count)return state==1;
            --count;
        }else if(count){
            --count; /* Drop the initial owner reference. */
            if(release_caller&&count)--count;
        }
        next=((uint64_t)count<<32)|1;
    }while(!__atomic_compare_exchange_n(&lock->state,&state,next,1,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
    return next==1;
}

static inline unsigned wdm1413_remove_begin(wdm1413_remove_lock *lock){
    return wdm1413_remove_close(lock,0);
}

_Static_assert(sizeof(wdm1413_unicode_string)==16,"x64 UNICODE_STRING size");
_Static_assert(sizeof(wdm1413_driver_object)==336,"x64 DRIVER_OBJECT size");
_Static_assert(offsetof(wdm1413_driver_object,device_object)==8,"x64 DRIVER_OBJECT.DeviceObject");
_Static_assert(offsetof(wdm1413_driver_object,driver_name)==56,"x64 DRIVER_OBJECT.DriverName");
_Static_assert(offsetof(wdm1413_driver_object,driver_init)==88,"x64 DRIVER_OBJECT.DriverInit");
_Static_assert(offsetof(wdm1413_driver_object,driver_unload)==104,"x64 DRIVER_OBJECT.DriverUnload");
_Static_assert(offsetof(wdm1413_driver_object,major_function)==112,"x64 DRIVER_OBJECT.MajorFunction");
_Static_assert(sizeof(wdm1413_device_object)==336,"x64 DEVICE_OBJECT size");
_Static_assert(offsetof(wdm1413_device_object,current_irp)==32,"x64 DEVICE_OBJECT.CurrentIrp");
_Static_assert(offsetof(wdm1413_device_object,device_extension)==64,"x64 DEVICE_OBJECT.DeviceExtension");
_Static_assert(offsetof(wdm1413_device_object,stack_size)==76,"x64 DEVICE_OBJECT.StackSize");
_Static_assert(offsetof(wdm1413_device_object,alignment_requirement)==152,"x64 DEVICE_OBJECT.AlignmentRequirement");
_Static_assert(offsetof(wdm1413_device_object,security_descriptor)==272,"x64 DEVICE_OBJECT.SecurityDescriptor");
_Static_assert(offsetof(wdm1413_device_object,device_object_extension)==312,"x64 DEVICE_OBJECT.DeviceObjectExtension");
_Static_assert(sizeof(wdm1413_mdl)==48,"x64 MDL header size");
_Static_assert(offsetof(wdm1413_mdl,mapped_system_va)==24,"x64 MDL.MappedSystemVa");
_Static_assert(offsetof(wdm1413_mdl,byte_count)==40,"x64 MDL.ByteCount");
_Static_assert(offsetof(wdm1413_mdl,byte_offset)==44,"x64 MDL.ByteOffset");
_Static_assert(sizeof(wdm1413_remove_lock)==32,"x64 IO_REMOVE_LOCK size");
_Static_assert(offsetof(wdm1413_remove_lock,io_count)==4,"x64 IO_REMOVE_LOCK.IoCount");

_Static_assert(sizeof(wdm1413_io_status) == 16, "x64 IO_STATUS_BLOCK size");
_Static_assert(offsetof(wdm1413_io_status, information) == 8, "x64 IO_STATUS_BLOCK.Information");
_Static_assert(sizeof(wdm1413_io_stack) == 72, "x64 IO_STACK_LOCATION size");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control) == 8, "x64 I/O parameters");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control.input_length) == 16, "x64 control input length");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control.code) == 24, "x64 control code");
_Static_assert(offsetof(wdm1413_io_stack, parameters.device_control.type3_input_buffer) == 32, "x64 control buffer");
_Static_assert(offsetof(wdm1413_io_stack, parameters.wmi.buffer_size)==24,"x64 WMI buffer size");
_Static_assert(offsetof(wdm1413_io_stack, parameters.wmi.buffer)==32,"x64 WMI buffer");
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
_Static_assert(offsetof(wdm1413_irp,current_stack)==184,"x64 IRP.Tail.Overlay.CurrentStackLocation");

#endif
