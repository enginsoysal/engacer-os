#ifndef ENGINE_MSI_FILES147_H
#define ENGINE_MSI_FILES147_H
#include "msi-journal147.h"
#include "cab147.h"
#include "appx-archive1412.h"
unsigned msif_stage_appx1412(const appx_install_plan1412*,msij147*,const void*,unsigned,
                             void*,size_t);
unsigned msif_repair_appx1412(const appx_install_plan1412*,const msij147*,const void*,unsigned,
                              void*,size_t,const uint8_t[32]);
unsigned msif_update_appx1412(const appx_install_plan1412*,const msij147*,msij147*,const void*,
                              unsigned,void*,size_t,const uint8_t[32]);
unsigned msif_promote_appx1412(const msij147*);
unsigned msif_stage147(msia_plan147*,msij147*,const void*,unsigned);
unsigned msif_check_patch_base1412(const msia_plan147*,const msij147*,const char*,char[256]);
unsigned msif_stage_patch1412(const cab147_archive*,const win_tx_file147*,uint8_t *const[256],const void*,
                              unsigned,const msij147*,msij147*);
unsigned msif_patch_target1412(const msia_plan147*,const msij147*,const char*,unsigned*,const win_tx_file147**);
unsigned msif_repair_patch_files1412(const cab147_archive*,const win_tx_file147*,uint8_t *const[256]);
unsigned msif_maintain1410(msia_plan147 *,const msij147 *,const void *,unsigned,const uint8_t[256]);
unsigned msif_promote147(const msia_plan147*);
unsigned msif_hash147(const char*,uint64_t,uint8_t[32]);
unsigned msif_directories1412(const msij147 *,unsigned);
unsigned msif_verify147(const msij147*);
unsigned msif_directory147(const char*);
#endif
