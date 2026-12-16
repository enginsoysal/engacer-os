#ifndef ENGINE_MSI_REGISTRY147_H
#define ENGINE_MSI_REGISTRY147_H
#include "msi-journal147.h"
unsigned msireg_appsearch147(msia_plan147*,unsigned read_registry,unsigned read_directory_properties);
unsigned msireg_snapshot147(msia_plan147*,msij147*);
enum {MSIREG_VALUES1412=1, MSIREG_ENVIRONMENT1412=2, MSIREG_SERVICE147=4};
unsigned msireg_control147(msia_plan147*,unsigned);
unsigned msireg_services147(msia_plan147*,msij147*);
unsigned msireg_environment1412(msia_plan147*,msij147*);
unsigned msireg_effects1412(const msij147*);
unsigned msireg_apply_effects1412(const msij147*,unsigned);
unsigned msireg_undo_effects1412(const msij147*,unsigned,unsigned);
unsigned msireg_check_conflicts1412(const msij147*);
unsigned msireg_verify1412(const msij147*);
unsigned msireg_apply147(const msij147*);
unsigned msireg_undo147(const msij147*);
#endif
