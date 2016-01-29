AVRCam Criollo
==============

ATtiny
------

Mientras resetea al ATmega8 configura el CK externo en el sensor (OV6620) de imagen para que se lo provea al AVR y termina. Esto lo hace configurando un par de registros del sensor por medio de una comunicación I2C (o SCCB). El archivo con el programa es el AVRcam\_tiny12.asm. Los registros que configura son 2 y son:

-   Registro: 0x13 &lt;- valor: 0x05 (configura salida digital)
-   Registro: 0x3F &lt;- valor: 0x42 (configura el CK principal del sensor como salida en el pin FODD y control de salida del CCIR656).

Luego de realizar esto el ATtiny se queda en un loop por siempre (escribiendo y borrando el bit PB3). Una optimización sería mandarlo a dormir.
Tanto el sensor, como el ATmega8 y el ATtiny estan conectados a un mismo bus I2C. Este bus se usa para que los micros configuren al sensor.

ATmega8
-------

### Main.c

los archivos de programación constan de un main que posee las inicializaciones y despues una llamada a una funcion aparte (Exec\_run() en el archivo Executive.c)

### Executive.c

Este contiene a la función exec\_run llamada desde el main.c. Contiene el loop infinito del programa y atiende a los distintos eventos que puedan surgir (Exec\_eventFifo). Posee una cola de eventos y los va procesando. Atiende diferencialmente a ciertos eventos (profundizar).

Los eventos se leen en la variable (eventGenerated) que toma el valor de salida de la funcion para leer la cola (Exec\_readEventFifo()). Con el valor de esta variable entra en switch donde se elige con que función atender el evento. Los eventos pueden ser:

-   EV\_DUMP\_FRAME
-   EV\_ENABLE\_TRACKING
-   EV\_DISABLE\_TRACKING
-   EV\_ACQUIRE\_LINE\_COMPLETE
-   EV\_ACQUIRE\_FRAME\_COMPLETE
-   EV\_PROCESS\_LINE\_COMPLETE
-   EV\_PROCESS\_FRAME\_COMPLETE
-   EV\_SERIAL\_DATA\_RECEIVED
-   EV\_SERIAL\_DATA\_PENDING\_TX

Para escribir en la cola existe la función Exec\_writeEventFifo().

### Uartinterface.c

Posee una función de inicilización (UartInt\_init()) que configura la conexion de 115.2 kbps de 8 bit sin paridad con bit de stop.

Después posse una función de transmitir (UartInit\_txByte()) que se encarga de transmitir el dato de 8 bits.

Se define una rutina de interrupción de recepción por puerto serie (). Entre otras cosas se reciben los eventos y se guardan en la cola de eventos (Exec\_EventFifo). El resto hay que ampliar.

COMENTARIO: dado que utiliza una conexion a 115.2 kbps se hace ideal la utilizacion de conexion inalámbrica Zigbee
COMENTARIO2: se puede configurar el bit de paridad en esta parte de ser necesario (por una conexion inalambrica)

### I2CInterface.c

En esta interfaz se definen las funciones de inicialización (I2CInt\_init()), de escritura (I2CInt\_writeData()) y lectura (I2CInt\_readData()). Además incorpora una función para saber si el canal I2C se encuentra ocupado (I2CInt\_isI2cBusy()) y la rutina para antención de interrupción I2C.

### CamConfig.c

Hay una función (CamConfig\_init()) que inicializa los valores de los registros. Los registros y los valores que se les configuran son:

-   Registro: 0x14 &lt;- Valor: 0x20 (Formato QCIF 176x144)
-   Registro: 0x39 &lt;- Valor: 0x40 (PCLK disponible sólo mientras HREF permanezca en alto)
-   Registro: 0x12 &lt;- Valor: 0x28 (Video Data Output: RGB)
-   Registro: 0x28 &lt;- Valor: 0x05 (Por el canal Y sale sólo G, por el canal UV sale sólo B y R alternándose)
-   Registro: 0x13 &lt;- Valor: 0x01 (Habilita el modo de Autoajuste)

Para hacer esto utiliza la función CamConfig\_setCamReg() que completa una mima estructura (tipo i2cCmd) con el registro y valor y lo escribe en una cola de configuraciones (CamConfig\_txFifo). La función para escribir en esa cola es CamConfig\_writeTxFifo() cuya salida booleana indica si pudo escribir sobre la cola o esta se encuentra ya llena.

