# MASHINA DRUMS — Manual de usuario

Firmware dedicado a la percusión y al finger drumming en el M-VAVE FM1. Cuatro pistas MIDI, 16 pads por pista y dos capas independientes por pad. Sin secuenciador de canciones ni sintetizadores melódicos.

## 1. Inicio y controles

Conectá un controlador MIDI por TRS o USB MIDI mediante un host. Las notas corresponden a asignaciones exactas, sin repetición por octavas. Al iniciar se abre GLO → MIXER. ALGORITHM elige pista, K1 RX canal 1–16 o ANY, K2 volumen y K3 panorama. Las pistas con el mismo canal pueden sonar juntas. El círculo indica actividad MIDI.

En las páginas de pads, PRESET elige pad 1–16, ALGORITHM capa A/B, SELECT página y K1–K4 editan las tarjetas. Se puede editar una capa apagada. HOME abre/cierra el menú de sistema; GLO + OCT− es pánico.

| Botón | Función |
| --- | --- |
| SEL | Nota, pad, motor y sonido |
| EDIT | Parámetros del motor |
| ENV | Mezcla, velocidad y articulación |
| FX | Envíos de capa y efectos compartidos |
| LFO | Modulación de capa |
| ARP | HUMANIZE y ALTERNATE |
| SEQ | Pertenencia a bancos |
| PLAY | Cambio de banco en directo |
| REC | Macros CC y recuperación de secciones |
| GLO | Mezclador y ajustes globales |
| SAVE | Kits, proyectos y estado actual |
| HOME | Menú de sistema |

## 2. Crear un kit

SEL → PAD MAP: K1 MIDI NOTE 0–127, K2 PAD ON (ambas capas), K3 ENGINE, K4 SOUND de la capa. Varios pads pueden compartir una nota. ENV → MIX: K1 LAYER ON, K2 LEVEL 0–127, K3 PAN −64 a +64, K4 PITCH ±24 semitonos. Un banco no habilita capas o pads apagados.

Cada capa puede usar cualquiera de los siete motores. EDIT muestra parámetros de síntesis; SELECT cambia de página.

| Motor | Sonidos |
| --- | --- |
| DRUM-X | 8 electrónicos; morph, afinación, tono, decay, ruido, FM y filtros |
| DRUM-LAB | 12 sintéticos; pitch, sweep, body, snap, noise, tone, drive, wires, weight, metal |
| DRUM-AC | 12 de estilo acústico; tune, damp, body, hit, wires, bright, metal, ring |
| DRUM-IND | 12 industriales; grain, decay, weight, strike, motion, air, crunch, tail |
| DRUM-808 | 16 sonidos electrónicos clásicos |
| DRUM-909 | 16 sonidos clásicos, incluidos platos |
| DRUM-SMP | 16 muestras de usuario reemplazables y compartidas |

Los dos clásicos ofrecen TUNE, DECAY, ATTACK, TONE, BODY, SNAP, DRIVE y GRAIN. No importan muestras de usuario.

En SEL elegí DRUM-SMP con K3 y la posición de muestra con K4. Combiná una muestra con un sonido sintetizado u otra muestra. ENV, FX, zonas de velocidad, choke, retrigger, tiempo, BANK MODE, HUMANIZE (excepto TONE) y ALTERNATE funcionan normalmente. EDIT, LFO y V>S no están disponibles para DRUM-SMP. Las posiciones vacías no suenan.

## 3. Velocidad, tiempo y articulación

ENV → VELOCITY: K1 VEL MIN, K2 VEL MAX (1–127 inclusive), K3 CURVE (LINEAR, SOFT, HARD, FIXED), K4 OFFSET (0–100 ms por capa). Las zonas superpuestas permiten capas; las separadas seleccionan sonidos por intensidad. El retardo de pista (0–50 ms) se suma.

ENV → PERFORMANCE: K1 CHOKE (OFF o grupo 1–7 por pad/pista), K2 RETRIGGER (OVERLAP/RESTART por pad), K3 V>S (0–127, cambio tímbrico según velocidad por capa), K4 CHANNEL (ANY o 1–16 por pad, además del RX de pista). CHOKE corta golpes previos del grupo; RESTART retira golpes previos del mismo pad.

