#include "shiva_module.h"
#include "mongoose.h"

/*
 * Splice at the real start of case MQTT_CMD_SUBSCRIBE
 * (jump-table entry 7 → 0x15962c).
 * Replaces the original log printf entirely.
 */
SHIVA_T_SPLICE_FUNCTION(fn, 0x158f50, 0x158f53)
{
    size_t dgram_len;

    printf("Hello we're in a splice\n");

    __asm__ __volatile__ (
        "movq 0x3a8(%%rbx), %%rax\n\t"
        "movq 0x28(%%rax), %0"
        : "=r" (dgram_len)
        :
        : "rax", "memory"
    );

    if (dgram_len >= 1024) {
        printf("SUBSCRIBE too large\n");
        exit(-1);
    }

    /* No %rax restoration needed — we did not overwrite the later mov. */
}
