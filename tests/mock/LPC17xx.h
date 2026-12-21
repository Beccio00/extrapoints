#ifndef MOCK
#define MOCK
#include <stdint.h>
typedef int IRQn_Type;
enum { EINT0_IRQn = 18, TIMER0_IRQn = 1 };
typedef struct {
    uint32_t FIOPIN, FIODIR, PINSEL1, PINSEL4, EXTMODE, EXTINT, EXTPOLAR, RICTRL, DACR, TCR,
        IR, MR0;
} Reg;
extern Reg g1, g2, pin, sc, rit, dac, tim;
#define LPC_GPIO1 (&g1)
#define LPC_GPIO2 (&g2)
#define LPC_GPIO0 (&g2)
#define LPC_PINCON (&pin)
#define LPC_SC (&sc)
#define LPC_RIT (&rit)
#define LPC_DAC (&dac)
#define LPC_TIM0 (&tim)
static inline void nop(void) {}
#define NVIC_EnableIRQ(n) ((void)n)
#define NVIC_DisableIRQ(n) ((void)n)
#define NVIC_SetPriority(n, p) ((void)n)
#define NVIC_ClearPendingIRQ(n) ((void)n)
#define __disable_irq nop
#define __enable_irq nop
#endif
