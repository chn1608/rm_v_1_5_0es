#ifndef CHEN_APP_APP_H
#define CHEN_APP_APP_H
#include <stdbool.h>
#include "devices.h"
#include "params.h"
#include "safety.h"
#include "snapshot.h"

/* Application wiring: one owner for the device table, the safety state, the
 * parameter block and the tasks that consume them.
 *
 * V1.5.0ES: the self test no longer depends on link availability; a missing BLE,
 * PC link or LCD is a module-level condition, not a board failure. */
bool app_init(const Devices *devices, bool panel_ready);
void app_start(void);

void app_snapshot(Snapshot *out);
Safety *app_safety(void);
Params *app_params(void);

#endif
