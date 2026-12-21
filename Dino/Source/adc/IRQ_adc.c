#include "LPC17xx.h"
#include "adc.h"
#include "board.h"

volatile uint16_t adc_value;

void ADC_IRQHandler(void) {
    adc_value = (LPC_ADC->ADGDR >> 4) & 0xFFF;
}
