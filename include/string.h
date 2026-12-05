
#ifndef NETOS_STRING_H
#define NETOS_STRING_H

#include "types.h"

/* Memory utilities */

void *memcpy(void *dest, const void *src, usize count);
void *memmove(void *dest, const void *src, usize count);
void *memset(void *dest, int value, usize count);
int memcmp(const void *ptr1, const void *ptr2, usize count);

/* String utilities */

usize strlen(const char *str);
usize strnlen(const char *str, usize max_length);

int strcmp(const char *str1, const char *str2);
int strncmp(const char *str1, const char *str2, usize count);

char *strcpy(char *dest, const char *src);
char *strncpy(char *dest, const char *src, usize count);

char *strcat(char *dest, const char *src);
char *strchr(const char *str, int character);

#endif