## 4. Modulación y variaciones en directo

LFO → MODULATION: K1 DESTINATION (LEVEL, PAN, PITCH, TONE, DIST, CHORUS, DELAY, REVERB), K2 WAVE / MODE (seno, triángulo, cuadrada, sierra, aleatoria; FREE o TRIG), K3 RATE 0,1–16 Hz, K4 DEPTH OFF–100%. FREE no depende del golpe; TRIG reinicia al sonar. En 808/909 PITCH se aplica al inicio; los otros destinos modulan durante el sonido.

ARP → HUMANIZE 1/2: K1 ON/OFF, K2 DEPTH 1–100%, K3 TARGET (ALL, PITCH, VELOCITY, TIMING, TONE). Variación independiente por golpe sin modificar el kit. Al 100%: aproximadamente ±1 semitono, ±20% de velocidad, 0–20 ms adicionales y ±32 unidades de tono. Las zonas usan velocidad original. Por defecto OFF, 25%.

ARP → ALTERNATE 2/2: K1 HIT 1 A, K2 HIT 1 B, K3 HIT 2 A, K4 HIT 2 B, 0–100% de ganancia original. Todos al 100% por defecto. 100/0 y 0/100 alternan capas; 100/25 y 25/100 alternan mezclas. Es por pad, no por capa seleccionada. Cada pad tiene su contador, reiniciado al cargar kit/proyecto. Cero omite la capa; un golpe silencioso puede avanzar el contador.

SEQ → BANK MODE: K1 MODE, K2 BANK A, K3 BANK B ON/OFF por capa. MODE OFF ignora bancos; MODE ON limita a los bancos habilitados. PLAY activa sin seleccionar banco; OCT− selecciona A, OCT+ B; solo se ilumina el OCT elegido. PLAY OFF vuelve al sonido original. Cambian las cuatro pistas; se respetan capas apagadas y zonas. Las voces silenciadas se atenúan o se cancelan si están pendientes. Pertenencias guardadas en kit; PLAY OFF al arrancar. SAVE, REC y diálogos conservan sus atajos.

## 5. Mezclador, efectos y conexión

GLO tiene MIXER (RX, LEVEL, PAN, actividad), PAD MIXER (16 niveles, grupos de cuatro con PRESET), TUNING (±36 semitonos, ±50 cents, 0–50 ms), SENDS (chorus, delay, reverb, dist), EQ (tres bandas ±15 dB y ON/OFF), SYSTEM (carga, CPU, voces), BLUETOOTH. Polifonía dinámica compartida; reducí la carga si hay cortes.

La polifonía compartida de las cuatro pistas se adapta a la complejidad de sonidos y efectos. Para kits de muchas capas se recomiendan dos núcleos a 320 MHz. Las colas largas de platos pueden cortarse para dar paso a nuevos golpes. SYSTEM muestra carga y voces; reducí LOAD si hace falta.

FX → PAD FX ajusta chorus, delay, reverb, dist por capa 0–100%. Las demás páginas editan procesadores compartidos. SELECT cambia página; ALGORITHM cambia grupo de efectos.

GLO → BLUETOOTH admite hasta dos controladores: K1 RADIO, K2 SCAN, ALGORITHM elige dispositivo, K4 derecha conecta/izquierda desconecta. Esperá LINKED. También se puede usar MIDI cableado. El emulador simula Bluetooth.

## 6. Macros MIDI y recuperación

REC corto abre/cierra 32 macros CC. OCT+ prepara captura; enviá CC, navegá a un parámetro compatible y girá su control. SELECT elige macro, ALGORITHM activa/desactiva, K1 continuo/conmutador, K2/K3 límites, K4 inversión. OCT− solicita borrar, OCT+ confirma, OCT− cancela. Macros guardadas con proyecto y estado actual.

Mantené REC para Live Recall: FX, SEL, ENV, LFO recuperan A, B, C, D del proyecto seleccionado. Mantené REC otra vez para salir. Una sección vacía puede silenciar hasta recuperar una válida.

### Variación de kits y cambio de canal MIDI en directo (CC85–90)

Estos seis CC están reservados y no se pueden asignar a macros REC.

