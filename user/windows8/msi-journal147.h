#ifndef ENGINE_MSI_JOURNAL147_H
#define ENGINE_MSI_JOURNAL147_H
#include "msi-plan147.h"
#include <engine/wintxn147.h>
typedef struct {uint8_t*data;unsigned bytes,capacity;} msij147;
msij147 *msij_create_bundle1412(const char *root,const char *code,const char *alias,
                               const char *name,const char *version,const char *publisher,
                               const uint8_t digest[32],const char *upgrade);
msij147 *msij_create147(const msia_plan147*);
void msij_close147(msij147*);
unsigned msij_append147(msij147*,unsigned,const void*,unsigned);
unsigned msij_file147(msij147*,unsigned,const char*,uint64_t,const uint8_t[32],unsigned);
unsigned msij_properties147(msij147*,const msip_session147*);
unsigned msij_seal147(msij147*);
unsigned msij_prepare_patch1412(const msij147*,const win_tx_file147*,
                                const win_tx_file147*,unsigned,msij147**);
unsigned msij_write147(msij147*,const char*);
msij147 *msij_read147(const char*,const char*,const char*);
/* Restore the exact original selection before recosting for removal/recovery.
 * Allocation/validation failure leaves the caller's entire session unchanged. */
unsigned msij_restore147(const msij147*,msia_plan147*);
#endif
