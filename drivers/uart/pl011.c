#include "../../include/kernel.h"
#include "pl011.h"

#define UART_DR       0x000
#define UART_FR       0x018
#define UART_IBRD     0x024
#define UART_FBRD     0x028
#define UART_LCRH     0x02C
#define UART_CR       0x030
#define UART_IFLS     0x034
#define UART_IMSC     0x038
#define UART_ICR      0x044

#define UART_FR_RXFE  (1U << 4)
#define UART_FR_TXFF  (1U << 5)

#define UART_ENABLE   (1U << 0)
#define UART_TX_ENABLE (1U << 8)
#define UART_RX_ENABLE (1U << 9)

#define UART_REG(offset) \
    (*(volatile u32 *)(NETOS_UART_BASE + (offset)))

void uart_init(void)
{
    UART_REG(UART_CR) = 0;

    UART_REG(UART_ICR) = 0x7FF;
    UART_REG(UART_IMSC) = 0;

    UART_REG(UART_IBRD) = 13;
    UART_REG(UART_FBRD) = 1;

    UART_REG(UART_LCRH) = (3U << 5) | (1U << 4);
    UART_REG(UART_IFLS) = 0;

    UART_REG(UART_CR) =
        UART_ENABLE |
        UART_TX_ENABLE |
        UART_RX_ENABLE;
}

void uart_putc(char c)
{
    while (UART_REG(UART_FR) & UART_FR_TXFF)
    {
        __asm__ volatile ("yield");
    }

    UART_REG(UART_DR) = (u32)c;
}

void uart_puts(const char *str)
{
    if (!str)
        return;

    while (*str)
    {
        if (*str == '\n')
            uart_putc('\r');

        uart_putc(*str++);
    }
}

bool uart_rx_ready(void)
{
    return !(UART_REG(UART_FR) & UART_FR_RXFE);
}

char uart_getc(void)
{
    while (!uart_rx_ready())
    {
        __asm__ volatile ("yield");
    }

    return (char)(UART_REG(UART_DR) & 0xFF);
}
