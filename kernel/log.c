#include "../include/kernel.h"

static const char *log_level_name[] =
{
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR",
    "CRITICAL"
};

static void log_write(const char *level, const char *message)
{
    uart_puts("[NetOS] [");
    uart_puts(level);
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
    log_write(log_level_name[0], message);
}

void log_info(const char *message)
{
    log_write(log_level_name[1], message);
}

void log_warn(const char *message)
{
    log_write(log_level_name[2], message);
}

void log_error(const char *message)
{
    log_write(log_level_name[3], message);
}

void log_critical(const char *message)
{
    log_write(log_level_name[4], message);
}
