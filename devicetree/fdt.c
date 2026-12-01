#include "../include/kernel.h"
#include "fdt.h"

static u32 read_be32(const void *address)
{
    const u8 *p = (const u8 *)address;

    return ((u32)p[0] << 24) |
           ((u32)p[1] << 16) |
           ((u32)p[2] << 8) |
           ((u32)p[3]);
}

static u32 align4(u32 value)
{
    return (value + 3U) & ~3U;
}

bool fdt_validate(const void *address)
{
    if (!address)
        return false;

    const fdt_header_t *header = address;

    u32 magic = read_be32(&header->magic);
    u32 total = read_be32(&header->totalsize);

    u32 structure = read_be32(&header->off_dt_struct);
    u32 strings = read_be32(&header->off_dt_strings);
    u32 reservations = read_be32(&header->off_mem_rsvmap);

    u32 structure_size =
        read_be32(&header->size_dt_struct);

    u32 strings_size =
        read_be32(&header->size_dt_strings);

    u32 version =
        read_be32(&header->version);

    u32 compatible =
        read_be32(&header->last_comp_version);

kprintf("\n[FDT DEBUG] Header inspection\n");

kprintf("[FDT DEBUG] Magic: 0x%x\n", magic);
kprintf("[FDT DEBUG] Total size: %u\n", total);
kprintf("[FDT DEBUG] Structure offset: %u\n", structure);
kprintf("[FDT DEBUG] Strings offset: %u\n", strings);
kprintf("[FDT DEBUG] Reservation offset: %u\n", reservations);
kprintf("[FDT DEBUG] Version: %u\n", version);
kprintf("[FDT DEBUG] Compatible version: %u\n", compatible);
kprintf("[FDT DEBUG] Structure size: %u\n", structure_size);
kprintf("[FDT DEBUG] Strings size: %u\n", strings_size);

    if (magic != FDT_MAGIC)
        return false;

    if (total < sizeof(fdt_header_t) || total > 0x1000000U)
        return false;

    if (structure > total || strings > total ||
        reservations > total)
        return false;

    if (structure_size > total - structure)
        return false;

    if (strings_size > total - strings)
        return false;

    if (version < 16 || compatible > version)
        return false;

    return true;
}

void fdt_inspect(const void *address)
{
    if (!fdt_validate(address))
    {
        log_error("Invalid device tree");
        return;
    }

    const u8 *base = (const u8 *)address;
    const fdt_header_t *header = address;

    u32 total = read_be32(&header->totalsize);
    u32 version = read_be32(&header->version);

    u32 offset = read_be32(&header->off_dt_struct);

    u32 structure_size =
        read_be32(&header->size_dt_struct);

    u32 end = offset + structure_size;

    kprintf("[FDT] Total size: %u bytes\n", total);
    kprintf("[FDT] Version: %u\n", version);

    u32 depth = 0;
    u32 node_count = 0;
    u32 property_count = 0;

    while (offset <= end && end - offset >= 4)
    {
        u32 token = read_be32(base + offset);
        offset += 4;

        if (token == FDT_BEGIN_NODE)
        {
            if (offset >= end)
                break;

            const char *name =
                (const char *)(base + offset);

            u32 length = 0;

            while (length < end - offset &&
                   name[length] != '\0')
            {
                length++;
            }

            if (length >= end - offset)
                break;

            uart_puts("[FDT] ");

            for (u32 i = 0; i < depth; i++)
                uart_puts("  ");

            uart_puts("Node: ");

            if (length == 0)
                uart_puts("/");
            else
            {
                for (u32 i = 0; i < length; i++)
                    uart_putc(name[i]);
            }

            uart_puts("\n");

            node_count++;
            depth++;

            offset = align4(offset + length + 1);
        }
        else if (token == FDT_END_NODE)
        {
            if (depth == 0)
                break;

            depth--;
        }
        else if (token == FDT_PROP)
        {
            if (end - offset < 8)
                break;

            u32 length = read_be32(base + offset);

            offset += 8;

            if (length > end - offset)
                break;

            offset = align4(offset + length);

            property_count++;
        }
        else if (token == FDT_NOP)
        {
            continue;
        }
        else if (token == FDT_END)
        {
            break;
        }
        else
        {
            log_warn("Unknown FDT structure token");
            break;
        }

        if (offset > end)
            break;
    }

    kprintf("[FDT] Nodes discovered: %u\n", node_count);
    kprintf("[FDT] Properties discovered: %u\n",
            property_count);

    log_info("Device tree inspection completed");
}
