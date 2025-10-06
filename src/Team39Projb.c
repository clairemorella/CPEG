#include "stm32f4xx.h"
#include <stdbool.h>

#define SSD_PORTA GPIOA
#define SSD_PORTB GPIOB
#define SSD_PORTC GPIOC

#define SSD_PIN_AA 7
#define SSD_PIN_AB 9
#define SSD_PIN_AC 8
#define SSD_PIN_AD 10
#define SSD_PIN_AE 4
#define SSD_PIN_AF 5
#define SSD_PIN_AG 3
#define SSD_CAT_A 10

const unsigned char digitSegments[] = {
    0b0111111, // 0
    0b0000110, // 1
    0b1011011, // 2
    0b1001111, // 3
    0b1100110, // 4
    0b1101101, // 5
    0b1111101, // 6
    0b0000111, // 7
    0b1111111, // 8
    0b1101111, // 9
    0b0000000  // blank/off
};

int COUNTER = 0;
bool digitSelect = true;

void set_output(GPIO_TypeDef* port, int pin) {
    port->MODER &= ~(0x3 << (pin * 2));   //Clear mode bits
    port->MODER |= (0x1 << (pin * 2));    //Set as General purpose output
    port->ODR &= ~(0x1 << pin);           //Clear output data bit to turn off at start
}

void display_digit(int digit) {
    SSD_PORTC->ODR &= ~(1 << SSD_PIN_AA);
    SSD_PORTA->ODR &= ~((1 << SSD_PIN_AB) | (1 << SSD_PIN_AC));
    SSD_PORTB->ODR &= ~((1 << SSD_PIN_AD) | (1 << SSD_PIN_AE) | (1 << SSD_PIN_AF) | (1 << SSD_PIN_AG));
    
    if (digitSegments[digit] & 0b0000001) SSD_PORTC->ODR |= (1 << SSD_PIN_AA); // Segment A
    if (digitSegments[digit] & 0b0000010) SSD_PORTA->ODR |= (1 << SSD_PIN_AB); // Segment B
    if (digitSegments[digit] & 0b0000100) SSD_PORTA->ODR |= (1 << SSD_PIN_AC); // Segment C
    if (digitSegments[digit] & 0b0001000) SSD_PORTB->ODR |= (1 << SSD_PIN_AD); // Segment D
    if (digitSegments[digit] & 0b0010000) SSD_PORTB->ODR |= (1 << SSD_PIN_AE); // Segment E
    if (digitSegments[digit] & 0b0100000) SSD_PORTB->ODR |= (1 << SSD_PIN_AF); // Segment F
    if (digitSegments[digit] & 0b1000000) SSD_PORTB->ODR |= (1 << SSD_PIN_AG); // Segment G
}

void SysTick_Handler(void) {
    COUNTER = (COUNTER + 1) % 100;
}

void TIM2_IRQHandler(void){
    if(TIM2->SR & TIM_SR_UIF){                      // Check if the update interrupt flag is set
        if (digitSelect) {                          // If digitSelect is true, update the first digit
            SSD_PORTA->ODR |= (1 << SSD_CAT_A);     // Turn on common pin for first digit
            int firstDigit = COUNTER / 10;          // Get the first digit
            if (firstDigit == 0) {                  // If first digit is 0 turn off all segments
                display_digit(10);
            }
            else {
                display_digit(firstDigit);                // Display the first digit
            }
        }
        else {
            SSD_PORTA->ODR &= ~(1 << SSD_CAT_A);     // Turn off common pin for second digit
            int secondDigit = COUNTER % 10;         // Get the second digit
            display_digit(secondDigit);               // Display the second digit
        }
       
        digitSelect = !digitSelect;                 // Toggle digitSelect for next interrupt
        TIM2->SR &= ~TIM_SR_UIF;                    // Clear the update interrupt flag
    }
}


int main(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;        //Enable clock for GPIO port A
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;        //Enable clock for GPIO port B
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;        //Enable clock for GPIO port C 

    set_output(SSD_PORTC, SSD_PIN_AA);
    set_output(SSD_PORTA, SSD_PIN_AB);
    set_output(SSD_PORTA, SSD_PIN_AC);
    set_output(SSD_PORTB, SSD_PIN_AD);
    set_output(SSD_PORTB, SSD_PIN_AE);
    set_output(SSD_PORTB, SSD_PIN_AF);
    set_output(SSD_PORTB, SSD_PIN_AG);
    set_output(SSD_PORTA, SSD_CAT_A);        // Common pin for first digit
 
    SysTick_Config(16000000 * 1 - 1);

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN_Msk;  // Enable clock for SYSCFG

    // Configure TIM2 for XX microseconds interrupt (assuming 16MHz HSI clock)
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;     // Enable TIM2 clock
    TIM2->PSC = 15;                         // Prescaler: (16MHz/(15+1) = 1MHz, 1usec period)
    TIM2->ARR = 500 - 1;                    // Auto-reload when CNT = XX: (period = XX micro sec)
    TIM2->DIER |= TIM_DIER_UIE;             // Enable update interrupt
    TIM2->SR &= ~TIM_SR_UIF;                // Clear any pending interrupt
    NVIC_EnableIRQ(TIM2_IRQn);              // Enable TIM2 interrupt in NVIC
    NVIC_SetPriority(TIM2_IRQn, 1);         // Set priority for TIM2
    TIM2->CR1 = TIM_CR1_CEN;                // Enable TIM2

    while(1) {

    }
    return 0;
};
