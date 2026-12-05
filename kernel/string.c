#include "../include/string.h"

void *memcpy(void *dest, const void *src, usize count)
{
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;

    for (usize i = 0; i < count; i++)
        d[i] = s[i];

    return dest;
}

void *memmove(void *dest, const void *src, usize count)
{
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;

    if ((usize)d <= (usize)s ||
        (usize)d - (usize)s >= count)
    {
        for (usize i = 0; i < count; i++)
            d[i] = s[i];
    }
    else
    {
        for (usize i = count; i > 0; i--)
            d[i - 1] = s[i - 1];
    }

    return dest;
}

void *memset(void *dest, int value, usize count)
{
    u8 *d = (u8 *)dest;

    for (usize i = 0; i < count; i++)
        d[i] = (u8)value;

    return dest;
}

int memcmp(const void *ptr1, const void *ptr2, usize count)
{
    const u8 *a = (const u8 *)ptr1;
    const u8 *b = (const u8 *)ptr2;

    for (usize i = 0; i < count; i++)
    {
        if (a[i] != b[i])
            return (int)a[i] - (int)b[i];
    }

    return 0;
}

usize strlen(const char *str)
{
    usize length = 0;

    while (str[length] != '\0')
        length++;

    return length;
}

usize strnlen(const char *str, usize max_length)
{
    usize length = 0;

    while (length < max_length && str[length] != '\0')
        length++;

    return length;
}

int strcmp(const char *str1, const char *str2)
{
    while (*str1 && *str1 == *str2)
    {
        str1++;
        str2++;
    }

    return (int)(u8)*str1 - (int)(u8)*str2;
}

int strncmp(const char *str1, const char *str2, usize count)
{
    for (usize i = 0; i < count; i++)
    {
        u8 a = (u8)str1[i];
        u8 b = (u8)str2[i];

        if (a != b)
            return (int)a - (int)b;

        if (a == '\0')
            return 0;
    }

    return 0;
}

char *strcpy(char *dest, const char *src)
{
    char *original = dest;

    while ((*dest++ = *src++) != '\0')
    {
    }

    return original;
}

char *strncpy(char *dest, const char *src, usize count)
{
    usize i = 0;

    for (; i < count && src[i] != '\0'; i++)
        dest[i] = src[i];

    for (; i < count; i++)
        dest[i] = '\0';

    return dest;
}

char *strcat(char *dest, const char *src)
{
    char *original = dest;

    while (*dest)
        dest++;

    while ((*dest++ = *src++) != '\0')
    {
    }

    return original;
}

char *strchr(const char *str, int character)
{
    char target = (char)character;

    while (*str)
    {
        if (*str == target)
            return (char *)str;

        str++;
    }

    if (target == '\0')
        return (char *)str;

    return NULL;
}

