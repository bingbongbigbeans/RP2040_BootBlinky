ENTRY(bootStage2);

MEMORY
{
    flash(rx) : ORIGIN = 0x10000000, LENGTH = 2048k
    sram(rwx) : ORIGIN = 0x20000000, LENGTH = 264k
}

SECTIONS
{
    .boot2 0x20041f00 : AT(0x10000000)
    {
        *(.boot2*)
	*(.core1*)
    }
    
    .crc 0x20041ffc : AT(0x100000fc)
    {
        *(.crc*)
    }
    
    .text :
    {
        *(.text*)
    } > flash
}
