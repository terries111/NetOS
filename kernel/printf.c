#include "../include/kernel.h"
#include <stdarg.h>

static void print_unsigned(u64 value, u32 base)
{
    char buffer[32];
    u32 position = 0;

    const char *digits = "0123456789ABCDEF";

    if (value == 0)
    {
        uart_putc('0');
        return;
    }

    while (value && position < sizeof(buffer))
    {
        buffer[position++] = digits[value % base];
        value /= base;
    }

    while (position)
    {
        uart_putc(buffer[--position]);
    }
}

void kprintf(const char *format, ...)
{
    va_list args;

    va_start(args, format);

    while (*format)
    {
        if (*format != '%')
        {
            uart_putc(*format++);
            continue;
        }

        format++;

        u32 length = 0;

        while (*format == 'l')
        {
            length++;
            format++;
        }

        switch (*format)
        {
            case 's':
            {
                const char *str = va_arg(args, const char *);

                uart_puts(str ? str : "(null)");
                break;
            }

            case 'c':
            {
                uart_putc((char)va_arg(args, int));
                break;
            }

            case 'd':
            case 'i':
            {
                i64 value;

                if (length >= 2)
                    value = va_arg(args, long long);
                else if (length == 1)
                    value = va_arg(args, long);
                else
                    value = va_arg(args, int);

                if (value < 0)
                {
                    uart_putc('-');
                    print_unsigned(0ULL - (u64)value, 10);
                }
                else
                {
                    print_unsigned((u64)value, 10);
                }

                break;
            }

            case 'u':
            case 'x':
            case 'X':
            {
                u64 value;

                if (length >= 2)
                    value = va_arg(args, unsigned long long);
                else if (length == 1)
                    value = va_arg(args, unsigned long);
                else
                    value = va_arg(args, unsigned int);

                print_unsigned(value, (*format == 'u') ? 10 : 16);
                break;
            }

            case 'p':
            {
                uart_puts("0x");
                print_unsigned(
                    (u64)(usize)va_arg(args, void *), 16
                );
                break;
            }

            case '%':
            {
                uart_putc('%');
                break;
            }

            default:
            {
                uart_putc('%');
                uart_putc(*format);
                break;
            }
        }

        if (*format)
            format++;
    }

    va_end(args);
}
