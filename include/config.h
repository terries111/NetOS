#ifndef NETOS_CONFIG_H
#define NETOS_CONFIG_H

/*
 * ============================================================
 * NetOS - Kernel Configuration
 * ============================================================
 */

/* Operating system identity */
#define NETOS_NAME              "NetOS"
#define NETOS_VERSION           "0.1.13"
#define NETOS_ARCH              "AArch64"
#define NETOS_CODENAME          "Foundation"


/* ============================================================
 * Hardware Configuration
 * ============================================================
 */

#define NETOS_UART_BASE         0x09000000UL
#define NETOS_UART_CLOCK        24000000UL
#define NETOS_UART_BAUD         115200UL


/* ============================================================
 * Kernel Configuration
 * ============================================================
 */

#define NETOS_STACK_SIZE        16384
#define NETOS_PAGE_SIZE         4096


/* ============================================================
 * Build-Overridable Configuration
 * ============================================================
 */

#ifndef NETOS_DEBUG
#define NETOS_DEBUG             0
#endif

#ifndef NETOS_LOG_LEVEL
#define NETOS_LOG_LEVEL         2
#endif


/* ============================================================
 * Configuration Validation
 * ============================================================
 */

#if NETOS_DEBUG != 0 && NETOS_DEBUG != 1
#error "NETOS_DEBUG must be 0 or 1"
#endif

#if NETOS_LOG_LEVEL < 0 || NETOS_LOG_LEVEL > 4
#error "NETOS_LOG_LEVEL must be between 0 and 4"
#endif

#if NETOS_PAGE_SIZE <= 0 || \
    (NETOS_PAGE_SIZE & (NETOS_PAGE_SIZE - 1)) != 0
#error "NETOS_PAGE_SIZE must be a positive power of two"
#endif

#if NETOS_STACK_SIZE <= 0
#error "NETOS_STACK_SIZE must be positive"
#endif

#endif
