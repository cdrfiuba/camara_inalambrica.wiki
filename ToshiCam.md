ToshiCam
========

RESUMEN DEL PROYECTO
--------------------

La idea es armar una cámara (para este proyecto la cámara sería la \[\[TCM8240MD\]\] de toshiba) que permita tanto sacar video o imagen de la misma como un procesamiento de imagen mínimo (seguir una linea, seguir colores (como la AVR-Cam), activarse al haber un cambio). Esto se haría es utilizandor los 8 bits de la salida de la cámara para, por un lado hacer el procesamiento de imagen con un micro Atmega8 y por el otro transmitirla al mismo tiempo vía UART. Después es posible utilizar adaptaciones para solo sea una cámara de video con un micro más chico o solo procese con un micro más potente.

![](http://img715.imageshack.us/img715/7209/toshicam.png)
En consecuencia poseería los siguientes modos de trabajo (posibles):

- Admite un modo de no procesamiento (modo webcam) donde el formato de salida es JPEG comprimida

- Admite un modo de procesamiento y transmisión (RAW) simultáneo a menor FPS.

- Admite un modo de solo procesamiento.

Esta forma de trabajar en distintos modos busca explotar las características de la cámara, que trae una salida JPEG y las posibilidades de reprogramar el micro que la controla según lo que se necesite en el momento. El micro controlaría la cámara como se hace en el AVR-Cam, ya que posee señales de salida similares (ojo, no son iguales). En este caso la cámara si utiliza un protocolo I2C. Por su lado el micro se conectaría vía a UART para comunicarse con un usuario.

Desde el otro lado esta la serialización de la salida de la cámara. Esto sería lo único que habría que solucionar. Al principio se tomó la idea de hacerlo con un shift-register, pero el bit de stop y de start no se podían añadir por lo que buscamos un UART que lo permita, los integrados serian TL16C2550, SCC2691 o alguno que se les parezca que se pueda conseguir...

Pruebas sobre con nuestro toshicam breakout v2.1:
-------------------------------------------------

Se armó una placa de prueba (con islitas) para hacer las pruebas de comunicación de la cámara con el mbed. Las conexiones son las siguientes:

    mbed <-> Toshicam breakout v2.1
    p10-p17 <- D0-D7
    p21 -> EXT_CLK
    p22 <- ST
    p23 <- HBLK
    p24 <- VBLK
    p25 <- DCLK
    p26 <- RST
    p27 -> SCL
    p28 -> SDA
    p29 -> EN

Nota: La salida de 3.3V del mbed alimenta a la cámara en sus dos pines de Vcc.
