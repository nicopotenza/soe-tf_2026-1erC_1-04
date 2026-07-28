### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_06-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_06-application.elf  > "soe-tf\_06-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 61776	    156	   9604	  71536	  11770	soe-tf\_06-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_06-application.list



### DEBUG CONSOLE

\[info]  

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_06-application: Device Driver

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

\[info]    ==> Display line 1:     ACTIVIDAD 06    

\[info]    ==> Display line 2:  DEVICE DRIVER - TX 

\[info]    ==> Display line 3:   MEMORY POOL+DMA   

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 06

\[info]  Operation ...................... TRANSMISSION

\[info]  Transfer mode .................. DMA

\[info]  Memory pool .................... YES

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

\[info]  Pool blocks .................... 4 x 32 bytes

\[info]  Pool take operations ........... 365 / 365

\[info]  Pool release operations ........ 365 / 365

\[info]  Pool errors .................... 0

\[info]  Pool peak blocks used .......... 1 / 4

\[info]  Pool buffers free .............. 4 / 4

\[info]  Memory pool restored ........... PASS

\[info] ----------------------------------------------------

\[info]  Display queue pending .......... 0

\[info]  EEPROM queue pending ........... 0

\[info]  I2C queue pending .............. 0

\[info]  Request queues empty ........... PASS

\[info] ----------------------------------------------------

\[info]  Heap configured ................ 5120 bytes

\[info]  Heap free now .................. 928 bytes

\[info]  Heap minimum ever free ......... 928 bytes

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

\[info]  Benchmark time ................. 341 ms

\[info]  Throughput ..................... 2932.55 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 46.93 %

\[info]  CPU idle - runtime stats ....... 53.07 %

\[info]  CPU busy - Idle Hook ........... 56.65 %

\[info]  CPU spare - Idle Hook .......... 43.35 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 17.82 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 29.11 %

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

\[info]  Benchmark time ................. 314 ms

\[info]  Throughput ..................... 318.47 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 5.66 %

\[info]  CPU idle - runtime stats ....... 94.34 %

\[info]  CPU busy - Idle Hook ........... 6.01 %

\[info]  CPU spare - Idle Hook .......... 93.99 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 2.45 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 3.21 %

\[info] ----------------------------------------------------

\[info]  Benchmark result ............... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  ASYNC MEMORY POOL TEST

\[info] ====================================================

\[info]  Bursts requested ............... 100

\[info]  Blocks per burst ............... 4

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Buffers acquired ............... 400 / 400

\[info]  Async requests submitted ....... 400 / 400

\[info]  Async requests completed ....... 400 / 400

\[info]  DMA transfer starts ............ 400 / 400

\[info]  DMA TX complete callbacks ...... 400 / 400

\[info]  DMA/I2C error callbacks ........ 0

\[info]  DMA transfer timeouts .......... 0

\[info]  DMA configuration errors ....... 0

\[info]  Queue peak pending .............. 4 / 4

\[info] ----------------------------------------------------

\[info]  Pool take operations ........... 400 / 400

\[info]  Pool release operations ........ 400 / 400

\[info]  Pool peak blocks used .......... 4 / 4

\[info]  Pool buffers free .............. 4 / 4

\[info]  Pool errors .................... 0

\[info]  Wait idle failures ............. 0

\[info] ----------------------------------------------------

\[info]  Async memory pool test ......... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  BURST TEST - 4 x 32 BYTES

\[info] ====================================================

\[info]  Transactions requested ......... 4

\[info]  Transactions submitted ......... 4

\[info]  Transactions completed ......... 4 / 4

\[info]  Transactions errors ............ 0

\[info]  DMA transfer starts ............ 4 / 4

\[info]  DMA TX complete callbacks ...... 4 / 4

\[info]  DMA/I2C error callbacks ........ 0

\[info]  DMA transfer timeouts .......... 0

\[info]  DMA configuration errors ....... 0

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Producer submit time ........... 110 us

\[info]  Total completion time .......... 13092 us

\[info]  Producer released before end ... YES

\[info] ----------------------------------------------------

\[info]  Pool buffers free .............. 4 / 4

\[info]  Wait driver idle ............... PASS

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

