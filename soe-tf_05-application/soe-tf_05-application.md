### BUILD CONSOLE

arm-none-eabi-objdump -h -S soe-tf\_05-application.elf  > "soe-tf\_05-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 56112	    156	   9500	  65768	  100e8	soe-tf\_05-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_05-application.list



### DEBUG CONSOLE

\[info]  

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_05-application: Device Driver

\[info]  app is a (Source => TA149 - Sistemas Operativos Embebidos)

\[info]  

\[info]   I2C Gatekeeper is running - Tick \[mS] = 0

\[info]  

\[info]   Task Display is running - Tick \[mS] = 0

\[info]  

\[info]   Task EEPROM is running - Tick \[mS] = 0

\[info]  

\[info]   Task Test is running - Tick \[mS] = 0

\[info]    ==> Display command: INIT

\[info]    ==> EEPROM self-test: Address = 0x0000, Length = 16

\[info]    ==> Test commands queued

\[info]    ==> EEPROM I2C write: OK

\[info]    ==> Display LCD initialization: OK

\[info]    ==> Display line 1:     ACTIVIDAD 05    

\[info]    ==> Display line 2:  DEVICE DRIVER - TX 

\[info]    ==> Display line 3:         DMA         

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 05

\[info]  Operation ...................... TRANSMISSION

\[info]  Transfer mode .................. DMA

\[info]  Memory pool .................... NO

\[info]  Synchronization ................ GATEKEEPER TASK

\[info] ----------------------------------------------------

\[info]  Completion notification ........ PASS

\[info]  LCD command sequence ........... PASS

\[info]  EEPROM page-write ACK .......... PASS

\[info]  I2C DMA transmissions .......... PASS

\[info]  LCD visual verification ........ MANUAL

\[info]  EEPROM readback ................ ACTIVITY 07

\[info] ----------------------------------------------------

\[info]  Display commands ............... 5 / 5

\[info]  Display successful ............. 5

\[info]  Display errors ................. 0

\[info]  EEPROM commands ................ 1 / 1

\[info]  EEPROM successful .............. 1

\[info]  EEPROM errors .................. 0

\[info] ----------------------------------------------------

\[info]  I2C transactions ............... 365 / 365

\[info]  I2C successful ................. 365

\[info]  I2C errors ..................... 0

\[info]  DMA transfer starts ............ 365 / 365

\[info]  DMA TX complete callbacks ...... 365 / 365

\[info]  DMA/I2C error callbacks ........ 0

\[info]  DMA transfer timeouts .......... 0

\[info]  DMA configuration errors ....... 0

\[info]  DMA callbacks valid ............ PASS

\[info] ----------------------------------------------------

\[info]  Display queue pending .......... 0

\[info]  EEPROM queue pending ........... 0

\[info]  I2C queue pending .............. 0

\[info]  All queues empty ............... PASS

\[info] ----------------------------------------------------

\[info]  Heap configured ................ 5120 bytes

\[info]  Heap free now .................. 1032 bytes

\[info]  Heap minimum ever free ......... 1032 bytes

\[info]  Heap minimum required .......... 256 bytes

\[info]  Heap margin valid .............. PASS

\[info] ----------------------------------------------------

\[info]  Stack Display minimum free ..... 70 words

\[info]  Stack EEPROM minimum free ...... 70 words

\[info]  Stack Gatekeeper minimum free .. 72 words

\[info]  Stack Test minimum free ........ 70 words

\[info]  Stack minimum required ......... 32 words

\[info]  Stack margins valid ............ PASS

\[info] ----------------------------------------------------

\[info]  Functional test time ........... 238 ms

\[info]  Build Flash/RAM ................ SEE BUILD CONSOLE

\[info] ----------------------------------------------------

\[info]  FINAL RESULT ................... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  CPU BENCHMARK - 1 BYTE

\[info] ====================================================

\[info]  Transactions requested ......... 1000

\[info]  Transactions successful ........ 1000

\[info]  Transactions errors ............ 0

\[info]  Payload length ................. 1 bytes

\[info]  Benchmark time ................. 309 ms

\[info]  Throughput ..................... 3236.25 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 41.65 %

\[info]  CPU idle - runtime stats ....... 58.35 %

\[info]  CPU busy - Idle Hook ........... 52.37 %

\[info]  CPU spare - Idle Hook .......... 47.63 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 14.92 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 26.74 %

\[info] ----------------------------------------------------

\[info]  Benchmark result ............... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  CPU BENCHMARK - 32 BYTES

\[info] ====================================================

\[info]  Transactions requested ......... 100

\[info]  Transactions successful ........ 100

\[info]  Transactions errors ............ 0

\[info]  Payload length ................. 32 bytes

\[info]  Benchmark time ................. 310 ms

\[info]  Throughput ..................... 322.58 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 3.57 %

\[info]  CPU idle - runtime stats ....... 96.43 %

\[info]  CPU busy - Idle Hook ........... 5.20 %

\[info]  CPU spare - Idle Hook .......... 94.80 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 0.35 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 3.21 %

\[info] ----------------------------------------------------

\[info]  Benchmark result ............... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  BURST TEST - 4 x 32 BYTES

\[info] ====================================================

\[info]  Transactions requested ......... 4

\[info]  Transactions successful ........ 4

\[info]  Transactions errors ............ 0

\[info]  Gatekeeper completed ........... 4 / 4

\[info]  DMA transfer starts ............ 4 / 4

\[info]  DMA TX complete callbacks ...... 4 / 4

\[info]  DMA/I2C error callbacks ........ 0

\[info]  DMA transfer timeouts .......... 0

\[info]  DMA configuration errors ....... 0

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Producer submit time ........... 12393 us

\[info]  Total completion time .......... 12393 us

\[info]  Producer released before end ... NO

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

