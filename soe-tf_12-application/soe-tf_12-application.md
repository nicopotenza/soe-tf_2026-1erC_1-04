### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_12-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_12-application.elf  > "soe-tf\_12-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 61568	    156	   9628	  71352	  116b8	soe-tf\_12-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_12-application.list



### DEBUG CONSOLE

\[info]  

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_12-application: Device Driver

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

\[info]    ==> Display line 1:     ACTIVIDAD 12    

\[info]    ==> Display line 2:  DEVICE DRIVER - RX 

\[info]    ==> Display line 3:         DMA         

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 12

\[info]  Operation ...................... RECEPTION

\[info]  Transfer mode .................. DMA

\[info]  Receive length ................. KNOWN

\[info]  Memory pool .................... NO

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

\[info]  Display queue pending .......... 0

\[info]  EEPROM queue pending ........... 0

\[info]  I2C queue pending .............. 0

\[info]  All queues empty ............... PASS

\[info] ----------------------------------------------------

\[info]  Heap configured ................ 5120 bytes

\[info]  Heap free now .................. 976 bytes

\[info]  Heap minimum ever free ......... 976 bytes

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

\[info]  Benchmark time ................. 314 ms

\[info]  Throughput ..................... 3184.71 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 42.84 %

\[info]  CPU idle - runtime stats ....... 57.16 %

\[info]  CPU busy - Idle Hook ........... 51.84 %

\[info]  CPU spare - Idle Hook .......... 48.16 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 13.91 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 28.93 %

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

\[info]  Throughput ..................... 322.58 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 4.37 %

\[info]  CPU idle - runtime stats ....... 95.63 %

\[info]  CPU busy - Idle Hook ........... 5.06 %

\[info]  CPU spare - Idle Hook .......... 94.94 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 1.48 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 2.89 %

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

\[info]  RX DMA callbacks ............... 4 / 4

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Producer submit time ........... 12417 us

\[info]  Total completion time .......... 12417 us

\[info]  Producer released before end ... NO

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

