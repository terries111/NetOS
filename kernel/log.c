
#include "../include/kernel.h"

static const char *log_level_name[] =
{
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR",
    "CRITICAL"
};

enum
{
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO = 1,
    LOG_LEVEL_WARN = 2,
    LOG_LEVEL_ERROR = 3,
    LOG_LEVEL_CRITICAL = 4
};

static void log_write(u32 level, const char *message)
{
#if NETOS_LOG_LEVEL > 0
    if (level < NETOS_LOG_LEVEL)
        return;
#endif

    if (level > LOG_LEVEL_CRITICAL)
        return;

    uart_puts("[NetOS] [");
    uart_puts(log_level_name[level]);
    uart_puts("] ");
    uart_puts(message);
    uart_puts("\n");
}
	
void log_init(void)
{
    log_info("Logging subsystem initialized");
}

void log_debug(const char *message)
{
    log_write(LOG_LEVEL_DEBUG, message);
}

void log_info(const char *message)
{
    log_write(LOG_LEVEL_INFO, message);
}

void log_warn(const char *message)
{
    log_write(LOG_LEVEL_WARN, message);
}

void log_error(const char *message)
{
    log_write(LOG_LEVEL_ERROR, message);
}

void log_critical(const char *message)
{
    log_write(LOG_LEVEL_CRITICAL, message);
}

void boot_status(const char *component, bool success)
{
    uart_puts("  ");
    uart_puts(component);
    uart_puts(" ");

    if (success)
        uart_puts("\x1b[32m[ OK ]\x1b[0m\n");
    else
        uart_puts("\x1b[31m[FAIL]\x1b[0m\n");
}
