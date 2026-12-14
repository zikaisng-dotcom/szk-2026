#include <stdint.h>

extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);

void Reset_Handler(void);
void Default_Handler(void);

/* Cortex-M3 core exception vector table (16 words).
   Word 0 = initial MSP, word 1 = Reset, the rest = exception handlers. */
__attribute__((section(".isr_vector"), used))
const uint32_t g_vectors[16] = {
    (uint32_t)&_estack,          /* 0  initial stack pointer */
    (uint32_t)Reset_Handler,     /* 1  Reset */
    (uint32_t)Default_Handler,   /* 2  NMI */
    (uint32_t)Default_Handler,   /* 3  HardFault */
    (uint32_t)Default_Handler,   /* 4  MemManage */
    (uint32_t)Default_Handler,   /* 5  BusFault */
    (uint32_t)Default_Handler,   /* 6  UsageFault */
    0, 0, 0, 0,                  /* 7-10 reserved */
    (uint32_t)Default_Handler,   /* 11 SVCall */
    (uint32_t)Default_Handler,   /* 12 DebugMonitor */
    0,                           /* 13 reserved */
    (uint32_t)Default_Handler,   /* 14 PendSV */
    (uint32_t)Default_Handler    /* 15 SysTick */
};

void Default_Handler(void)
{
    for (;;) {
        /* fault / unexpected exception: halt here */
    }
}

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    /* copy .data (LMA == VMA in this layout, kept for real-chip portability) */
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* clear .bss */
    for (dst = &_sbss; dst < &_ebss; dst++) {
        *dst = 0;
    }

    main();

    for (;;) {
    }
}