| MIDI CC | Comando | Canal |
| --- | --- | --- |
| CC85 | Variación leve del kit (10–30%) | CH13 → T1, CH14 → T2, CH15 → T3 |
| CC86 | Variación intensa del kit (30–60%) | CH13 → T1, CH14 → T2, CH15 → T3 |
| CC87 | Restaurar el sonido original | CH13 → T1, CH14 → T2, CH15 → T3 |
| CC88 | T1: 127 → CH1, 0 → CH2 | Cualquiera |
| CC89 | T2: 127 → CH1, 0 → CH2 | Cualquiera |
| CC90 | T3: 127 → CH1, 0 → CH2 | Cualquiera |

Para CC85–87, usá botones momentáneos (127 al pulsar, 0 al soltar). Los valores 64–127 activan el comando y 0–63 lo rearman. Se aceptan valores altos repetidos sin soltar a intervalos de al menos 120 ms. Cada variación parte del sonido original, no de la anterior. La leve cambia dos parámetros EDIT aptos por capa sintetizada activa; la intensa, hasta cuatro. Los porcentajes se refieren al rango completo del parámetro, redondeado a pasos válidos. Se conservan afinación, selectores, activación de pads y capas, nivel, panorama, FX, asignaciones MIDI, DRUM-SMP y los demás ajustes de interpretación. Las colas existentes siguen sonando; los nuevos golpes usan la variación. HUMANIZE funciona independientemente. Las ediciones manuales también actualizan el original. CC87 restaura el sonido original; cargar un kit o proyecto elimina la variación. RESTORE LAST, SAVE ALL, la copia de la interpretación actual y el guardado de proyectos conservan el original. Guardá deliberadamente el kit variado en USER para convertirlo en el nuevo original.

Para CC88–90, usá botones toggle: 64–127 establece CH1 y 0–63 CH2, sin alternancia relativa. El canal del comando es independiente del canal de interpretación. GLO > MIXER muestra el RX efectivo; se respetan los canales individuales de los pads (ALL sigue el RX de la pista). Las colas existentes siguen sonando. El cambio de canal es temporal: recuperar un proyecto o interpretación restablece los canales guardados; cambiar RX manualmente en GLO cancela el cambio temporal de esa pista. Ninguno de los seis comandos afecta T4.

## 7. Kits, proyectos y Web Library

16 USER (001–016), 16 LIBRARY (017–032), ocho proyectos A–D. Kit: 16 pads × dos capas con todos sus parámetros. Una sección referencia de uno a cuatro kits guardados y conserva mezcla, efectos y macros. Reemplazar un kit compartido cambia todas sus secciones.

SAVE → USER: ALGORITHM pista, PRESET/K1 posición, K2 LOAD, K3 ERASE, K4 SAVE; OCT+ confirma. Seguí confirmación y nombre: SELECT/ALGORITHM cursor, PRESET/K carácter, OCT+ acepta, OCT− cancela. SAVE → PRESETS recorre ambos bancos; K3 LOAD y OCT+. Los kits editados se guardan en USER desde el panel.

Cada sección conserva mezcla, EQ global, FX globales y macros junto a las referencias de kits. SAVE, LOAD y ERASE confirmados detienen las voces antes de operar; los kits referenciados siguen protegidos. La lista de caracteres del nombre recorre el alfabeto circularmente en ambos sentidos, incluido el espacio.

SAVE → PROJECTS elige proyecto/sección; SECTIONS elige A–D. K3 LOAD, K4 SAVE y OCT+. Guardá primero cada kit que quieras incluir en USER. Las pistas sin asignar quedan en silencio al cargar; guardá los cambios de los kits asignados antes de guardar la sección. TOOLS guarda/restaura el estado actual.

HOME → CONTROLS → RESTORE LAST (ON por defecto) guarda automáticamente el estado después de al menos 10 segundos sin cambios ni sonido, como máximo una escritura automática por minuto tras un guardado correcto. Al iniciar lo restaura, incluidos cambios de kits sin guardar. Esperá el guardado antes de apagar o usá SAVE ALL. OFF desactiva el guardado y la restauración automáticos; LOAD ALL sigue disponible. SAVE ALL y el autoguardado comparten la misma instantánea. La pantalla no se suspende. Dejá HOME cerrado mientras esperás el autoguardado.

