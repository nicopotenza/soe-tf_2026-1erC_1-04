# FIUBA - Electrónica - Sistemas Operativos Embebidos

## 

## Trabajo Final - Device Driver de FreeRTOS

### 

### 2026 - 1° Cuatrimestre - Curso 1 - Grupo 4

### 

### Integrantes del grupo

|Padrón|Apellidos, Nombres|Fecha|Deadline|
|-|-|:-:|:-:|
|97024|Potenza, Nicolás Alejandro||12 AGO 26|



\---



## Comparación de las actividades de transmisión I2C

Se evaluaron seis implementaciones del driver de transmisión I2C, combinando tres mecanismos de transferencia —*polling*, interrupciones y DMA— con y sin *memory pool*. En todos los casos se utilizó una tarea *Gatekeeper* como único punto de acceso al periférico I2C.

### 

### Pruebas realizadas

En las seis actividades se ejecutó una prueba funcional completa sobre el LCD y la EEPROM. En todos los casos se completaron correctamente las 365 transacciones I2C previstas, sin errores, y el ensayo funcional finalizó en 238 ms.

También se realizaron dos ensayos de carga utilizando transferencias repetitivas de 1 byte y de 32 bytes. Para cada caso se midieron el *throughput* y la disponibilidad de CPU estimada mediante el *Idle Hook*. Los resultados fueron:



|Act.|Transferencia|Pool|1 byte \[tx/s]|CPU libre 1 byte|32 bytes \[tx/s]|CPU libre 32 bytes|
|-|-|-|-:|-:|-:|-:|
|01|Polling|No|3623,19|0,00 %|325,73|0,00 %|
|02|Polling|Sí|3246,75|0,00 %|322,58|0,00 %|
|03|Interrupciones|No|3246,75|48,40 %|322,58|89,71 %|
|04|Interrupciones|Sí|2941,18|43,79 %|319,49|88,73 %|
|05|DMA|No|3236,25|47,63 %|322,58|94,80 %|
|06|DMA|Sí|2932,55|43,35 %|318,47|93,99 %|



El *polling* obtuvo el mayor *throughput*, especialmente para transferencias de 1 byte, pero mantuvo la CPU ocupada durante todo el ensayo. Las implementaciones por interrupciones y DMA presentaron un *throughput* similar para bloques de 32 bytes, pero liberaron una fracción importante del tiempo de CPU. Para esta longitud, DMA presentó la mayor disponibilidad de CPU.

Las actividades con *memory pool* incorporaron además una prueba asíncrona de 100 ráfagas de cuatro bloques de 32 bytes. En los casos 02, 04 y 06 se procesaron correctamente las 400 solicitudes, se alcanzó una ocupación máxima de 4/4 bloques y 4/4 solicitudes pendientes, y el pool fue restaurado completamente al finalizar.



### Ensayo de ráfaga de cuatro bloques



Para evaluar el desacoplamiento entre la tarea productora y la transferencia física se midió el tiempo necesario para solicitar cuatro transmisiones de 32 bytes y el tiempo total hasta completar la última transferencia.



|Act.|Transferencia|API utilizada|Tiempo del productor|Tiempo total|
|-|-|-|-:|-:|
|01|Polling|Síncrona|12.275 µs|12.275 µs|
|02|Polling + pool|Asíncrona|12.306 µs|12.315 µs|
|03|Interrupciones|Síncrona|12.405 µs|12.405 µs|
|04|Interrupciones + pool|Asíncrona|**101 µs**|12.327 µs|
|05|DMA|Síncrona|12.393 µs|12.393 µs|
|06|DMA + pool|Asíncrona|**110 µs**|13.092 µs|



En *polling*, la API asíncrona no produjo un desacoplamiento temporal apreciable, ya que la *Gatekeeper* permanece ejecutando la transferencia bloqueante. En cambio, con interrupciones y DMA, el *memory pool* junto con la API asíncrona permitió que la tarea productora entregara las cuatro solicitudes en aproximadamente 100 µs y continuara su ejecución mientras la *Gatekeeper* completaba las transferencias.



### Uso de memoria



|Act.|Flash \[bytes]|RAM \[bytes]|
|-|-:|-:|
|01|46.232|9.536|
|02|51.444|9.624|
|03|53.808|9.568|
|04|59.264|9.664|
|05|56.268|9.656|
|06|61.932|9.760|



Las variantes con *memory pool* requieren mayor memoria de programa y una pequeña cantidad adicional de RAM. Su principal ventaja no es aumentar la velocidad del bus, sino permitir una gestión segura de la propiedad y vida útil de los buffers y, cuando se combina con mecanismos no bloqueantes como interrupciones o DMA, desacoplar efectivamente a la tarea productora de la transferencia física.



