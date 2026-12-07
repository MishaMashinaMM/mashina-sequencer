# MASHINA SEQUENCER — Manual de usuario

Caja de ritmos por muestras y secuenciador MIDI para M-VAVE FM1: una pista, 16 pads de dos capas, 16 posiciones de muestras compartidas y ocho kits USER. Versión de prueba de hardware; la temporización MIDI física aún no se ha verificado.

## 1. Primeros pasos

**Cada instalación del firmware borra las muestras, patrones, canciones, asignaciones LIVE y ajustes globales del secuenciador.** Guarda las muestras por separado en la Web Library correspondiente y recárgalas después. Todavía no hay copia de patrones, canciones ni LIVE. Usa datos de prueba prescindibles.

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

## 5. LIVE PERFORMANCE

SEL: SELECT PATTERNS/SETTINGS/MIDI MAP, PRESET banco 01–16, ALGORITHM una de 16 teclas. PATTERNS K1 asigna patrón guardado, K2 mueve, OCT− elimina asignación. MIDI MAP K1 canal, K2 nota (CH16, 36–51 por defecto). SETTINGS BPM, LEVEL, DJ FILTER, TRANSPOSE comunes a todos los bancos. SAVE detenido guarda el banco y ajustes comunes; guarda cambios de asignación antes de cambiar banco.

Mantén SEL para armar LIVE. Tecla blanca o nota MIDI asignada inicia/encola un patrón. El cambio se hace al final del patrón actual. PRESET cambia banco sin alterar el patrón en curso ni en cola. SEL detiene al final (inmediatamente si espera reloj o está en pausa). START externo no elige un patrón si LIVE está armado sin reproducir: pulsa una tecla o envía su nota.

## 6. Reloj MIDI y salida MIDI

El reloj sincroniza el ritmo; el transporte controla Start/Stop/Continue; las notas hacen sonar otro instrumento. Son funciones independientes. GLO, SELECT hasta 9/10, pasando CC MACROS. Cambia ajustes con reproducción detenida.

| Control | SYNC 9/10 |
| --- | --- |
| K1 CLOCK IN | INT, USB, TRS, BT1, BT2: reloj interno o fuente externa seleccionada |
| K2 CLOCK OUT | OFF/USB: 24 pulsos por negra en INT, incluso detenido; inactivo con reloj externo |
| K3 TRANSPORT RX | OFF/ON: acepta Start/Stop/Continue de la fuente elegida |
| K4 TRANSPORT TX | OFF/ON: envía Start/Stop por USB en INT; PLAY largo envía nuevo Start |

El reloj externo sustituye todos los BPM locales. PLAY local o primer lanzamiento LIVE espera el siguiente límite de paso (6 pulsos). RX ON: START inicia/reinicia; STOP pausa; CONTINUE reanuda. PLAY local detiene el transporte pausado. Para iniciar una canción en el primer pulso, selecciónala en LFO y pulsa PLAY para prepararla antes de arrancar el maestro; de otro modo la carga puede retrasarla al siguiente paso. Pérdida de reloj de unos 0,5 s o desconexión BT seleccionada detiene.

| Control | MIDI OUT 10/10 |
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

Descarga sequencer-starter-web-library de una prueba correcta, descomprime y sirve localmente. Chrome/Edge y USB. USER gestiona ocho kits; BACKUP → Save complete backup guarda kits y performance actual en JSON. SAMPLES → Read FM1 → Save collection guarda muestras aparte. Add audio files, elige 8/11.025/16/22.05/32 kHz, comprueba memoria compartida, asigna posiciones y Write to FM1. Muestras mono. Después de instalar: Open collection → Write to FM1. Espera a que finalice y sigue el aviso de reinicio. La copia no incluye patrones, canciones, LIVE, ajustes MIDI del secuenciador ni emparejamientos BT.

**Cada instalación borra las muestras y secuencias.** Usa datos prescindibles. Copias antiguas MASHINA/DRUMS incompatibles. Descarga el instalador de prueba correspondiente, descomprime, ejecuta py -m http.server 8000 y abre http://localhost:8000 en Chrome/Edge. Lee READ-ME-FIRST.txt, conecta un solo FM1 compatible y prepara firmware de recuperación. No interrumpas la escritura.

## 8. Créditos

Basado en MASHINA DRUMS, Jiant y Felucca. Licencias y avisos en el repositorio.
