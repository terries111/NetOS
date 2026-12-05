#include "../include/kernel.h"
#include "fdt.h"

/* ============================================================
   Big-endian conversion
   ============================================================ */

static u32 read_be32(const void *address)
{
    const u8 *p = (const u8 *)address;

    return ((u32)p[0] << 24) |
           ((u32)p[1] << 16) |
           ((u32)p[2] << 8) |
           ((u32)p[3]);
}

static u64 read_be64(const void *address)
{
    const volatile u8 *p =
        (const volatile u8 *)address;

    return ((u64)p[0] << 56) |
           ((u64)p[1] << 48) |
           ((u64)p[2] << 40) |
           ((u64)p[3] << 32) |
           ((u64)p[4] << 24) |
           ((u64)p[5] << 16) |
           ((u64)p[6] << 8)  |
           ((u64)p[7]);
}
static u32 align4(u32 value)
{
    return (value + 3U) & ~3U;
}

static bool range_valid(u32 offset, u32 size, u32 total)
{
    return offset <= total && size <= total - offset;
}

/* ============================================================
   FDT validation
   ============================================================ */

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

    u32 version = read_be32(&header->version);

    u32 compatible =
        read_be32(&header->last_comp_version);
#if NETOS_DEBUG

    kprintf("\n========== FDT HEADER DEBUG ==========\n");

    kprintf("Magic:          0x%x\n", magic);
    kprintf("Total size:     %u\n", total);
    kprintf("Structure off:  %u\n", structure);
    kprintf("Strings off:    %u\n", strings);
    kprintf("Reservations:   %u\n", reservations);
    kprintf("Structure size: %u\n", structure_size);
    kprintf("Strings size:   %u\n", strings_size);
    kprintf("Version:        %u\n", version);
    kprintf("Compatible:     %u\n", compatible);

    kprintf("=====================================\n");

#endif
    if (magic != FDT_MAGIC)
        return false;

    if (total < sizeof(fdt_header_t) || total > 0x1000000U)
        return false;

    if (version < 16 || compatible > version)
        return false;

    if (!range_valid(structure, structure_size, total))
        return false;

    if (!range_valid(strings, strings_size, total))
        return false;

    if (reservations < sizeof(fdt_header_t) ||
        reservations >= total)
        return false;

    if (structure < sizeof(fdt_header_t) ||
        strings < sizeof(fdt_header_t))
        return false;

    return true;
}

/* ============================================================
   FDT property string lookup
   ============================================================ */

static const char *fdt_string(
    const u8 *base,
    u32 total,
    u32 strings_offset,
    u32 strings_size,
    u32 name_offset
)
{
    if (name_offset >= strings_size)
        return NULL;

    u32 position = strings_offset + name_offset;

    if (!range_valid(position, 1, total))
        return NULL;

    const char *name = (const char *)(base + position);

    u32 remaining = strings_size - name_offset;

    for (u32 i = 0; i < remaining; i++)
    {
        if (name[i] == '\0')
            return name;
    }

    return NULL;
}

/* ============================================================
   Read one or two big-endian address cells
   ============================================================ */

static bool read_cells(
    const u8 *data,
    u32 available,
    u32 cells,
    u64 *result
)
{
    if (!result)
        return false;

    if (cells == 0 || cells > 2)
        return false;

    u32 required = cells * 4U;

    if (available < required)
        return false;

    if (cells == 1)
    {
        *result = read_be32(data);
    }
    else
    {
        *result = read_be64(data);
    }

    return true;
}

/* ============================================================
   Device-tree memory discovery
   ============================================================ */

