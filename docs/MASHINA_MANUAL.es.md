# MASHINA SEQUENCER — Manual de usuario

Caja de ritmos por muestras y secuenciador MIDI para M-VAVE FM1: una pista, 16 pads de dos capas, 16 posiciones de muestras compartidas y ocho kits USER. Versión v1.0; la temporización y compatibilidad dependen del equipo.

## 1. Primeros pasos

**Cada instalación del firmware borra las muestras, patrones, canciones, asignaciones LIVE y ajustes globales del secuenciador.** Antes de actualizar, usa Web Library > BACKUP > Read and save complete backup y restaura después. Las muestras de usuario NO se conservan al instalar. En versiones antiguas sin copia de secuencias, usa datos de prueba y su herramienta de copia correspondiente.

Carga USER 01 STARTER KIT. En SEQ, elige pad 1 con ALGORITHM y paso 1 con SELECT; gira K1 de OFF a ON. Añade golpes en 5, 9 y 13 y en otro pad. PLAY inicia/detiene; mantenlo pulsado durante la reproducción para reiniciar. SAVE abre el nombre: SELECT posición, K1 carácter, OCT+ confirma, OCT− cancela. GLO + OCT− es pánico. Detén antes de editar estructuras o guardar.

## 2. Muestras y kits

ENV: SELECT recorre cuatro páginas; PRESET elige pad 1–16 y ALGORITHM capa A/B. PAD MAP: MIDI NOTE, PAD ON, SAMPLE. MIX: LAYER ON, LEVEL, PAN, PITCH. VELOCITY: límites, curva y desplazamiento temporal. PERFORMANCE: retrigger y choke. El kit asigna sonidos y notas; los patrones solo usan números de pad, independientemente del kit. FX y ARP ofrecen efectos, humanización, alternancia y bancos de capas.

GLO MIXER: MIDI RX ANY/CH1–16, LEVEL, PAN, DJ FILTER. GLO BLUETOOTH conecta hasta dos controladores compatibles. Para guardar/cargar kits, pulsa ENV y SAVE; en USER elige posición con PRESET/K1, gira K4 (SAVE) o K2 (LOAD) y confirma OCT+. K3 selecciona ERASE. Conserva los números de muestra al transferir kits.

## 3. Patrones, grabación y búsqueda

SEQ: PRESET patrón, ALGORITHM pad, SELECT paso; K1 OFF/ON (velocity 100)/1–127, K2 tiempo ±50% de paso, K3 altura ±24 semitonos, K4 BOTH/A/B. EDIT 1/2 K1 longitud 1–32; acortar oculta golpes posteriores sin borrarlos. K2 DUPLICATE, K3 CLEAR, K4 DELETE, gira y confirma OCT+. SAVE guarda.

REC breve arma/desarma; REC largo abre cuantización, velocidad INPUT o fija 1–127, OVERDUB/REPLACE y capa. Toca mientras suena el patrón. REPLACE borra los golpes al iniciar una grabación nueva, previa confirmación.

EDIT 2/2 (SELECT) muestra 16 patrones guardados en dos columnas. ALGORITHM: ID (orden numérico), A–Z (todos alfabéticamente), A…Z, 0–9, #. Se saltan grupos vacíos. PRESET un patrón, K1 ±16, K2 primero/último, K3 ALL o longitud exacta 1–32, K4 ALL o cantidad de pads distintos usados 0–16. Combina filtros: C / 16 / 2 muestra patrones C de 16 pasos con exactamente dos pads. No cuentan golpes fuera de la longitud. PLAY escucha; OCT+ selecciona y vuelve a SEQ; OCT− solicita borrar (OCT+ confirma, OCT− cancela). No se pueden borrar patrones referenciados.

## 4. Canciones

LFO, SELECT para páginas, PRESET para canción. Guarda antes de cambiar.

| Página | K1 / K2 / K3 / K4 |
| --- | --- |
| ARRANGE 1/4 | Patrón / repeticiones / BPM (DEF) / mover fila |
| SETTINGS 2/4 | BPM / USER KIT / repeticiones (LOOP) / nivel |
| TOOLS 3/4 | Duplicar / vaciar arreglo / borrar canción / — |
| PERFORMANCE 4/4 | Transposición / repeticiones de count-in / patrón de count-in / azar |

ALGORITHM elige fila; OCT+ inserta el patrón actual de SEQ, OCT− elimina una fila con confirmación. Asigna un kit USER guardado. Guarda los patrones antes de guardar la canción. PLAY reproduce y la fila cian sigue la reproducción real. El reloj externo prevalece sobre el BPM de canción y filas.

