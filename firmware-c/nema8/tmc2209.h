#pragma once
#include <stdint.h>

struct tmc2209_status {
    uint32_t gconf, gstat, ifcnt, ioin, mscnt, chopconf, drv_status;
};

// Configure current regulation with the bridge disabled.
int tmc2209_prepare_jog(void);
int tmc2209_online(void);
int tmc2209_read_inputs(uint32_t *inputs);
int tmc2209_read_drive(uint32_t *drive);
int tmc2209_status(struct tmc2209_status *status);
