### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_13-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_13-application.elf  > "soe-tf\_13-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 67812	    156	   9756	  77724	  12f9c	soe-tf\_13-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_13-application.list



### DEBUG CONSOLE

\[info]  

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_13-application: Device Driver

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

\[info]    ==> EEPROM prepare RX test: Address = 0x0000, Length = 32

\[info]    ==> Test commands queued

\[info]    ==> EEPROM RX test pattern write: OK

\[info]    ==> Display LCD initialization: OK

\[info]    ==> Display line 1:     ACTIVIDAD 13    

\[info]    ==> Display line 2:  DEVICE DRIVER - RX 

\[info]    ==> Display line 3:     RX POOL + DMA   

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 13

\[info]  Operation ...................... RECEPTION

\[info]  Transfer mode .................. DMA

\[info]  Receive length ................. KNOWN

\[info]  Memory pool .................... YES

\[info]  Synchronization ................ GATEKEEPER TASK

\[info] ----------------------------------------------------

\[info]  Completion notification ........ PASS

\[info]  LCD command sequence ........... PASS

\[info]  EEPROM pattern preparation ..... PASS

\[info]  EEPROM 32-byte readback ........ PASS

\[info]  RX data comparison ............. PASS

\[info]  RX buffer guard bytes .......... PASS

\[info]  RX invalid arguments ........... PASS

\[info]  I2C DMA reception .............. PASS

\[info] ----------------------------------------------------

\[info]  Display commands ............... 5 / 5

\[info]  Display successful ............. 5

\[info]  Display errors ................. 0

\[info]  EEPROM commands ................ 1 / 1

\[info]  EEPROM successful .............. 1

\[info]  EEPROM errors .................. 0

\[info] ----------------------------------------------------

\[info]  I2C transactions ............... 367 / 367

\[info]  I2C successful ................. 367

\[info]  I2C errors ..................... 0

\[info]  I2C TX preparation ............. 366 / 366

\[info]  I2C RX known-length ............ 1 / 1

\[info]  DMA starts ..................... 367 / 367

\[info]  TX DMA callbacks ............... 366 / 366

\[info]  RX DMA callbacks ............... 0 / 0

\[info]  MEM RX DMA callbacks ........... 1 / 1

\[info]  I2C/DMA errors ................. 0

\[info]  I2C transfer timeouts .......... 0

\[info] ----------------------------------------------------

\[info]  Pool blocks .................... 4 x 32 bytes

\[info]  Pool take operations ........... 367 / 367

\[info]  Pool release operations ........ 367 / 367

\[info]  Pool errors .................... 0

\[info]  Pool peak blocks used .......... 1 / 4

\[info]  Pool buffers free .............. 4 / 4

\[info]  Memory pool restored ........... PASS

\[info] ----------------------------------------------------

\[info]  Display queue pending .......... 0

\[info]  EEPROM queue pending ........... 0

\[info]  I2C queue pending .............. 0

\[info]  All queues empty ............... PASS

\[info] ----------------------------------------------------

\[info]  Heap configured ................ 5120 bytes

\[info]  Heap free now .................. 872 bytes

\[info]  Heap minimum ever free ......... 872 bytes

\[info]  Heap minimum required .......... 256 bytes

\[info]  Heap margin valid .............. PASS

\[info] ----------------------------------------------------

\[info]  Stack Display minimum free ..... 70 words

\[info]  Stack EEPROM minimum free ...... 66 words

\[info]  Stack Gatekeeper minimum free .. 70 words

\[info]  Stack Test minimum free ........ 70 words

\[info]  Stack minimum required ......... 32 words

\[info]  Stack margins valid ............ PASS

\[info] ----------------------------------------------------

\[info]  Functional test time ........... 241 ms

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

\[info]  Benchmark time ................. 347 ms

\[info]  Throughput ..................... 2881.84 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 47.55 %

\[info]  CPU idle - runtime stats ....... 52.45 %

\[info]  CPU busy - Idle Hook ........... 56.41 %

\[info]  CPU spare - Idle Hook .......... 43.59 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 21.47 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 26.08 %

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

\[info]  Benchmark time ................. 315 ms

\[info]  Throughput ..................... 317.46 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 5.62 %

\[info]  CPU idle - runtime stats ....... 94.38 %

\[info]  CPU busy - Idle Hook ........... 6.59 %

\[info]  CPU spare - Idle Hook .......... 93.41 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 2.73 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 2.89 %

\[info] ----------------------------------------------------

\[info]  Benchmark result ............... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  ASYNC RX MEMORY POOL TEST

\[info] ====================================================

\[info]  Bursts requested ............... 100

\[info]  Blocks per burst ............... 4

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Buffers acquired ............... 400 / 400

\[info]  Async RX requests submitted .... 400 / 400

\[info]  Async RX requests completed .... 400 / 400

\[info]  DMA starts ..................... 400 / 400

\[info]  RX DMA callbacks ............... 400 / 400

\[info]  Transfer errors ................ 0

\[info]  RX data errors ................. 0

\[info]  Queue peak pending ............. 4 / 4

\[info] ----------------------------------------------------

\[info]  Pool take operations ........... 400 / 400

\[info]  Pool release operations ........ 400 / 400

\[info]  Pool peak blocks used .......... 4 / 4

\[info]  Pool buffers free .............. 4 / 4

\[info]  Pool errors .................... 0

\[info]  Async pending final ............ 0

\[info]  Wait idle failures ............. 0

\[info] ----------------------------------------------------

\[info]  Async RX memory pool test ...... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  BURST TEST - 4 x 32 BYTES

\[info] ====================================================

\[info]  Transactions requested ......... 4

\[info]  Transactions submitted ......... 4

\[info]  Transactions completed ......... 4 / 4

\[info]  DMA starts ..................... 4 / 4

\[info]  RX DMA callbacks ............... 4 / 4

\[info]  Transactions errors ............ 0

\[info]  Transfer errors ................ 0

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Producer submit time ........... 119 us

\[info]  Total completion time .......... 12321 us

\[info]  Producer released before end ... YES

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Pool buffers free .............. 4 / 4

\[info]  Async pending final ............ 0

\[info]  Wait driver idle ............... PASS

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