HOME → CONTROLS → AUDIO OUT (K2) selecciona STEREO (por defecto) o MONO. MONO combina ambos canales al 50 % y envía la misma señal a las dos salidas analógicas. El audio USB sigue en estéreo. El ajuste se guarda globalmente, independientemente de kits y proyectos. El brillo LED es fijo en HIGH.

HOME → CONTROLS → KNOB SPEEDUP (K4, ON por defecto) acelera los giros rápidos en rangos amplios: mezcla, afinación, envíos y EQ en GLO, SEL, ENV, EDIT, FX, LFO, ARP, rangos de REC y listas largas de SAVE. Los giros lentos son precisos; OFF da un paso por punto de giro. Los interruptores y listas cortas conservan su precisión.

Para una entrada de mezclador en MONO usá un cable estéreo TRS a dos TS y conectá cualquiera de las ramas; no cortocircuites la otra salida con un conector mono.

[DRUMS Web Library](https://mishamashinamm.github.io/mashina-drums-fw/web-library/). CONNECT FM1 verifica la lectura por USB MIDI. USER/LIBRARY permite colecciones JSON, edición de nombres, selección múltiple, arrastrar y asignar kits a cualquier posición, restaurar kits de fábrica y confirmar la cola de escritura. PROJECTS permite colecciones de secciones con sus kits dependientes; reasigná las referencias antes de escribir. BACKUP guarda/restaura una copia completa, permite preparar cambios sin conexión y exportar USER 001–016 para integrar los kits de fábrica. Cada escritura se verifica; no se escribe hasta confirmar. La copia no incluye emparejamientos Bluetooth ni todos los ajustes del sistema. No uses el gestor de 96 LIBRARY ni el Web Editor de MASHINA. Hacé copia antes de actualizar.

**SAMPLES:** 16 posiciones compartidas, 228.864 bytes (223,5 KiB) de audio mono de 8 bits. Elegí 8, 11,025, 16, 22,05 o 32 kHz al importar; las tasas bajas permiten muestras más largas (hasta 28,61 s a 8 kHz o 20,76 s a 11,025 kHz en total). Add audio files permite importar; reemplazá, escuchá, renombrá o borrá muestras. Los números de posición son fijos en todos los kits. Open collection y Save collection abren y guardan colecciones JSON. Read FM1 lee las muestras. Antes de Write to FM1, detené secuenciadores externos y la reproducción. FM1 entra en PANIC MODE, ignora notas, escribe y verifica la colección y la activa al instante sin reiniciar. Una interrupción puede borrar la colección; guardá la anterior y la nueva antes de escribir. BACKUP no incluye muestras. Antes de actualizar, guardalas por separado con la Web Library anterior y volvé a importarlas si es necesario. Importá copias 32+32 como colecciones portátiles, no como restauración directa; exportá las muestras de la versión anterior de doble banco antes de actualizar.

## 8. Emulador e instalación

Abrí el [emulador](https://mishamashinamm.github.io/mashina-drums-fw/emu/) en el navegador. Switch on, usá el panel MIDI o un controlador. Exportá los datos antes de cambiar de versión.

Usá el [instalador web](https://mishamashinamm.github.io/mashina-drums-fw/webapp/installer/) con Chrome o Edge. Guardá kits, proyectos y muestras con las herramientas del firmware anterior. Conectá un solo FM1 por USB; no desconectes ni apagues durante la instalación. Los datos incompatibles se borran. Separá las copias DRUMS y MASHINA.

## 9. Créditos

MASHINA DRUMS de Misha Mashina, basado en JIANT de Juan Ignacio Antonucci (Juan Jiant) y Felucca de Hügelton Instruments. Motores clásicos adaptados de X0X de Charles Vestal; Bluetooth MIDI basado en Melodee / Optimist. GPL-3.0-only; se conservan las licencias y créditos originales.

**Reloj de CPU:** Las instalaciones nuevas usan 320 MHz. La opción de 360 MHz puede ser inestable en algunas unidades FM1, especialmente con dos núcleos y Bluetooth. Si se producen fallos, use 320 MHz o un núcleo. Se conservan las preferencias guardadas; el cambio requiere apagar y encender el dispositivo. Se mantiene la recuperación automática con un núcleo.
