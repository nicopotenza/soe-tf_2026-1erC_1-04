### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_14-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_14-application.elf  > "soe-tf\_14-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 73748	    156	  10628	  84532	  14a34	soe-tf\_14-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_14-application.list



### DEBUG CONSOLE

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_14-application: Device Driver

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

\[info]    ==> Display line 1:     ACTIVIDAD 14    

\[info]    ==> Display line 2:  DEVICE DRIVER - RX 

\[info]    ==> Display line 3:  VARIABLE LEN + DMA 

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 14

\[info]  Operation ...................... RECEPTION

\[info]  Transfer mode .................. DMA

\[info]  Receive length ................. VARIABLE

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

\[info]  Benchmark time ................. 350 ms

\[info]  Throughput ..................... 2857.14 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 42.94 %

\[info]  CPU idle - runtime stats ....... 57.06 %

\[info]  CPU busy - Idle Hook ........... 56.45 %

\[info]  CPU spare - Idle Hook .......... 43.55 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 14.41 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 28.53 %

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

\[info]  Throughput ..................... 318.47 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 5.52 %

\[info]  CPU idle - runtime stats ....... 94.48 %

\[info]  CPU busy - Idle Hook ........... 6.28 %

\[info]  CPU spare - Idle Hook .......... 93.72 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 2.76 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 2.76 %

\[info] ----------------------------------------------------

\[info]  Benchmark result ............... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  EEPROM SEGMENTED RX TEST

\[info] ====================================================

\[info]  Pattern ......................... 0x00 .. 0xFF

\[info]  Logical read length ............. 256 bytes

\[info]  Pool block size ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Bytes written ................... 256 / 256

\[info]  EEPROM write pages .............. 16 / 16

\[info]  DMA starts ...................... 24 / 24

\[info]  TX DMA callbacks ................ 16 / 16

\[info] ----------------------------------------------------

\[info]  Bytes read ...................... 256 / 256

\[info]  Physical MEM RX chunks .......... 8 / 8

\[info]  MEM RX DMA callbacks ............ 8 / 8

\[info] ----------------------------------------------------

\[info]  Pool take operations ............ 24 / 24

\[info]  Pool release operations ......... 24 / 24

\[info]  Pool buffers free ............... 4 / 4

\[info]  Pool errors ..................... 0

\[info] ----------------------------------------------------

\[info]  Exact byte order ................ PASS

\[info]  RX guard bytes .................. PASS

\[info]  Segmented EEPROM RX result ...... PASS

\[info] ====================================================

\[info] ====================================================

\[info]  VARIABLE-LENGTH RX TEST

\[info] ====================================================

\[info]  Cases requested ................ 7

\[info]  Cases passed ................... 7

\[info]  Cases failed ................... 0

\[info]  Total logical bytes ............ 636

\[info] ----------------------------------------------------

\[info]  Runtime length \[0] ............. 1 bytes

\[info]  Runtime length \[1] ............. 32 bytes

\[info]  Runtime length \[2] ............. 33 bytes

\[info]  Runtime length \[3] ............. 64 bytes

\[info]  Runtime length \[4] ............. 100 bytes

\[info]  Runtime length \[5] ............. 150 bytes

\[info]  Runtime length \[6] ............. 256 bytes

\[info] ----------------------------------------------------

\[info]  Pool block size ................ 32 bytes

\[info]  Physical RX requests ........... 23

\[info]  DMA starts ..................... 23

\[info]  RX DMA callbacks ............... 23

\[info]  Pool take operations ........... 23

\[info]  Pool release operations ........ 23

\[info]  Pool buffers free .............. 4 / 4

\[info]  Pool errors .................... 0

\[info] ----------------------------------------------------

\[info]  RX data valid .................. PASS

\[info]  RX guard bytes ................. PASS

\[info]  Variable-length RX result ...... PASS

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

\[info]  Producer submit time ........... 124 us

\[info]  Total completion time .......... 12283 us

\[info]  Producer released before end ... YES

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Pool buffers free .............. 4 / 4

\[info]  Async pending final ............ 0

\[info]  Wait driver idle ............... PASS

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

