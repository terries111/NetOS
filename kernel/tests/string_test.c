#include "../../include/string.h"
#include "../../include/kernel.h"

void string_test(void)
{
    u8 source[] = { 1, 2, 3, 4, 5 };
    u8 destination[5] = { 0 };

    memcpy(destination, source, 5);
    KASSERT(memcmp(destination, source, 5) == 0);

    memset(destination, 0xAA, 5);

    for (usize i = 0; i < 5; i++)
        KASSERT(destination[i] == 0xAA);

    KASSERT(memcmp(source, destination, 5) < 0);

    char overlap_forward[] = "ABCDE";
    memmove(overlap_forward + 1, overlap_forward, 4);
    KASSERT(strcmp(overlap_forward, "AABCD") == 0);

    char overlap_backward[] = "ABCDE";
    memmove(overlap_backward, overlap_backward + 1, 5);
    KASSERT(strcmp(overlap_backward, "BCDE") == 0);

    KASSERT(strlen("NetOS") == 5);
    KASSERT(strlen("") == 0);
    KASSERT(strnlen("NetOS", 3) == 3);
    KASSERT(strnlen("NetOS", 10) == 5);

    KASSERT(strcmp("NetOS", "NetOS") == 0);
    KASSERT(strcmp("NetOS", "Net") > 0);
    KASSERT(strcmp("Net", "NetOS") < 0);

    KASSERT(strncmp("NetOS", "Net", 3) == 0);
    KASSERT(strncmp("NetOS", "Net", 4) != 0);

    char copy[16];

    strcpy(copy, "NetOS");
    KASSERT(strcmp(copy, "NetOS") == 0);

    strncpy(copy, "OS", 5);
    KASSERT(strcmp(copy, "OS") == 0);

    strcpy(copy, "Net");
    strcat(copy, "OS");
    KASSERT(strcmp(copy, "NetOS") == 0);

    const char *found = strchr("NetOS", 'O');

    KASSERT(found != NULL);
    KASSERT(*found == 'O');
    KASSERT(strchr("NetOS", 'X') == NULL);
    KASSERT(*strchr("NetOS", '\0') == '\0');

    log_info("Kernel memory and string utility tests passed");
}