bool fdt_get_memory_info(
    const void *address,
    fdt_memory_info_t *info
)
{
    if (!address || !info)
        return false;

    if (!fdt_validate(address))
        return false;

    const u8 *base = (const u8 *)address;
    const fdt_header_t *header = address;

    u32 total = read_be32(&header->totalsize);

    u32 structure_offset =
        read_be32(&header->off_dt_struct);

    u32 structure_size =
        read_be32(&header->size_dt_struct);

    u32 strings_offset =
        read_be32(&header->off_dt_strings);

    u32 strings_size =
        read_be32(&header->size_dt_strings);

    u32 reservations_offset =
        read_be32(&header->off_mem_rsvmap);

    info->memory_base = 0;
    info->memory_size = 0;
    info->reservation_count = 0;

    u32 address_cells = 2;
    u32 size_cells = 1;

    u32 offset = structure_offset;
    u32 end = structure_offset + structure_size;

    u32 depth = 0;

    bool memory_node[32] = { false };

    bool found_memory = false;

    /* --------------------------------------------------------
       Parse the structure block
       -------------------------------------------------------- */

    while (offset <= end && end - offset >= 4)
    {
        u32 token = read_be32(base + offset);
        offset += 4;

        if (token == FDT_BEGIN_NODE)
        {
            if (depth >= 32)
                return false;

            u32 name_start = offset;
            u32 length = 0;

            while (length < end - name_start &&
                   base[name_start + length] != '\0')
            {
                length++;
            }

            if (length >= end - name_start)
                return false;

            memory_node[depth] = false;

            /*
             * QEMU's memory node is named memory@40000000.
             * Also support a node simply named "memory".
             */

            if (depth == 1)
            {
                const char *name =
                    (const char *)(base + name_start);

                if (length == 6 &&
                    name[0] == 'm' &&
                    name[1] == 'e' &&
                    name[2] == 'm' &&
                    name[3] == 'o' &&
                    name[4] == 'r' &&
                    name[5] == 'y')
                {
                    memory_node[depth] = true;
                }
                else if (length > 7 &&
                         name[0] == 'm' &&
                         name[1] == 'e' &&
                         name[2] == 'm' &&
                         name[3] == 'o' &&
                         name[4] == 'r' &&
                         name[5] == 'y' &&
                         name[6] == '@')
                {
                    memory_node[depth] = true;
                }
            }

            offset = align4(name_start + length + 1);
            depth++;
        }
        else if (token == FDT_END_NODE)
        {
            if (depth == 0)
                return false;

            depth--;
        }
        else if (token == FDT_PROP)
        {
            if (end - offset < 8)
                return false;

            u32 length = read_be32(base + offset);
            u32 name_offset = read_be32(base + offset + 4);

            offset += 8;

            if (length > end - offset)
                return false;

            const char *name = fdt_string(
                base,
                total,
                strings_offset,
                strings_size,
                name_offset
            );

            if (!name)
                return false;

            const u8 *data = base + offset;

            /* Root address and size cell definitions */

            if (depth == 1)
            {
                if (length == 4)
                {
                    if (name[0] == '#' &&
                        name[1] == 'a' &&
                        name[2] == 'd' &&
                        name[3] == 'd' &&
                        name[4] == 'r')
                    {
                        address_cells = read_be32(data);
                    }

                    if (name[0] == '#' &&
                        name[1] == 's' &&
                        name[2] == 'i' &&
                        name[3] == 'z' &&
                        name[4] == 'e')
                    {
                        size_cells = read_be32(data);
                    }
                }
            }

            /* Identify memory using device_type */

            if (depth == 2 &&
                name[0] == 'd' &&
                name[1] == 'e' &&
                name[2] == 'v' &&
                name[3] == 'i' &&
                name[4] == 'c' &&
                name[5] == 'e' &&
                name[6] == '_' &&
                name[7] == 't' &&
                name[8] == 'y' &&
                name[9] == 'p' &&
                name[10] == 'e')
            {
                if (length >= 7 &&
                    data[0] == 'm' &&
                    data[1] == 'e' &&
                    data[2] == 'm' &&
                    data[3] == 'o' &&
                    data[4] == 'r' &&
                    data[5] == 'y' &&
                    data[6] == '\0')
                {
                    memory_node[depth - 1] = true;
                }
            }

            /* Extract the memory node's reg property */

            if (depth == 2 &&
                memory_node[depth - 1] &&
                name[0] == 'r' &&
                name[1] == 'e' &&
                name[2] == 'g' &&
                name[3] == '\0')
            {
                u64 memory_base;
                u64 memory_size;

                u32 address_bytes = address_cells * 4U;
                u32 size_bytes = size_cells * 4U;

                if (address_cells == 0 ||
                    address_cells > 2 ||
                    size_cells == 0 ||
                    size_cells > 2)
                {
                    return false;
                }

                if (length < address_bytes + size_bytes)
                    return false;

                if (!read_cells(
                    data,
                    length,
                    address_cells,
                    &memory_base))
                {
                    return false;
                }

                if (!read_cells(
                    data + address_bytes,
                    length - address_bytes,
                    size_cells,
                    &memory_size))
                {
                    return false;
                }

                if (memory_size == 0 ||
                    memory_base + memory_size < memory_base)
                {
                    return false;
                }

                info->memory_base = memory_base;
                info->memory_size = memory_size;

                found_memory = true;
            }

            offset = align4(offset + length);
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
            return false;
        }
    }

    if (!found_memory)
        return false;

    /* --------------------------------------------------------
       Parse the FDT memory reservation map
       -------------------------------------------------------- */

    offset = reservations_offset;

    while (range_valid(offset, 16, total))
    {
        u64 reserved_address = read_be64(base + offset);
        u64 reserved_size = read_be64(base + offset + 8);

        offset += 16;

        /* A zero/zero pair terminates the reservation map */

        if (reserved_address == 0 && reserved_size == 0)
            break;

        if (reserved_size == 0 ||
            reserved_address + reserved_size < reserved_address)
        {
            return false;
        }

        if (info->reservation_count >= FDT_MAX_RESERVATIONS)
            return false;

        u32 index = info->reservation_count++;

        info->reservations[index].address = reserved_address;
        info->reservations[index].size = reserved_size;
    }

    return true;
}

