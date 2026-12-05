
#include "../include/number.h"

static int number_digit_value(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';

    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;

    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;

    return -1;
}

static bool number_is_space(char c)
{
    return c == ' ' || c == '\t' ||
           c == '\n' || c == '\r' ||
           c == '\f' || c == '\v';
}

static bool parse_magnitude(
    const char *str,
    u32 base,
    u64 limit,
    u64 *result,
    usize *consumed,
    bool *negative
)
{
    if (!str || !result || !negative)
        return false;

    usize i = 0;

    while (number_is_space(str[i]))
        i++;

    *negative = false;

    if (str[i] == '+' || str[i] == '-')
    {
        if (str[i] == '-')
            *negative = true;

        i++;
    }

    if (base != 0 && (base < 2 || base > 36))
        return false;

    if (base == 0)
    {
        if (str[i] == '0' &&
            (str[i + 1] == 'x' || str[i + 1] == 'X'))
        {
            base = 16;
            i += 2;
        }
        else if (str[i] == '0')
        {
            base = 8;
        }
        else
        {
            base = 10;
        }
    }
    else if (base == 16 &&
             str[i] == '0' &&
             (str[i + 1] == 'x' || str[i + 1] == 'X'))
    {
        i += 2;
    }

    usize digit_start = i;
    u64 value = 0;

    while (str[i])
    {
        int digit = number_digit_value(str[i]);

        if (digit < 0 || (u32)digit >= base)
            break;

        if (value > (limit - (u64)digit) / base)
            return false;

        value = value * base + (u64)digit;
        i++;
    }

    if (i == digit_start)
        return false;

    *result = value;

    if (consumed)
        *consumed = i;

    return true;
}

bool parse_i64(
    const char *str,
    u32 base,
    i64 *result,
    usize *consumed
)
{
    if (!result)
        return false;

    const u64 positive_limit = 9223372036854775807ULL;
    const u64 negative_limit = 9223372036854775808ULL;

    u64 magnitude;
    bool negative;

    if (!parse_magnitude(
            str,
            base,
            negative_limit,
            &magnitude,
            consumed,
            &negative))
    {
        return false;
    }

    if (!negative && magnitude > positive_limit)
        return false;

    if (negative)
    {
        if (magnitude == negative_limit)
            *result = (-9223372036854775807LL - 1);
        else
            *result = -(i64)magnitude;
    }
    else
    {
        *result = (i64)magnitude;
    }

    return true;
}

bool parse_u64(
    const char *str,
    u32 base,
    u64 *result,
    usize *consumed
)
{
    if (!result)
        return false;

    u64 magnitude;
    bool negative;

    if (!parse_magnitude(
            str,
            base,
            18446744073709551615ULL,
            &magnitude,
            consumed,
            &negative))
    {
        return false;
    }

    if (negative)
        return false;

    *result = magnitude;
    return true;
}

static bool number_to_string(
    u64 value,
    bool negative,
    u32 base,
    bool uppercase,
    char *buffer,
    usize buffer_size
)
{
    if (!buffer || buffer_size == 0)
        return false;

    if (base < 2 || base > 36)
        return false;

    char temporary[65];
    usize length = 0;

    const char *digits = uppercase
        ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        : "0123456789abcdefghijklmnopqrstuvwxyz";

    do
    {
        temporary[length++] = digits[value % base];
        value /= base;
    }
    while (value != 0);

    if (negative)
        temporary[length++] = '-';

    if (length + 1 > buffer_size)
        return false;

    for (usize i = 0; i < length; i++)
        buffer[i] = temporary[length - i - 1];

    buffer[length] = '\0';

    return true;
}

bool u64_to_string(
    u64 value,
    u32 base,
    bool uppercase,
    char *buffer,
    usize buffer_size
)
{
    return number_to_string(
        value,
        false,
        base,
        uppercase,
        buffer,
        buffer_size
    );
}

bool i64_to_string(
    i64 value,
    u32 base,
    bool uppercase,
    char *buffer,
    usize buffer_size
)
{
    bool negative = value < 0;

    u64 magnitude = negative
        ? (u64)(-(value + 1)) + 1
        : (u64)value;

    return number_to_string(
        magnitude,
        negative,
        base,
        uppercase,
        buffer,
        buffer_size
    );
}
