#ifndef UPDATE_H
#define UPDATE_H

#include <stdbool.h>

#include "ui.h"

/* Firmware update from the TF card (ADR 0021, way B): the board side of ui_platform_t's update
 * calls. A chosen file is copied into the free app slot at once; switching to it sets the boot
 * slot and restarts quietly. What waits for tonight and the switch in progress are kept in NVS,
 * which every firmware build reads the same way. */

/* Call once at boot, before ui_init(): reads what the last firmware left (a switch: its result
 * for the parents' menu, and a quiet start). */
void update_boot(void);
/* The last restart was an update's: the screen stays dark, Kuboli does not greet. */
bool update_quiet_start(void);

const char *update_version(void);
const char *update_result(void);
int update_files(ui_update_file_t *out, int max);
void update_prepare(const char *name);
int update_progress(void);
void update_keep(const char *version);
const char *update_tonight(void);
void update_switch(void);

#endif
