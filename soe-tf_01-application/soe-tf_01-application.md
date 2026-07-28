### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_01-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_01-application.elf  > "soe-tf\_01-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 46076	    156	   9380	  55612	   d93c	soe-tf\_01-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_01-application.list



### DEBUG CONSOLE

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_01-application: Device Driver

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

\[info]    ==> EEPROM I2C polling write: OK

\[info]    ==> Test commands queued

\[info]    ==> Display LCD initialization: OK

\[info]    ==> Display line 1:     ACTIVIDAD 01    

\[info]    ==> Display line 2:  DEVICE DRIVER - TX 

\[info]    ==> Display line 3:       POLLING       

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 01

\[info]  Operation ...................... TRANSMISSION

\[info]  Transfer mode .................. POLLING

\[info]  Memory pool .................... NO

\[info]  Synchronization ................ GATEKEEPER TASK

\[info] ----------------------------------------------------

\[info]  Completion notification ........ PASS

\[info]  LCD command sequence ........... PASS

\[info]  EEPROM page-write ACK .......... PASS

\[info]  I2C polling transmissions ...... PASS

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

\[info] ----------------------------------------------------

\[info]  Display queue pending .......... 0

\[info]  EEPROM queue pending ........... 0

\[info]  I2C queue pending .............. 0

\[info]  All queues empty ............... PASS

\[info] ----------------------------------------------------

\[info]  Heap configured ................ 5120 bytes

\[info]  Heap free now .................. 1040 bytes

\[info]  Heap minimum ever free ......... 1040 bytes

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

\[info]  Benchmark time ................. 276 ms

\[info]  Throughput ..................... 3623.19 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 100.00 %

\[info]  CPU idle - runtime stats ....... 0.00 %

\[info]  CPU busy - Idle Hook ........... 100.00 %

\[info]  CPU spare - Idle Hook .......... 0.00 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 11.76 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 88.24 %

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

\[info]  Benchmark time ................. 307 ms

\[info]  Throughput ..................... 325.73 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 100.00 %

\[info]  CPU idle - runtime stats ....... 0.00 %

\[info]  CPU busy - Idle Hook ........... 100.00 %

\[info]  CPU spare - Idle Hook .......... 0.00 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 1.40 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 98.60 %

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

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Producer submit time ........... 12275 us

\[info]  Total completion time .......... 12275 us

\[info]  Producer released before end ... NO

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