\---



## Comparación de las actividades de recepción I2C



Se evaluaron ocho implementaciones del driver de recepción I2C, combinando tres mecanismos de transferencia —*polling*, interrupciones y DMA—, el uso o no de *memory pool* y, en las actividades 11 y 14, el soporte de longitudes variables en tiempo de ejecución. En todos los casos se utilizó una tarea *Gatekeeper* como único punto de acceso al periférico I2C.

La matriz de actividades evaluadas fue:



|Act.|Transferencia|Pool|Longitud|
|-|-|-|-|
|07|Polling|No|Conocida|
|08|Polling|Sí|Conocida|
|09|Interrupciones|No|Conocida|
|10|Interrupciones|Sí|Conocida|
|11|Interrupciones|Sí|Variable|
|12|DMA|No|Conocida|
|13|DMA|Sí|Conocida|
|14|DMA|Sí|Variable|



### Pruebas realizadas



En las ocho actividades se ejecutó una prueba funcional completa sobre el LCD y la EEPROM. En las versiones finales validadas, todas las actividades completaron correctamente las transacciones previstas, sin errores de I2C y con restauración completa de las colas y, cuando correspondía, del *memory pool*.

También se realizaron dos ensayos de carga utilizando recepciones repetitivas de 1 byte y de 32 bytes. Para cada caso se midieron el *throughput* y la disponibilidad de CPU estimada mediante el *Idle Hook*. Los resultados fueron:



|Act.|Transferencia|Pool|Longitud|1 byte \[rx/s]|CPU libre 1 byte|32 bytes \[rx/s]|CPU libre 32 bytes|
|-|-|-|-|-:|-:|-:|-:|
|07|Polling|No|Conocida|3610,11|0,00 %|325,73|0,00 %|
|08|Polling|Sí|Conocida|3225,81|0,00 %|321,54|0,00 %|
|09|Interrupciones|No|Conocida|3184,71|48,62 %|322,58|90,14 %|
|10|Interrupciones|Sí|Conocida|2873,56|43,92 %|318,47|88,89 %|
|11|Interrupciones|Sí|Variable|2857,14|43,79 %|318,47|88,90 %|
|12|DMA|No|Conocida|3184,71|48,16 %|322,58|94,94 %|
|13|DMA|Sí|Conocida|2881,84|43,59 %|317,46|93,41 %|
|14|DMA|Sí|Variable|2857,14|43,55 %|318,47|93,72 %|



El *polling* obtuvo el mayor *throughput* en las recepciones de 1 byte, pero mantuvo la CPU ocupada durante todo el ensayo. Las implementaciones por interrupciones y DMA presentaron un *throughput* muy similar, especialmente para bloques de 32 bytes, pero dejaron disponible una fracción importante del tiempo de CPU.

Para recepciones de 32 bytes, DMA presentó la mayor disponibilidad de CPU. Comparando las variantes sin pool, las actividades 09 y 12 obtuvieron el mismo *throughput* medido —322,58 rx/s—, pero la CPU libre aumentó de 90,14 % con interrupciones a 94,94 % con DMA.

El *memory pool* introdujo un costo visible principalmente en las transferencias cortas. En polling, el *throughput* de 1 byte disminuyó aproximadamente un 10,6 % entre las actividades 07 y 08. En interrupciones disminuyó aproximadamente un 9,8 % entre 09 y 10, y en DMA aproximadamente un 9,5 % entre 12 y 13. Para 32 bytes, la penalización se mantuvo cercana al 1–2 %.



### Pruebas del memory pool



Las actividades 08, 10, 11, 13 y 14 incorporaron una prueba asíncrona de 100 ráfagas de cuatro bloques de 32 bytes.

En todos los casos se procesaron correctamente las 400 solicitudes, se alcanzó una ocupación máxima de 4/4 bloques y 4/4 solicitudes pendientes, no se detectaron errores de datos ni de transferencia y el pool fue restaurado completamente al finalizar.

El resultado muestra que el *memory pool* permite mantener buffers de recepción independientes mientras las solicitudes permanecen pendientes y evita que la tarea productora deba conservar la validez de un buffer propio durante toda la transferencia física.



### Recepción de longitud variable



Las actividades 11 y 14 extendieron la recepción para aceptar una longitud definida en tiempo de ejecución que puede superar el tamaño de un bloque individual del pool.

El tamaño de bloque se mantuvo en 32 bytes, pero dejó de actuar como longitud máxima de la transferencia. Una recepción lógica mayor se divide internamente en múltiples recepciones físicas, reutilizando los bloques del pool una vez que cada fragmento fue recibido y copiado en el offset correspondiente del buffer final.