/* ============================================================
   Device-tree inspection
   ============================================================ */

/* ============================================================
   Generic device-tree device discovery
   ============================================================ */

typedef struct
{
    u32 address_cells;
    u32 size_cells;

    u32 reg_address_cells;
    u32 reg_size_cells;

    const u8 *reg_data;
    u32 reg_length;

    bool compatible_match;

} fdt_device_node_t;


static bool fdt_name_equals(
    const char *name,
    const char *expected
)
{
    if (!name || !expected)
        return false;

    u32 i = 0;

    while (name[i] && expected[i])
    {
        if (name[i] != expected[i])
            return false;

        i++;
    }

    return name[i] == '\0' && expected[i] == '\0';
}


static bool fdt_compatible_matches(
    const u8 *data,
    u32 length,
    const char *compatible
)
{
    if (!data || !compatible || length == 0)
        return false;

    u32 position = 0;

    while (position < length)
    {
        u32 string_length = 0;

        while (position + string_length < length &&
               data[position + string_length] != '\0')
        {
            string_length++;
        }

        if (position + string_length >= length)
            return false;

        if (string_length == 0)
            return false;

        if (fdt_name_equals(
            (const char *)(data + position),
            compatible))
        {
            return true;
        }

        position += string_length + 1;
    }

    return false;
}


