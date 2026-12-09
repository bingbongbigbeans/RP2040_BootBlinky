#include <stdint.h>
#include <stdbool.h>

// Define necessary register addresses
//#define RESETS_RESET *(volatile uint32_t *) (0x4000c000)
#define RESETS_RESET_CLEAR *(volatile uint32_t *) (0x4000f000)
#define RESETS_RESET_DONE *(volatile uint32_t *) (0x4000c008)
#define IO_BANK0_GPIO25_CTRL *(volatile uint32_t *) (0x400140cc)
#define SIO_GPIO_OE_SET *(volatile uint32_t *) (0xd0000024)
#define SIO_GPIO_OUT_XOR *(volatile uint32_t *) (0xd000001c)
 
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

    while (true)
    {
        // Wait for some time
        for (uint32_t i = 0; i < 1<<18; ++i);

        // Flip output for GPIO 25
        SIO_GPIO_OUT_XOR = 1 << 25;
    }
}

// crc array (replaced with real values after compile)
__attribute__((section(".crc"))) const unsigned char crc[4] = {0};