### Configuración sonora por canción

SAVE en LFO guarda el arreglo y los ajustes de la canción junto con su configuración sonora actual: EQ global y su estado, parámetros y envíos FX, mezclador de pista y pads, afinación, canal MIDI RX y selección temporal CC88, y banco de capas (desactivado, neutro, A o B). OVERWRITE, SAVE AS NEW y NEW guardan estos ajustes. Guarda el kit USER por separado si modificas sonidos de pads/capas; la canción referencia el kit, no copia sus sonidos ni las muestras.

Al seleccionar una canción guardada se recuperan su kit y configuración sonora. También al iniciar una canción por primera vez tras encender o reproducir un patrón/LIVE. Repetir PLAY en la misma canción conserva los cambios de directo hasta otra recuperación; guarda la canción para hacerlos permanentes. Detén la reproducción antes de cambiar de canción. Las canciones antiguas sin configuración sonora conservan los ajustes actuales hasta volver a guardarlas. SYNC, MIDI OUT, Bluetooth, CPU/sistema, macros CC y controles LIVE compartidos (incluido DJ FILTER) siguen siendo globales.

Por ejemplo, asigna USER 01 a dos canciones con EQ y delay distintos, guarda ambas y cambia entre ellas con PRESET en LFO. Cada una recupera su propio sonido sin cambiar de kit ni banco de muestras.

## 5. LIVE PERFORMANCE

SEL: SELECT PATTERNS/SETTINGS/MIDI MAP, PRESET banco 01–16, ALGORITHM una de 16 teclas. PATTERNS K1 asigna patrón guardado, K2 mueve, OCT− elimina asignación. MIDI MAP K1 canal, K2 nota (CH16, 36–51 por defecto). SETTINGS BPM, LEVEL, DJ FILTER, TRANSPOSE comunes a todos los bancos. SAVE detenido guarda el banco y ajustes comunes; guarda cambios de asignación antes de cambiar banco.

Mantén SEL para armar LIVE. Tecla blanca o nota MIDI asignada inicia/encola un patrón. El cambio se hace al final del patrón actual. PRESET cambia banco sin alterar el patrón en curso ni en cola. SEL detiene al final (inmediatamente si espera reloj o está en pausa). START externo no elige un patrón si LIVE está armado sin reproducir: pulsa una tecla o envía su nota.

## 6. Reloj MIDI y salida MIDI

El reloj sincroniza el ritmo; el transporte controla Start/Stop/Continue; las notas hacen sonar otro instrumento. Son funciones independientes. GLO, SELECT hasta 9/11, pasando CC MACROS. Cambia ajustes con reproducción detenida.

| Control | SYNC 9/11 |
| --- | --- |
| K1 CLOCK IN | INT, USB, TRS, BT1, BT2: reloj interno o fuente externa seleccionada |
| K2 CLOCK OUT | OFF/USB: 24 pulsos por negra en INT, incluso detenido; inactivo con reloj externo |
| K3 TRANSPORT RX | OFF/ON: acepta Start/Stop/Continue de la fuente elegida |
| K4 TRANSPORT TX | OFF/ON: envía Start/Stop por USB en INT; PLAY largo envía nuevo Start |

El reloj externo sustituye todos los BPM locales. PLAY local o primer lanzamiento LIVE espera el siguiente límite de paso (6 pulsos). RX ON: START inicia/reinicia; STOP pausa; CONTINUE reanuda. PLAY local detiene el transporte pausado. Para iniciar una canción en el primer pulso, selecciónala en LFO y pulsa PLAY para prepararla antes de arrancar el maestro; de otro modo la carga puede retrasarla al siguiente paso. Pérdida de reloj de unos 0,5 s o desconexión BT seleccionada detiene.

| Control | MIDI OUT 10/11 |
| --- | --- |
| K1 OUTPUT | OFF/USB: notas secuenciadas |
| K2 CHANNEL | 1–16, canal común de salida |
| K3 LOCAL AUDIO | OFF/ON: muestras internas de la secuencia, no ejecución manual |
| K4 NOTE GATE | 5–200 ms: duración de nota |

Usa MIDI NOTE del pad en el kit activo, velocity (ON=100) y tiempo del golpe. Un golpe = una nota incluso con dos capas; pitch, capas y efectos internos no se transmiten aparte. Note-off automático y antes de repetir una nota; Stop/pánico liberan notas. No reenvía notas de entrada. SAVE en cualquiera de estas páginas guarda ambas globalmente. Predeterminado: INT, CLOCK OUT OFF, RX ON, TX OFF, OUTPUT OFF, CH10, LOCAL AUDIO ON, GATE 20 ms.

