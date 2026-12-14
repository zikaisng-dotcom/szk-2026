#include <stdint.h>

/* CMSDK APB UART0 on the MPS2 AN385 board (also emulated by QEMU mps2-an385) */
#define UART0_BASE   0x40004000UL
#define UART_DATA    (*(volatile uint32_t *)(UART0_BASE + 0x00))
#define UART_STATE   (*(volatile uint32_t *)(UART0_BASE + 0x04))
#define UART_CTRL    (*(volatile uint32_t *)(UART0_BASE + 0x08))
#define UART_BAUDDIV (*(volatile uint32_t *)(UART0_BASE + 0x10))

#define SCB_CPUID    (*(volatile uint32_t *)0xE000ED00UL)
#define DWT_CTRL     (*(volatile uint32_t *)0xE0001000UL)
#define LAN_ID_REV   (*(volatile uint32_t *)0x40200050UL)  /* LAN9118/LAN9220 ID_REV */

static void uart_init(void)
{
    UART_BAUDDIV = 16;
    UART_CTRL = 0x1;          /* TX enable */
}

static void uart_putc(char c)
{
    while (UART_STATE & 0x1) {
        /* wait while TX FIFO is full */
    }
    UART_DATA = (uint32_t)(unsigned char)c;
}

static void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

static void uart_puthex(uint32_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    uart_puts("0x");
    for (int i = 28; i >= 0; i -= 4) {
        uart_putc(hex[(v >> i) & 0xF]);
    }
}

int main(void)
{
    uart_init();

    uart_puts("E1 bare-metal firmware on Cortex-M3 (mps2-an385)\r\n");
    uart_puts("----------------------------------------------\r\n");

    /* ---------------- Check 1: Ethernet controller identity ----------------
       Real MPS2 AN385 uses the SMSC LAN9220, whose ID_REV[31:16] is 0x9220.
       QEMU's mps2-an385 model provides a LAN9118 instead, whose ID_REV reads
       0x01180001 (documented QEMU difference). */
    uint32_t lan_id = LAN_ID_REV;
    uart_puts("Check 1: LAN ID_REV @ 0x40200050\r\n");
    uart_puts("  raw value      : "); uart_puthex(lan_id); uart_puts("\r\n");
    uart_puts("  real MPS2 AN385: LAN9220 -> 0x9220xxxx\r\n");
    uart_puts("  QEMU           : LAN9118 -> 0x01180001\r\n");

    int check1_real = ((lan_id & 0xFFFF0000UL) == 0x92200000UL);
    uart_puts("  verdict        : ");
    uart_puts(check1_real ? "REAL (LAN9220)" : "EMULATOR (LAN9118)");
    uart_puts("\r\n\r\n");

    /* ---------------- Check 2: DWT comparator count ----------------
       A real Cortex-M3 implements the Data Watchpoint and Trace unit with
       4 comparators, so DWT_CTRL.NUMCOMP (bits 31:28) is 4.
       QEMU does not model DWT; the register reads as 0. */
    uint32_t dwt_ctrl = DWT_CTRL;
    uint32_t numcomp = (dwt_ctrl >> 28) & 0xFUL;
    uart_puts("Check 2: DWT_CTRL @ 0xE0001000\r\n");
    uart_puts("  raw value      : "); uart_puthex(dwt_ctrl); uart_puts("\r\n");
    uart_puts("  NUMCOMP        : "); uart_puthex(numcomp); uart_puts("\r\n");
    uart_puts("  real Cortex-M3 : NUMCOMP = 4 (DWT implemented)\r\n");
    uart_puts("  QEMU           : 0x00000000 (DWT not modelled)\r\n");

    int check2_real = (numcomp != 0);
    uart_puts("  verdict        : ");
    uart_puts(check2_real ? "REAL (DWT present)" : "EMULATOR (no DWT)");
    uart_puts("\r\n\r\n");

    /* ---------------- Non-discriminating reference: CPUID ----------------
       QEMU deliberately reports the real Cortex-M3 r1p1 CPUID (0x410FC231),
       so CPUID cannot tell emulator from silicon. */
    uint32_t cpuid = SCB_CPUID;
    uart_puts("Reference: CPUID @ 0xE000ED00\r\n");
    uart_puts("  raw value      : "); uart_puthex(cpuid); uart_puts("\r\n");
    uart_puts("  note           : matches real Cortex-M3 r1p1 -> not usable\r\n");
    uart_puts("\r\n");

    /* ---------------- Overall verdict ---------------- */
    uart_puts("==============================================\r\n");
    uart_puts("FINAL VERDICT  : ");
    if (!check1_real && !check2_real) {
        uart_puts("EMULATOR (QEMU mps2-an385)");
    } else if (check1_real && check2_real) {
        uart_puts("REAL SILICON");
    } else {
        uart_puts("INCONCLUSIVE (checks disagree)");
    }
    uart_puts("\r\n");
    uart_puts("==============================================\r\n");

    for (;;) {
    }
    return 0;
}
