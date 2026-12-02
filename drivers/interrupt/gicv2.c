
#include "gicv2.h"

/* GIC Distributor registers */
#define GICD_CTLR       0x000
#define GICD_TYPER      0x004
#define GICD_IGROUPR    0x080
#define GICD_ISENABLER  0x100
#define GICD_ICENABLER  0x180
#define GICD_IPRIORITYR 0x400
#define GICD_ITARGETSR  0x800

/* GIC CPU interface registers */
#define GICC_CTLR       0x000
#define GICC_PMR        0x004
#define GICC_BPR        0x008
#define GICC_IAR         0x00C
#define GICC_EOIR        0x010

static volatile u32 *gicd;
static volatile u32 *gicc;

static u32 mmio_read(volatile u32 *base, u32 offset)
{
    return base[offset / 4];
}

static void mmio_write(
    volatile u32 *base,
    u32 offset,
    u32 value
)
{
    base[offset / 4] = value;
}

bool gicv2_init(
    u64 distributor_base,
    u64 cpu_interface_base
)
{
    if (!distributor_base || !cpu_interface_base)
        return false;

    gicd = (volatile u32 *)distributor_base;
    gicc = (volatile u32 *)cpu_interface_base;

    /* Disable distributor and CPU interface during setup. */

    mmio_write(gicd, GICD_CTLR, 0);
    mmio_write(gicc, GICC_CTLR, 0);

    __asm__ volatile("dsb sy" ::: "memory");

    /* Determine the number of implemented interrupt IDs. */

    u32 typer = mmio_read(gicd, GICD_TYPER);

    u32 interrupt_lines = ((typer & 0x1F) + 1) * 32;

    if (interrupt_lines > 1020)
        interrupt_lines = 1020;

    /* Disable all configurable interrupts. */

    for (u32 i = 0; i < (interrupt_lines + 31) / 32; i++)
    {
        mmio_write(gicd, GICD_ICENABLER + i * 4, 0xFFFFFFFF);
    }

    /* Set all interrupts to Group 1 (Non-secure). */

    for (u32 i = 0; i < (interrupt_lines + 31) / 32; i++)
    {
        mmio_write(gicd, GICD_IGROUPR + i * 4, 0xFFFFFFFF);
    }

    /* Set default interrupt priorities. */

    for (u32 i = 0; i < interrupt_lines / 4; i++)
    {
        mmio_write(gicd, GICD_IPRIORITYR + i * 4, 0xA0A0A0A0);
    }

    /* Route shared interrupts to CPU 0. */

    for (u32 i = 8; i < interrupt_lines / 4; i++)
    {
        mmio_write(gicd, GICD_ITARGETSR + i * 4, 0x01010101);
    }

    /* Configure CPU interface priority filtering. */

    mmio_write(gicc, GICC_PMR, 0xFF);
    mmio_write(gicc, GICC_BPR, 0);

    __asm__ volatile("dsb sy" ::: "memory");

    /* Enable distributor and CPU interface. */

    mmio_write(gicd, GICD_CTLR, 1);
    mmio_write(gicc, GICC_CTLR, 1);

    __asm__ volatile("dsb sy" ::: "memory");
    __asm__ volatile("isb" ::: "memory");

    return true;
}
u32 gicv2_acknowledge_interrupt(void)
{
    return mmio_read(gicc, GICC_IAR);
}

void gicv2_end_interrupt(u32 acknowledge_token)
{
    mmio_write(gicc, GICC_EOIR, acknowledge_token);
}
bool gicv2_enable_interrupt(u32 interrupt_id)
{
    if (interrupt_id < 16 || interrupt_id >= 1020)
        return false;

    u32 register_offset =
        GICD_ISENABLER + (interrupt_id / 32) * 4;

    u32 bit = 1U << (interrupt_id % 32);

    mmio_write(gicd, register_offset, bit);

    __asm__ volatile("dsb sy" ::: "memory");

    return true;
}