### Ejemplo A — Ordenador / DAW

Conecta por USB. Activa salida de reloj y transporte al puerto FM1 en el DAW. FM1: CLOCK IN USB, CLOCK OUT OFF, RX ON, TX OFF. Elige patrón o prepara canción. Start del DAW inicia FM1 al mismo BPM, Stop pausa. Con RX OFF puedes lanzar LIVE independientemente mientras el DAW envía reloj. El audio se enruta por separado.

### Ejemplo B — Dos FM1

Conecta ambos a un ordenador o host/router USB MIDI compatible (un cable USB directo no basta). Enruta salida A a entrada B sin retorno. A: INT, CLOCK OUT USB, TX ON. B: USB, RX ON, CLOCK OUT OFF, TX OFF. Prepara patrones; PLAY de A inicia ambos. Para lanzamientos independientes, TX OFF en A y RX OFF en B. Kits y longitudes pueden diferir.

### Ejemplo C — Secuenciador o caja de ritmos externa

Conecta su MIDI OUT al TRS MIDI IN del FM1 con cable/adaptador correcto. Activa reloj en el maestro; CLOCK IN TRS y RX ON/OFF según necesites. USB mediante host es alternativa. El TRS del FM1 es solo entrada.

### Ejemplo D — Tocar un sintetizador o teclado externo

Enruta el USB MIDI del FM1 al instrumento mediante ordenador/host USB. OUTPUT USB, CHANNEL igual al canal receptor, LOCAL AUDIO OFF para solo el instrumento u ON para combinar sonidos. En ENV PAD MAP asigna MIDI NOTE (36 bombo, 38 caja, o 60/64/67 para sintetizador). GATE 20 ms para percusión o 100 ms para notas más largas. PLAY. Puedes seguir reloj externo y enviar notas simultáneamente. Desactiva el eco MIDI hacia FM1.

### Ejemplo E — Teclado o controlador JP-1 / SMC-PAD

MIDI OUT del teclado → TRS IN, o empareja Bluetooth en GLO BLUETOOTH; controlador USB requiere host. Ajusta MIDI RX y PAD MAP. REC graba golpes; CH16 notas 36–51 (o tu MIDI MAP) lanza patrones LIVE. Puedes recibir reloj por USB desde el DAW y tocar vía BT/TRS. Para sincronizar desde el controlador debe enviar F8 continuamente; Note Repeat/tap tempo no lo garantiza. Selecciona su CLOCK IN. Dos FM1 solo pueden seguirlo si transmite el mismo reloj a ambos; no verificado en JP-1/SMC-PAD de fábrica. Sin conexión directa FM1–FM1 Bluetooth ni salida MIDI/clock por Bluetooth en esta versión.

WAITING CLOCK: comprueba fuente, ranura BT, cables y rutas. INT para tocar sin reloj externo. Mismo BPM pero distinto inicio: usa START común y prepara canciones. Evita dos maestros y bucles MIDI. Falta comprobar temporización física.

## 7. Guardado, Web Library e instalación

SAVE en SEQ/EDIT 1/2 o LFO nombra y guarda con OCT+. En SEL y páginas MIDI guarda banco/ajustes globales. Guarda patrones antes de referenciarlos. Reinicia apagando/encendiendo para probar persistencia, no reinstales.

Usa Web Library dentro del instalador de prueba correspondiente o descarga sequencer-starter-web-library. Descomprime, sirve localmente y conecta un FM1 por USB en Chrome/Edge.

### SAVE ALL / LOAD ALL

Sal de las páginas de secuenciación/LIVE (p. ej. ENV), pulsa SAVE y selecciona TOOLS con SELECT. K1 selecciona SAVE ALL, K2 LOAD ALL; confirma con OCT+. Guarda o recupera el performance actual: pads/capas, asociación de kit, mezclador, afinación, EQ, parámetros/envíos FX, macros CC, MIDI RX y selección CC88, y estado del banco de capas A/B. Las copias antiguas recuperan MIDI RX configurado y banco de capas desactivado. No guarda los slots USER individuales, patrones, canciones, audio, asignaciones LIVE ni SYNC/MIDI OUT: guárdalos por separado o usa la copia completa de Web Library. Detén la reproducción; las notas se cortan y no se reanuda automáticamente.

