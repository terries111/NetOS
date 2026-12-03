#ifndef NETOS_GICV2_H
#define NETOS_GICV2_H

#include "../../include/types.h"

bool gicv2_init(u64 distributor_base, u64 cpu_interface_base);

u32 gicv2_acknowledge_interrupt(void);

void gicv2_end_interrupt(u32 interrupt_id);

void gicv2_end_interrupt(u32 acknowledge_token);

bool gicv2_enable_interrupt(u32 interrupt_id);

void gicv2_debug(void);

#endif
