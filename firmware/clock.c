/* SPDX-License-Identifier: GPL-2.0-or-later
 * Overclock profiles based on vwillcox/presto-doom, firmware/clock.c
 * at f33272248bf5704dcc69e600cf6b0d03b40e0d06.
 */
#include "pico.h"
#include "pico/time.h"
#include "hardware/clocks.h"
#include "hardware/structs/qmi.h"
#include "hardware/sync.h"
#include "hardware/vreg.h"

#if PRESTO_SYS_CLK_MHZ == 150
#define PRESTO_VOLTAGE VREG_VOLTAGE_DEFAULT
#elif PRESTO_SYS_CLK_MHZ == 200
#define PRESTO_VOLTAGE VREG_VOLTAGE_1_15
#elif PRESTO_SYS_CLK_MHZ == 250
#define PRESTO_VOLTAGE VREG_VOLTAGE_1_20
#else
#error "Unsupported Presto clock profile"
#endif

#if PRESTO_SYS_CLK_MHZ > 150
// No XIP fetches during the transition. Core 1 and display DMA are still
// stopped. Change only the divider and sample delay, retaining ROM settings
// for the other fields. SCK = clk_sys / 2 (100 or 125 MHz).
static void __no_inline_not_in_flash_func(configure_qmi)(void)
{
    const uint32_t irq = save_and_disable_interrupts();
    __dsb();
    uint32_t timing = qmi_hw->m[0].timing;
    timing &= ~(QMI_M0_TIMING_CLKDIV_BITS | QMI_M0_TIMING_RXDELAY_BITS);
    timing |= (2u << QMI_M0_TIMING_CLKDIV_LSB) | (2u << QMI_M0_TIMING_RXDELAY_LSB);
    qmi_hw->m[0].timing = timing;
    (void)qmi_hw->m[0].timing;
    __dsb();
    __isb();
    restore_interrupts(irq);
}
#endif

void presto_clock_init(void)
{
    // Restore stock voltage even after a warm reset from an overclock.
    vreg_set_voltage(PRESTO_VOLTAGE);
    busy_wait_us_32(1000);
#if PRESTO_SYS_CLK_MHZ > 150
    configure_qmi();
    set_sys_clock_khz(PRESTO_SYS_CLK_MHZ * 1000u, true);
#endif
}
