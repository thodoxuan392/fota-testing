/* Minimal recovery image for the CURRENT slot (0x08040000): leaves SWD enabled and prints
 * a heartbeat on USART3 (PB10, 115200 8N1, HSI 8 MHz) so the board can be reflashed. */
#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(a))
#define RCC_APB2ENR REG(0x40021018)
#define RCC_APB1ENR REG(0x4002101C)
#define GPIOB_CRH   REG(0x40010C04)
#define USART3_SR   REG(0x40004800)
#define USART3_DR   REG(0x40004804)
#define USART3_BRR  REG(0x40004808)
#define USART3_CR1  REG(0x4000480C)
#define SCB_VTOR    REG(0xE000ED08)
extern uint32_t _estack;
void Reset_Handler(void);
__attribute__((section(".isr_vector"), used)) const void *vectors[] = { &_estack, Reset_Handler };
static void put(const char *s){ while(*s){ while(!(USART3_SR & (1u << 7))); USART3_DR = (uint8_t)*s++; } }
void Reset_Handler(void){
	__asm volatile ("cpsid i");			/* nothing else runs: no interrupts needed */
	SCB_VTOR = 0x08040000;
	RCC_APB2ENR |= (1u << 3);			/* GPIOB */
	RCC_APB1ENR |= (1u << 18);			/* USART3 */
	GPIOB_CRH = (GPIOB_CRH & ~(0xFu << 8)) | (0xBu << 8);	/* PB10 AF push-pull 50 MHz */
	USART3_BRR = 0x45;					/* 8 MHz / 115200 */
	USART3_CR1 = (1u << 13) | (1u << 3);	/* UE | TE */
	for(;;){
		put("\r\nRECOVERY APP @0x08040000 - SWD enabled, reflash with J-Link\r\n");
		for(volatile uint32_t i = 0; i < 2000000; i++);
	}
}