### Copia completa

Detén reproducción y fuentes MIDI externas, sal de LIVE y guarda los patrones editados, canción, bancos LIVE y ajustes globales LIVE/SYNC/MIDI OUT. BACKUP → **Read and save complete backup** lee y verifica todo; guarda el JSON en el ordenador. Incluye ocho slots USER, performance actual (EQ, mezclador, afinación, FX, pads, macros CC, selección MIDI RX y banco de capas), muestras, patrones, canciones con su configuración sonora guardada, bancos LIVE y ajustes globales guardados. No incluye emparejamientos BT ni preferencias específicas del dispositivo. Tras instalar, conecta y elige Open complete backup, revisa el resumen y confirma Write complete backup. Se eliminan objetos y muestras ausentes, se conservan los IDs y se guarda el performance actual. Si difieren los valores DJ FILTER, prevalece el ajuste LIVE guardado. Espera la verificación y reinicia para probar. La restauración total no es una transacción única; una interrupción puede dejar datos parciales o borrar el banco de muestras. Conserva el JSON y vuelve a leer antes de reintentar.

### Colecciones individuales

USER gestiona ocho kits. SAMPLES → Read FM1 → Save collection guarda muestras aparte. Add audio files, elige 8/11.025/16/22.05/32 kHz, revisa memoria y posiciones, Write to FM1. Open collection abre el JSON. Muestras mono; conserva posiciones de kits y muestras.

SEQUENCES → Read FM1 lee datos guardados. Busca nombre/ID y filtra Pattern, Song, LIVE, Settings. Renombra en línea, selecciona varios y elimina de la colección preparada. Save selected + dependencies incluye los patrones referenciados; Save collection exporta todo. Open collection reemplaza la lista preparada; Merge collection conserva IDs ajenos y pide permiso para sustituir coincidencias. Reemplazar un patrón afecta todas sus referencias. Al importar canciones/LIVE, restaura los kits y muestras correspondientes. Lee el FM1 antes de Write sequence collection, revisa cambios y confirma; se eliminan objetos omitidos. Discard changes vuelve al último estado leído. Se protegen referencias y canciones incompletas no se publican. Puede faltar memoria. Guarda siempre una copia. Los paneles inferiores de BACKUP guardan solo kits/performance; para persistir su performance restaurado usa SAVE ALL en FM1.

**Cada instalación borra muestras y secuencias.** Guarda la copia completa antes de actualizar. Copias antiguas MASHINA/DRUMS incompatibles. Descomprime el instalador de prueba, py -m http.server 8000, abre http://localhost:8000 en Chrome/Edge y lee READ-ME-FIRST.txt. Conecta un solo FM1 compatible, prepara firmware de recuperación, no interrumpas escritura. Falta probar copias en un FM1 real.

### Android

Abre Web Library publicada por HTTPS en Chrome, no un navegador dentro de otra aplicación. Conecta FM1 por USB de datos/OTG (hub alimentado si hace falta), permite MIDI/SysEx y toca Connect FM1. SAMPLES → Read FM1 antes de cambiar muestras; elige frecuencia, toca Replace en el slot, selecciona audio en Archivos, guarda colección y Write to FM1. JSON suele estar en Descargas. USER permite casillas, Rename y destino/cola sin arrastrar. Mantén Chrome visible y pantalla encendida; se solicita un bloqueo de pantalla activa si está disponible. No desconectes ni cambies de aplicación al escribir. Sin transferencia Bluetooth; usa HTTPS, no HTTP de red local. Falta prueba USB/SysEx en Android físico.

### Bancos USB — GLO USB STORAGE (11/11)

En Web Library > SAMPLES prepara las 16 posiciones y usa **Export USB sample bank**. Copia los archivos .SMP a la carpeta `MASHINA-SEQUENCER` en la raíz de una memoria FAT32. Puedes renombrarlos (808.SMP, INDUSTRIAL.SMP); usa nombres distintos de hasta 23 caracteres para verlos bien. No se usan carpetas numeradas.

Conecta la memoria mediante un adaptador USB-C OTG compatible con alimentación externa. Sal de LIVE PERFORMANCE, abre GLO > USB STORAGE (11/11), pulsa OCT+ para explorar, PRESET para elegir y OCT+ para cargar. OCT− cancela. Se detiene el transporte y se silencia el audio. **Se sustituyen las 16 posiciones, incluso las vacías, sin otra confirmación.** Kits, patrones, canciones y asignaciones LIVE se conservan; los pads apuntan a posiciones, no a nombres. Las posiciones vacías no suenan. No desconectes ni mantengas teclas pulsadas durante la escritura. Un fallo tras el borrado puede dejar el banco vacío; conserva los .SMP originales.