Se probaron las siguientes longitudes:



|Longitud lógica|Transferencias físicas de hasta 32 bytes|
|-:|-:|
|1 byte|1|
|32 bytes|1|
|33 bytes|2|
|64 bytes|2|
|100 bytes|4|
|150 bytes|5|
|256 bytes|8|



Las siete pruebas totalizaron 636 bytes lógicos y 23 transferencias físicas. Tanto en la actividad 11 por interrupciones como en la 14 por DMA se completaron correctamente las 23 recepciones, con igual cantidad de adquisiciones y liberaciones del pool y restauración final de 4/4 bloques.

Para validar que los bloques no fueran sobrescritos antes de ser consumidos ni concatenados en un orden incorrecto, se agregó una prueba específica con EEPROM. Se escribió un patrón incremental de 256 bytes, `0x00` a `0xFF`, y se realizó una única lectura lógica de 256 bytes. El driver la resolvió mediante ocho recepciones físicas de 32 bytes y el resultado final conservó exactamente el orden original, sin desbordamiento de los *guard bytes*.

El soporte de longitud variable no produjo una penalización apreciable para las transferencias comparables de 1 y 32 bytes. Las actividades 11 y 14 mantuvieron prácticamente el mismo rendimiento que sus equivalentes de longitud conocida, 10 y 13 respectivamente.



### Ensayo de ráfaga de cuatro bloques



Para evaluar el desacoplamiento entre la tarea productora y la transferencia física se midió el tiempo necesario para solicitar cuatro recepciones de 32 bytes y el tiempo total hasta completar la última transferencia.



|Act.|Transferencia|API utilizada|Tiempo del productor|Tiempo total|Productor liberado antes del final|
|-|-|-|-:|-:|-|
|07|Polling|Síncrona|12.284 µs|12.284 µs|No|
|08|Polling + pool|Asíncrona|12.267 µs|12.274 µs|Sí, sin ventaja práctica|
|09|Interrupciones|Síncrona|12.395 µs|12.395 µs|No|
|10|Interrupciones + pool|Asíncrona|**112 µs**|12.437 µs|Sí|
|11|Interrupciones + pool, longitud variable|Asíncrona|**113 µs**|12.407 µs|Sí|
|12|DMA|Síncrona|12.417 µs|12.417 µs|No|
|13|DMA + pool|Asíncrona|**119 µs**|12.321 µs|Sí|
|14|DMA + pool, longitud variable|Asíncrona|**124 µs**|12.283 µs|Sí|



En *polling*, la API asíncrona de la actividad 08 solo produjo una diferencia de 7 µs entre el tiempo de envío de las solicitudes y el tiempo total. La *Gatekeeper* permanece ejecutando una operación bloqueante y, por lo tanto, no existe un desacoplamiento temporal significativo.

Con interrupciones y DMA, el *memory pool* junto con la API asíncrona permitió que la tarea productora entregara las cuatro solicitudes en aproximadamente 110–125 µs y continuara su ejecución mientras la *Gatekeeper* completaba las recepciones.

El tiempo total de la ráfaga se mantuvo cercano a 12,3 ms en todos los casos. Por lo tanto, el beneficio del pool y de la API asíncrona no consiste en acelerar el bus I2C, sino en liberar a la tarea productora mientras la transferencia física continúa.



### Comparación por mecanismo de transferencia



#### Longitud conocida sin memory pool: 07 vs 09 vs 12



La comparación directa entre polling, interrupciones y DMA sin pool muestra que el polling presenta el mayor rendimiento para 1 byte, pero consume toda la CPU disponible durante la transferencia.

Interrupciones y DMA reducen levemente el *throughput* de 1 byte, pero permiten ejecutar otras tareas mientras la transferencia está en curso. Para 32 bytes, el rendimiento de interrupciones y DMA fue idéntico en los ensayos medidos, mientras que DMA dejó aproximadamente 4,8 puntos porcentuales adicionales de CPU libre.



#### Longitud conocida con memory pool: 08 vs 10 vs 13



Con pool, el polling continúa ocupando el 100 % de la CPU y no logra desacoplar de forma práctica al productor.

Interrupciones y DMA permiten mantener cuatro buffers pendientes de forma segura y liberar al productor inmediatamente después de encolar las solicitudes. En 32 bytes, DMA volvió a ofrecer la mayor disponibilidad de CPU, con 93,41 % frente a 88,89 % de interrupciones.



#### Interrupciones: 09 vs 10 vs 11



La incorporación del pool entre 09 y 10 agrega costo de copia y gestión de buffers, especialmente visible en 1 byte, pero habilita una API asíncrona con propiedad de buffer controlada por el driver.

