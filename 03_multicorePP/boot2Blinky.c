#include <stdint.h>
#include <stdbool.h>

// Define necessary register addresses
//#define RESETS_RESET *(volatile uint32_t *) (0x4000c000)
#define RESETS_RESET_CLEAR *(volatile uint32_t *) (0x4000f000)
#define RESETS_RESET_DONE *(volatile uint32_t *) (0x4000c008)
#define IO_BANK0_GPIO25_CTRL *(volatile uint32_t *) (0x400140cc)
#define SIO_GPIO_OE_SET *(volatile uint32_t *) (0xd0000024)
#define SIO_GPIO_OUT_SET *(volatile uint32_t *) (0xd0000014)
#define SIO_GPIO_OUT_CLR *(volatile uint32_t *) (0xd0000018)
#define SIO_GPIO_OUT_XOR *(volatile uint32_t *) (0xd000001c)
#define SIO_FIFO_ST *(volatile uint32_t *) (0xd0000050)
#define SIO_FIFO_WR *(volatile uint32_t *) (0xd0000054)
#define SIO_FIFO_RD *(volatile uint32_t *) (0xd0000058)
#define SIO_FIFO_SPINLOCK *(volatile uint32_t *) (0xd0000100)


void core1Blink(void);

// Main entry point
__attribute__((section(".boot2"))) void bootStage2(void)
{
    // Bring IO_BANK0 out of reset state
    RESETS_RESET_CLEAR = (1 << 5);
    while (!(RESETS_RESET_DONE & (1 << 5)));

    // Set GPIO 25 function to SIO
    IO_BANK0_GPIO25_CTRL = 5;

    // Set output enable for GPIO 25 in SIO
    SIO_GPIO_OE_SET = 1 << 25;

    //WARNING: NONSTANDARD CORE1 Startup code
    //Do not use anywhere but bootloader stage 2
    //Requires a CORE1 reset with FIFOs Empty
    //And a significant (>100microseconds) delay
    for(uint32_t i=0;i<3;++i)
    {
        SIO_FIFO_WR = 1;
        __asm volatile ( "sev" ::: "memory");
        while(!((SIO_FIFO_ST) & 0x01));
	uint32_t temp = SIO_FIFO_RD;
    }
    SIO_FIFO_WR = ((uint32_t) (core1Blink))|0x1;

    while (true)
    {  
	//claim lock once available  
        while(!SIO_FIFO_SPINLOCK);
        
	// Wait for some time
        for (uint32_t i = 0; i < 1<<18; ++i);
	SIO_FIFO_SPINLOCK = 0; //free lock
	SIO_GPIO_OUT_SET = 1<<25; //turn on LED
    }
}

__attribute__((section(".core1"))) void core1Blink(void)
{
    while (true)
    {
        //claim lock once available  
        while(!SIO_FIFO_SPINLOCK);
        
	// Wait for some time
        for (uint32_t i = 0; i < 1<<18; ++i);
	SIO_FIFO_SPINLOCK = 0; //free lock
	SIO_GPIO_OUT_CLR = 1<<25; //turn off LED
    }
}

// crc array (replaced with real values after compile)
__attribute__((section(".crc"))) const unsigned char crc[4] = {0};