Tras verificar vuelve a GLO sin reiniciar; deja conectada la memoria y repite. Las pruebas tardaron unos 5–8 segundos según el tamaño. Se ignoran temporalmente las entradas BT/TRS; vuelven a estar disponibles al terminar. Puede ser necesario un nuevo Start externo; no se reanuda automáticamente. USB MIDI/audio y Web Library no están disponibles en modo host. Para volver al modo dispositivo, OCT− en USB STORAGE, desconecta el adaptador y pulsa OCT− otra vez. El cargador de arranque OCT+ usa la misma carpeta; desconecta y pulsa OCT− para continuar. FAT32, sectores de 512 bytes, almacenamiento USB directo; no exFAT, GPT ni hubs arbitrarios.

### Capacidad y gestión del almacenamiento

Los patrones y canciones no tienen ranuras fijas. Comparten 96 KiB de flash (24 sectores de 4 KiB), cuatro sectores reservados para actualizaciones seguras y recuperación de espacio. Quedan aproximadamente 80 KiB para registros, incluidos bancos LIVE y ajustes MIDI. Se asigna el ID libre más bajo; el rango 1–65535 de cada tipo no representa la cantidad que cabe.

Cada patrón admite 1–32 pasos, 16 pads y hasta 512 golpes (un pad/paso activo, incluso con dos capas). La codificación adaptativa elige una lista de golpes o un mapa compacto con cambios individuales. ON estándar (velocidad 100, tiempo 0, altura 0, BOTH) ocupa menos; personalizar velocidad, tiempo, altura o capa aumenta el tamaño. El nombre también ocupa espacio. Acortar el patrón no borra los golpes ocultos.

| Contenido del patrón | Capacidad aproximada solo de patrones |
| --- | ---: |
| 16 pasos, golpes ON estándar | 1 060 |
| 32 pasos, golpes ON estándar | 740 |
| 20 golpes personalizados | 660 |
| 64 golpes personalizados | 260 |
| 128 golpes personalizados | 140 |
| 512 golpes personalizados | 20 |

Son estimaciones calculadas para almacenamiento nuevo, nombres de longitud máxima, sin canciones ni registros LIVE/MIDI; los patrones dispersos pueden permitir más. No son límites medidos en hardware.

Las canciones referencian patrones por ID sin copiarlos. Cada fila guarda en cuatro bytes el patrón, repeticiones (1–127) y BPM opcional, más gastos de registro. Cada canción guardada usa 92 bytes para nombre/ajustes (60 bytes para configuración sonora); las antiguas usan 32 hasta volver a guardarlas. El formato admite hasta 32 768 filas por canción, pero la flash impone un límite práctico menor.

| Filas por canción | Capacidad aproximada de canciones |
| --- | ---: |
| 16 | 380 |
| 32 | 290 |
| 64 | 190 |
| 100 | 140 |

Estas cifras suponen reutilizar pocos patrones guardados y dedicar casi todo el espacio a canciones. Ejemplo mixto orientativo: 450 patrones de 20 golpes personalizados, 50 canciones de 32 filas y los 16 bancos LIVE (256 asignaciones). La capacidad real depende de tamaños, límites de sectores, historial de cambios y espacio para guardar; no se garantiza.

**STORAGE FULL:** detén la reproducción y guarda una copia completa en Web Library. Borra canciones innecesarias o elimina asignaciones LIVE y guarda los bancos afectados antes de borrar patrones referenciados; también cuentan las referencias de count-in. El sistema recupera registros obsoletos cuando hace falta, no siempre inmediatamente. Deja margen para guardar cambios: una canción larga puede necesitar espacio para ambas versiones hasta confirmar la nueva. El editor admite 128 operaciones sin guardar; guarda periódicamente. Archiva colecciones de secuencias con dependencias en Web Library y conserva las copias originales.

Muestras y kits USER ocupan áreas independientes. Un banco SMP mayor no reduce la capacidad de patrones/canciones. La memoria USB guarda bancos de muestras, no amplía el almacenamiento directo de secuencias. Reutilizar referencias ahorra espacio; editar un patrón cambia todos los arreglos que lo usan.

## 8. Créditos

Basado en MASHINA DRUMS, Jiant y Felucca. Licencias y avisos en el repositorio.
