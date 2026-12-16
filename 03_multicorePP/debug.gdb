#gdb script for rp2040 over openocd
set pagination off
target extended-remote localhost:3333

#reset the spinlock
#and FIFOS used in this example.
define resetSIO
   set *0xd0000100 = 1
   set $i = 0
   while $i < 8
      thread 2
      call (void) (volatile uint32_t) *0xd0000058
      thread 1
      call (void) (volatile uint32_t) *0xd0000058
      set $i = $i + 1
   end
end

define system_reset
   monitor reset halt
   resetSIO
end

system_reset
set pagination on