La actividad 11 agrega segmentación para longitudes mayores que 32 bytes. Para longitudes de hasta un bloque, el rendimiento permanece prácticamente igual al de la actividad 10.



#### DMA: 12 vs 13 vs 14



La actividad 12 presenta la mayor eficiencia de CPU de las variantes sin pool. La actividad 13 agrega gestión segura de buffers y desacoplamiento del productor con una penalización moderada en transferencias cortas.

La actividad 14 agrega recepción de longitud variable y segmentación en bloques reutilizables. Para transferencias de 1 y 32 bytes mantiene prácticamente el mismo rendimiento que la actividad 13, pero permite gestionar transferencias lógicas mayores que la capacidad simultánea del pool.



### Observación específica del backend DMA



Durante la validación de la actividad 12 se detectó un problema reproducible al ejecutar una recepción DMA de 1 byte seguida de una recepción DMA de 32 bytes. La primera recepción larga presentaba un byte inicial incorrecto, mientras que las recepciones posteriores de 32 bytes eran correctas.

La prueba dirigida confirmó que el problema dependía de la transición entre longitudes distintas y no de un retardo temporal entre operaciones.

La recepción genérica fue corregida utilizando:



```c
HAL\_I2C\_Master\_Seq\_Receive\_DMA(
    \&hi2c1,
    address,
    buffer,
    length,
    I2C\_FIRST\_AND\_LAST\_FRAME);
```



De esta manera, cada solicitud de recepción se trata explícitamente como una trama I2C completa e independiente. Luego de la modificación pasaron las transiciones de 1 a 32 bytes, las recepciones consecutivas de 32 bytes y el ensayo de ráfaga completo. Esta corrección se mantuvo en las actividades 13 y 14.



### Uso de memoria



Los valores se calcularon como `Flash = text + data` y `RAM = data + bss`, utilizando los últimos builds validados de cada actividad.



|Act.|Flash \[bytes]|RAM \[bytes]|
|-|-:|-:|
|07|52.464|9.616|
|08|58.416|9.728|
|09|57.276|9.648|
|10|63.320|9.760|
|11|68.952|10.632|
|12|61.724|9.784|
|13|67.968|9.912|
|14|73.904|10.784|



Las variantes con *memory pool* requieren más memoria de programa y una pequeña cantidad adicional de RAM para los bloques y estructuras de gestión.

Las actividades 11 y 14 presentan un incremento mayor porque, además del soporte de longitud variable, incluyen instrumentación específica de prueba y buffers estáticos de 256 bytes utilizados para validar la recepción segmentada. Por este motivo, la diferencia de memoria respecto de 10 y 13 no debe interpretarse como el costo puro de la funcionalidad de longitud variable.



### Conclusiones



El *polling* ofrece la implementación más simple y el mayor *throughput* para recepciones muy cortas, pero bloquea a la *Gatekeeper* y consume prácticamente toda la CPU disponible durante una carga sostenida.



Las interrupciones permiten liberar una fracción importante de CPU manteniendo un rendimiento similar para bloques de 32 bytes.



DMA presenta un comportamiento comparable en *throughput*, pero ofrece la mayor disponibilidad de CPU para transferencias de mayor longitud.



El *memory pool* no incrementa la velocidad del bus y agrega costo de gestión y copia, particularmente visible en transferencias de 1 byte. Su principal ventaja es controlar explícitamente la propiedad y vida útil de los buffers y permitir mantener múltiples solicitudes pendientes de forma segura.

Cuando el pool se combina con un backend no bloqueante —interrupciones o DMA—, la tarea productora queda efectivamente desacoplada de la recepción física. En los ensayos de cuatro bloques, el tiempo de envío de solicitudes se redujo de aproximadamente 12,3 ms a cerca de 0,12 ms, mientras la transferencia física continuó en segundo plano.



El soporte de longitud variable permite que una transferencia lógica supere el tamaño individual y la capacidad simultánea del pool. Los bloques son adquiridos, recibidos, copiados, liberados y reutilizados sucesivamente, sin limitar la longitud total a 32 ni a 128 bytes. La validación con EEPROM confirmó una lectura de 256 bytes segmentada en ocho bloques, preservando exactamente el orden de los datos.



Como resultado general, la actividad 14 constituye la implementación RX más completa y flexible, combinando DMA, *memory pool*, desacoplamiento asíncrono y recepción de longitud variable. Su costo es una mayor complejidad y uso de memoria. Cuando la longitud es conocida y no se necesita mantener múltiples recepciones pendientes, la actividad 12 ofrece una alternativa más simple y con muy buena disponibilidad de CPU.