bool fdt_get_device_info(
    const void *address,
    const char *compatible,
    fdt_device_info_t *info
)
{
    if (!address || !compatible || !info)
        return false;

    if (!fdt_validate(address))
        return false;

    const u8 *base = (const u8 *)address;
    const fdt_header_t *header = address;

    u32 total = read_be32(&header->totalsize);

    u32 structure_offset =
        read_be32(&header->off_dt_struct);

    u32 structure_size =
        read_be32(&header->size_dt_struct);

    u32 strings_offset =
        read_be32(&header->off_dt_strings);

    u32 strings_size =
        read_be32(&header->size_dt_strings);

    u32 offset = structure_offset;
    u32 end = structure_offset + structure_size;

    u32 depth = 0;

    fdt_device_node_t nodes[32];

    info->reg_count = 0;

    while (offset <= end && end - offset >= 4)
    {
        u32 token = read_be32(base + offset);
        offset += 4;

        if (token == FDT_BEGIN_NODE)
        {
            if (depth >= 32)
                return false;

            u32 name_start = offset;
            u32 length = 0;

            while (length < end - name_start &&
                   base[name_start + length] != '\0')
            {
                length++;
            }

            if (length >= end - name_start)
                return false;

            fdt_device_node_t *node = &nodes[depth];

            node->address_cells = 2;
            node->size_cells = 1;

            node->reg_address_cells =
                depth == 0 ? 2 :
                nodes[depth - 1].address_cells;

            node->reg_size_cells =
                depth == 0 ? 1 :
                nodes[depth - 1].size_cells;

            node->reg_data = NULL;
            node->reg_length = 0;
            node->compatible_match = false;

            offset = align4(name_start + length + 1);

            if (offset > end)
                return false;

            depth++;
        }
        else if (token == FDT_END_NODE)
        {
            if (depth == 0)
                return false;

            fdt_device_node_t *node = &nodes[depth - 1];

            if (node->compatible_match)
            {
                if (!node->reg_data || node->reg_length == 0)
                    return false;

                u32 address_bytes =
                    node->reg_address_cells * 4U;

                u32 size_bytes =
                    node->reg_size_cells * 4U;

                u32 tuple_size = address_bytes + size_bytes;

                if (node->reg_address_cells == 0 ||
                    node->reg_address_cells > 2 ||
                    node->reg_size_cells == 0 ||
                    node->reg_size_cells > 2 ||
                    tuple_size == 0 ||
                    node->reg_length % tuple_size != 0)
                {
                    return false;
                }

                u32 count = node->reg_length / tuple_size;

                if (count == 0 || count > FDT_MAX_REGIONS)
                    return false;

                for (u32 i = 0; i < count; i++)
                {
                    const u8 *entry =
                        node->reg_data + i * tuple_size;

                    u64 region_address;
                    u64 region_size;

                    if (!read_cells(
                        entry,
                        address_bytes,
                        node->reg_address_cells,
                        &region_address))
                    {
                        return false;
                    }

                    if (!read_cells(
                        entry + address_bytes,
                        size_bytes,
                        node->reg_size_cells,
                        &region_size))
                    {
                        return false;
                    }

                    if (region_size == 0 ||
                        region_address + region_size < region_address)
                    {
                        return false;
                    }

                    info->regs[i].address = region_address;
                    info->regs[i].size = region_size;
                }

                info->reg_count = count;
                return true;
            }

            depth--;
        }
        else if (token == FDT_PROP)
        {
            if (depth == 0 || end - offset < 8)
                return false;

            u32 property_length = read_be32(base + offset);
            u32 name_offset = read_be32(base + offset + 4);

            offset += 8;

            if (property_length > end - offset)
                return false;

            const char *name = fdt_string(
                base,
                total,
                strings_offset,
                strings_size,
                name_offset
            );

            if (!name)
                return false;

            const u8 *data = base + offset;

            fdt_device_node_t *node = &nodes[depth - 1];

            if (fdt_name_equals(name, "#address-cells"))
            {
                if (property_length != 4)
                    return false;

                node->address_cells = read_be32(data);
            }
            else if (fdt_name_equals(name, "#size-cells"))
            {
                if (property_length != 4)
                    return false;

                node->size_cells = read_be32(data);
            }
            else if (fdt_name_equals(name, "compatible"))
            {
                node->compatible_match =
                    fdt_compatible_matches(
                        data,
                        property_length,
                        compatible
                    );
            }
            else if (fdt_name_equals(name, "reg"))
            {
                node->reg_data = data;
                node->reg_length = property_length;
            }

            offset = align4(offset + property_length);

            if (offset > end)
                return false;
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
            return false;
        }
    }

    return false;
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

u32 fdt_get_total_size(const void *address)
{
    if (!fdt_validate(address))
        return 0;

    const fdt_header_t *header =
        (const fdt_header_t *)address;

    return read_be32(&header->totalsize);
}

