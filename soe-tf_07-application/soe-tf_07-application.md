### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_07-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_07-application.elf  > "soe-tf\_07-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 52308	    156	   9460	  61924	   f1e4	soe-tf\_07-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_07-application.list



### DEBUG CONSOLE

\[info]  

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_07-application: Device Driver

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

\[info]    ==> Display line 1:     ACTIVIDAD 07    

\[info]    ==> Display line 2:  DEVICE DRIVER - RX 

\[info]    ==> Display line 3:   KNOWN LEN POLLING 

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 07

\[info]  Operation ...................... RECEPTION

\[info]  Transfer mode .................. POLLING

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

\[info]  I2C polling reception .......... PASS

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

\[info]  Benchmark time ................. 277 ms

\[info]  Throughput ..................... 3610.11 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 100.00 %

\[info]  CPU idle - runtime stats ....... 0.00 %

\[info]  CPU busy - Idle Hook ........... 100.00 %

\[info]  CPU spare - Idle Hook .......... 0.00 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 15.99 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 84.01 %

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

\[info]  Throughput ..................... 325.73 rx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 100.00 %

\[info]  CPU idle - runtime stats ....... 0.00 %

\[info]  CPU busy - Idle Hook ........... 100.00 %

\[info]  CPU spare - Idle Hook .......... 0.00 %

\[info]  Idle Hook calibration .......... PASS

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 1.20 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 98.80 %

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

\[info]  Producer submit time ........... 12284 us

\[info]  Total completion time .......... 12284 us

\[info]  Producer released before end ... NO

\[info]  RX data valid .................. PASS

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

