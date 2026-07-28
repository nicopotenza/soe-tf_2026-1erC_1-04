### BUILD CONSOLE

arm-none-eabi-size  soe-tf\_03-application.elf 

arm-none-eabi-objdump -h -S soe-tf\_03-application.elf  > "soe-tf\_03-application.list"

&#x20;  text	   data	    bss	    dec	    hex	filename

&#x20; 53652	    156	   9412	  63220	   f6f4	soe-tf\_03-application.elf

Finished building: default.size.stdout

&#x20;

Finished building: soe-tf\_03-application.list



### DEBUG CONSOLE

\[info]  

\[info] app\_init is running - Tick \[mS] = 0

\[info]  app is a RTOS - Event-Triggered Systems (ETS)

\[info]  app is a SOE-TF\_03-application: Device Driver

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

\[info]    ==> Display line 1:     ACTIVIDAD 03    

\[info]    ==> Display line 2:  DEVICE DRIVER - TX 

\[info]    ==> Display line 3:      INTERRUPT      

\[info]    ==> Display line 4:   GATEKEEPER TASK   

\[info] ====================================================

\[info]  DEVICE DRIVER TEST REPORT

\[info] ====================================================

\[info]  Activity ....................... 03

\[info]  Operation ...................... TRANSMISSION

\[info]  Transfer mode .................. INTERRUPT

\[info]  Memory pool .................... NO

\[info]  Synchronization ................ GATEKEEPER TASK

\[info] ----------------------------------------------------

\[info]  Completion notification ........ PASS

\[info]  LCD command sequence ........... PASS

\[info]  EEPROM page-write ACK .......... PASS

\[info]  I2C interrupt transmissions .... PASS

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

\[info]  TX complete IRQ callbacks ...... 365 / 365

\[info]  Error IRQ callbacks ............ 0

\[info]  Interrupt transfer timeouts .... 0

\[info]  Interrupt callbacks valid ...... PASS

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

\[info]  Benchmark time ................. 308 ms

\[info]  Throughput ..................... 3246.75 tx/s

\[info] ----------------------------------------------------

\[info]  CPU busy - runtime stats ....... 41.44 %

\[info]  CPU idle - runtime stats ....... 58.56 %

\[info]  CPU busy - Idle Hook ........... 51.60 %

\[info]  CPU spare - Idle Hook .......... 48.40 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 14.60 %

\[info]  Task Display runtime ........... 0.00 %

\[info]  Task EEPROM runtime ............ 0.00 %

\[info]  I2C Gatekeeper runtime ......... 26.84 %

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

\[info]  CPU busy - runtime stats ....... 3.60 %

\[info]  CPU idle - runtime stats ....... 96.40 %

\[info]  CPU busy - Idle Hook ........... 10.29 %

\[info]  CPU spare - Idle Hook .......... 89.71 %

\[info]  Idle Hook calibration .......... PASS

\[info] ----------------------------------------------------

\[info]  Task Test runtime .............. 0.39 %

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

\[info]  TX complete IRQ callbacks ...... 4 / 4

\[info]  Error IRQ callbacks ............ 0

\[info]  Interrupt transfer timeouts .... 0

\[info]  Payload length ................. 32 bytes

\[info] ----------------------------------------------------

\[info]  Producer submit time ........... 12405 us

\[info]  Total completion time .......... 12405 us

\[info]  Producer released before end ... NO

\[info] ----------------------------------------------------

\[info]  Burst result ................... PASS

\[info] ====================================================

