#include "../../../vcl/purpleos/purpleos_bridge.h"

#include <cstdint>

extern "C" {

uint64_t purpleos_sal_monotonic_ms(void)
{
    return purpleos_ticks_ms();
}

void purpleos_sal_log(const char* msg, size_t len)
{
    if (msg && len > 0)
        purpleos_console_write(msg, len);
}

int purpleos_sal_fork_unsupported(void)
{
    return -38;
}

int purpleos_sal_dlopen_disabled(void)
{
    return 0;
}

}
