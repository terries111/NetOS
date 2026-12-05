#ifndef NETOS_CONFIG_H
#define NETOS_CONFIG_H

#define NETOS_NAME              "NetOS"
#define NETOS_VERSION           "0.1.12"
#define NETOS_ARCH              "AArch64"
#define NETOS_CODENAME          "Foundation"

#define NETOS_UART_BASE         0x09000000UL
#define NETOS_UART_CLOCK        24000000UL
#define NETOS_UART_BAUD         115200UL

#define NETOS_STACK_SIZE        16384
#define NETOS_PAGE_SIZE         4096

#define NETOS_LOG_LEVEL         2
#define NETOS_DEBUG             0

#endif