Para enviar esta cola mediante I2C se utiliza la función CamConfig\_sendFifoCmds() que va leyendo de a una los elementos de la cola con la función i2cCmd\_t CamConfig\_readTxFifo().

Cabe aclarar que en un esquema de Bayer en realidad para las líneas impares (que salen por el puerto Y) se intercalan el G con el R, mientras que en las líneas pares (puerto UV) se intercalan B y G. Este filtro que deja pasar los colores siguiendo esta secuencia es colocado delante en el sensor. Lo que se configuró es a los efectos de como salen los datos del sensor. Es decir, por el puerto Y en un ciclo de PCLK sale el G de la línea i, en el siguiente ciclo de PCLK sale el G de la línea i+1, en el que sigue sale el G de la línea i y así sucesivamente.

Hay que decir, que aunque no se modifica por esta función el registro 0x11 (Clock Rate Control) tiene por defecto el valor 0x00 que determina que el clock de pixel (PCLK) sea de 4.434MHz (un cuarto de la frecuencia del sensor y del micro).

COMENTARIO: este archivo es el que vamos a tener que modificar seguro (solo los valores de los registros) por haber cambiado de sensor.

### DebugInterface.c

Este archivo tiene una única función que se llama DebugInt\_init(). Esta función hace titilar 4 veces al led conectado al pin PD6. Entre el encendido y el apagado del led utiliza un delay definido en Utility.c. Lo que indica con esta acción es que el sistema esta disponible para ser reprogramado si es necesario.

### Utility.c

Este archivo define sólo una función llamada Utility\_delay().

### CamInterface.c

Como se definió en CamConfig.c, la imágen viene como un stream RGB y en formato QCIF (176 pixels de ancho x 144 pixels de alto). El color G sale por el puerto Y (Y0:7) del sensor de imagen y los colores B y R salen por el puerto UV (UV0:7). El puerto B del Atmega8 se conecta recibe al primero y el puerto C al segundo. Por otro lado, por el puerto D se reciben los clocks de la imagen (VSYNC, PCLK y HREF) y otras dos señales de control. En la table 8 (Nota 3) de la hoja de datos del sensor se puede analizar como se recibe la imagen. Antes de continuar es necesario mencionar que la cámara por cada pixel de la imagen sólo tiene uno de los 3 colores (RGB) pues sino sería necesario tener 3 sensores de imagen, uno para cada color. Por esta razón, delante de cada pixel se coloca un filtro de color para que reciba sólo uno de los 3 colores y de éste mide la intensidad. Luego, en función de la intensidad medida y de los colores e intensidades medidos en los pixeles vecinos se determinan los dos colores restantes del pixel en cuestión.
La función CamInt\_init() inicializa los puertos mencionados (configurando cada pin como entrada o salida) y los timers. Al timer1 lo configura con clock externo de modo que cuente cada vez que llegue un flanco ascendente de PCLK. También configura las interrupciones externas, siendo T1 disparada por los flancos ascendentes de HREF y T0 por los de VSYNC. Por último, se configura el timer0 con fuente externa que viene de HREF. Luego setea el modo de sleep, poniendo éste en modo idle para que pueda ser \_despertado\_por interrupciones tanto externas como internas. Por último, define un array llamado colorMap que usará para el seguimiento de colores e inicializa todos sus elementos a 0 y luego lee el mapa de colores de la eeprom y la copia en el array.

### CamInterface.S (*segun el Makefile este archivo no se utiliza*)

Este archivo esta escrito en assembler.
Aquí estan definidas las rutinas de interrupción externa T1 y T0. Estas rutinas sólo incluyen una instrucción *reti* pues estas interrupciones sólo se utilizan para regresar de un sleep.
También se definen aquí la función CamInt\_waitForNewFrame() y CamInt\_acquireLine(). La primera manda a un estado de sleep al Atmega8 hasta que comience un nuevo frame (indicado por interrupción en T0). La segunda, cuando es llamada habilita la interrupción por PCK (int0), manda al micro a dormir y este se despertará cuando llegue un flanco en dicha interrupción externa y al volver al punto en el que estaba en esta misma función se deshabilita dicha fuente de interrupción.
