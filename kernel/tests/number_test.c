#include "../../include/string.h"
#include "../../include/number.h"
#include "../../include/kernel.h"

void number_test(void)
{
    i64 signed_value;
    u64 unsigned_value;
    usize consumed;

    char buffer[66];

    /* Signed decimal parsing */

    KASSERT(parse_i64("12345", 10, &signed_value, &consumed));
    KASSERT(signed_value == 12345);
    KASSERT(consumed == 5);

    KASSERT(parse_i64("-12345", 10, &signed_value, NULL));
    KASSERT(signed_value == -12345);

    KASSERT(parse_i64("0", 10, &signed_value, NULL));
    KASSERT(signed_value == 0);

    /* Signed limits */

    KASSERT(parse_i64(
        "-9223372036854775808",
        10,
        &signed_value,
        NULL
    ));

    KASSERT(signed_value == (-9223372036854775807LL - 1));

    KASSERT(!parse_i64(
        "9223372036854775808",
        10,
        &signed_value,
        NULL
    ));

    /* Unsigned parsing */

    KASSERT(parse_u64("18446744073709551615", 10,
                      &unsigned_value, NULL));

    KASSERT(unsigned_value == 18446744073709551615ULL);

    KASSERT(!parse_u64("-10", 10, &unsigned_value, NULL));

    KASSERT(!parse_u64("18446744073709551616", 10,
                       &unsigned_value, NULL));

    /* Automatic base detection */

    KASSERT(parse_u64("0xFF", 0, &unsigned_value, NULL));
    KASSERT(unsigned_value == 255);

    KASSERT(parse_u64("077", 0, &unsigned_value, NULL));
    KASSERT(unsigned_value == 63);

    KASSERT(parse_u64("123", 0, &unsigned_value, NULL));
    KASSERT(unsigned_value == 123);

    /* Invalid input */

    KASSERT(!parse_i64("hello", 10, &signed_value, NULL));
    KASSERT(!parse_i64("", 10, &signed_value, NULL));
    KASSERT(!parse_i64("12", 1, &signed_value, NULL));

    /* Unsigned formatting */

    KASSERT(u64_to_string(12345, 10, false, buffer, sizeof(buffer)));
    KASSERT(strcmp(buffer, "12345") == 0);

    KASSERT(u64_to_string(255, 16, true, buffer, sizeof(buffer)));
    KASSERT(strcmp(buffer, "FF") == 0);

    KASSERT(u64_to_string(10, 2, false, buffer, sizeof(buffer)));
    KASSERT(strcmp(buffer, "1010") == 0);

    /* Signed formatting */

    KASSERT(i64_to_string(-12345, 10, false, buffer, sizeof(buffer)));
    KASSERT(strcmp(buffer, "-12345") == 0);

    KASSERT(i64_to_string(0, 10, false, buffer, sizeof(buffer)));
    KASSERT(strcmp(buffer, "0") == 0);

    KASSERT(i64_to_string(
        (-9223372036854775807LL - 1),
        10,
        false,
        buffer,
        sizeof(buffer)
    ));

    KASSERT(strcmp(buffer, "-9223372036854775808") == 0);

    /* Buffer validation */

    KASSERT(!u64_to_string(12345, 10, false, buffer, 2));
    KASSERT(!u64_to_string(12345, 1, false, buffer, sizeof(buffer)));

    log_info("Numeric conversion tests passed");
}
