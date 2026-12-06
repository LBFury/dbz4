# Plan de rendimiento de RB1

## Estado y alcance

Este documento conserva el análisis de Fase 1 y registra los cambios incrementales de Fase 2. Se ha revisado la arquitectura del port, la configuración Release y las rutas de ejecución relevantes. Los cambios actuales no reducen calidad visual ni modifican la lógica del juego.

El objetivo es obtener una versión estable en equipos modestos sin sustituir el comportamiento de la versión original por atajos específicos de una escena. Por ello, los elementos marcados como «candidato» deben validarse primero con mediciones reproducibles.

## Configuración auditada

La compilación portátil actual usa ReXGlue con D3D12 y el plugin `xenos-rb1`.

| Componente | Estado observado |
| --- | --- |
| Compilación | `Release`, `-O3`, `-DNDEBUG` |
| API gráfica | D3D12 activado; Vulkan desactivado |
| Recompilación del juego | código PPC generado AOT (`rb1_recomp`) con optimización `-O3` |
| Cuadros en vuelo | 3 en el procesador D3D12 |
| MSAA nativo | detección automática; 2× nativo cuando el adaptador/formato lo admite |
| Escala interna activa | `resolution_scale = 2`, elegida por el usuario |
| VSync por defecto | activado si no se fuerza otra opción |
| Compilación asíncrona de pipelines | activada |
| Lecturas de vuelta GPU→CPU | desactivadas en la configuración D3D12 actual |

La escala interna `2x` escala tanto ancho como alto y, por diseño, cuadruplica el número de píxeles a rasterizar frente a `1x`. Es una elección de calidad del usuario, no un cuello de botella que el port deba corregir ni una variable que se vaya a modificar durante la optimización.

LTO sigue desactivado en la versión habitual. Existe una compilación experimental separada con `RB1_ENABLE_THIN_LTO=ON`; terminó de compilar y tiene un registro de arranque/cierre, pero todavía no hay un A/B que demuestre una mejora. Tampoco se debe activar `fast-math`, AVX obligatorio ni una API alternativa sin una comparación por escena.

## Arquitectura relevante

El juego recompilado produce comandos Xenos. ReXGlue los consume en un hilo dedicado de comandos GPU y los traduce a D3D12. La interfaz y la presentación usan su propia ruta D3D12, y el audio XMA se decodifica en un hilo independiente.

La ruta de un dibujo incluye análisis de shader, obtención o traducción de shaders, actualización de render targets, configuración de pipeline, solicitud de texturas, constantes, descriptores y emisión del `Draw`. Esta estructura respeta el orden, transparencia y coherencia de EDRAM de Xbox 360, por lo que no debe sustituirse por una agrupación genérica de draws.

Las esperas explícitas CPU/GPU se concentran en coherencia, lecturas de vuelta y reutilización de recursos de cuadros anteriores. Con tres cuadros en vuelo y las lecturas de vuelta desactivadas, no hay indicio estático de una espera global deliberada después de cada draw.

## Observaciones disponibles

La máquina de desarrollo detectada en los registros utiliza una NVIDIA GeForce RTX 5060. Por tanto, sus tiempos no representan una validación de hardware modesto.

Una captura histórica del selector de personajes mostraba 691 draws y 337.002 vértices en esa pantalla, con 0 stalls registrados. Es una pista útil de que el selector es intensivo en comandos, estados y composición, pero no es una medición reproducible ni prueba por sí sola el cuello de botella.

En un inicio con la caché ya existente se registró la restauración de 196 shaders y la creación de 282 pipelines D3D12. La creación de los pipelines varió de forma apreciable entre ejecuciones, por lo que se tratará como coste de arranque y posible causa de tirones, no como un valor fijo.

La superposición F3 expone métricas de comandos, cachés, audio y el intervalo entre swaps invitados. La Fase 2 añadió intervalos de procesamiento/envío, timestamps GPU D3D12 diferidos, número de submissions, creación de PSOs, bytes de carga de texturas y lecturas del AFS virtual. Los timestamps se leen solo cuando el fence normal de tres cuadros ya ha terminado, por lo que no añaden una espera CPU→GPU. `gpu_command_cpu_time_us` es tiempo transcurrido, incluidas esperas por el productor invitado, no CPU ocupada. El intervalo GPU tampoco demuestra por sí solo ocupación continua de las unidades de ejecución.

También queda operativo `perf_log_csv`: se puede establecer desde F4 o añadir, por ejemplo, `perf_log_csv = "logs/perf.csv"` a `rb1.toml`. Escribe una fila por frame y se vacía periódicamente; al cerrar el juego se fuerza el vaciado final. Se deja desactivado por defecto para no generar E/S adicional durante juego normal.

## Cuellos de botella y candidatos priorizados

| Prioridad | Área | Evidencia actual | Cómo validarlo | Riesgo de cambio |
| --- | --- | --- | --- | --- |
| P1 | Selector de personajes | escena conocida con ~691 draws; históricamente es la más lenta | perfil CPU/GPU 60 s en reposo y 60 s cambiando personaje/forma | medio; no se agruparán draws sin probar orden y transparencias |
| P1 | Creación y compilación de pipelines | 196 shaders / 282 PSOs reconstruidos; workers automáticos consumen hasta 3/4 de los hilos lógicos | comparar primer inicio y reinicio caliente, y registrar CPU por hilo, PSOs y shader misses | medio; una política adaptativa debe conservar fluidez y corrección |
| P1 | Render targets y emulación Xenos | cada draw puede actualizar RT, barreras, resolve y estado D3D12 | timestamps por fase, submissions y contadores de resolve/transfer | alto; depende de semántica EDRAM |
| P2 | Fin de buffer primario | actualmente puede ejecutar una lista D3D12 por fin de buffer; existen dependencias de barrera | A/B por escena con recuento de submissions y validación visual | alto; no se desactiva sin regresiones |
| P2 | VFS AFS en carpetas | cada lectura limpia el buffer, recorre entradas y abre/posiciona un archivo | medir lecturas, bytes, aperturas, tamaños y latencia por escena | medio; afecta carga y streaming, no el render estable |
| P2 | Solicitud de texturas | crea vectores temporales y revisa duplicados durante solicitudes | muestreo de CPU y número/tamaño de solicitudes por cuadro | bajo si se limita a reservar y reutilizar memoria |
| P3 | Hilo de comandos GPU | realiza un breve spin antes de esperar evento | medir tiempo CPU del hilo en equipos de 4 hilos | bajo, pero puede no ser relevante durante carga real |
| P3 | Decodificación XMA | hilo propio que escanea contextos y usa FFmpeg cuando hay trabajo | medir tiempo del hilo, cola y latencia de audio | medio; no hay evidencia actual de que limite el frame |

## Protocolo de referencia

Antes de aplicar una optimización, se repetirá cada prueba al menos tres veces tras un calentamiento de cachés. Se guardarán medias y percentiles p50, p95, p99, 1 % low y 0,1 % low de frame time, no solo FPS medios.

Las escenas mínimas son:

1. Arranque en frío hasta título y arranque caliente posterior.
2. Selector de personajes: 60 segundos quieto y 60 segundos alternando personajes y formas.
3. Combate libre: primeros 60 segundos, incluyendo cámara, efectos y ataques.
4. Episodio de historia: carga, transición y primeros 60 segundos de combate.
5. Vídeo WMV, para confirmar que una mejora de rendimiento no reintroduce tearing, cambio de color o bloqueo de cierre.

Cada escena se medirá con la configuración visual elegida por el usuario. Las comparaciones de VSync, backend o ajustes de calidad se harán por separado y nunca se mezclarán con cambios de lógica.

Por captura se recogerán:

- tiempo CPU total y por hilo relevante;
- tiempo GPU de la escena y de las fases de render objetivo;
- draws, vértices, dispatches, submissions, resolves y stalls;
- aciertos/fallos y nuevas creaciones de shaders, PSOs y texturas;
- bytes/subidas de textura y lecturas del VFS;
- RAM, VRAM y tamaño de cachés.

## Instrumentación completada en Fase 2

La instrumentación no optimiza ni cambia el aspecto del juego. Añade datos para poder validar cada cambio posterior:

1. El panel F3 muestra `GPU`, `CPU encode` y `Submit`, además de PSOs nuevos, carga de texturas y AFS.
2. El CSV recoge los mismos contadores con nombres estables, incluyendo `gpu_frame_time_us`, `gpu_command_cpu_time_us`, `gpu_submissions`, `pipelines_created`, `texture_upload_bytes` y los campos `afs_*`.
3. La ruta de CSV se controla desde el registro de configuración compartido, por lo que F4, TOML y el runtime escriben al mismo destino.
4. Una prueba de arranque verificó filas no nulas de draws, vértices, dispatches, envíos, carga de texturas, AFS y timestamps GPU. El archivo temporal se eliminó al terminar la comprobación.

## Siguiente fase: línea base y optimización validada

Ahora se ejecutará el protocolo por escena y se conservarán resultados junto a su configuración. La prioridad de trabajo se fijará con los percentiles y no con el FPS medio.

### Cambio validado: índice de rangos AFS

La primera mejora aplicada tras la instrumentación es deliberadamente pequeña y no afecta al renderizado: la lectura del AFS virtual ya no recorre todas las entradas del manifiesto para cada `ReadFile`. Como el manifiesto se valida y ordena al abrirlo, la ruta localiza la primera entrada que puede solaparse mediante búsqueda binaria y visita únicamente las entradas del rango pedido. Esto conserva los huecos alineados a cero y las lecturas que cruzan varios recursos.

El arranque posterior a este cambio validó el árbol de cuatro AFS, restauró la caché de shaders/pipelines y alcanzó la reproducción WMV. No se ha habilitado aún una caché de archivos abiertos: los contadores `afs_source_opens` y `afs_read_time_us` decidirán si compensa frente al consumo de descriptores y la posible contención entre hilos.

Con esos datos, las primeras optimizaciones candidatas y seguras de valorar serán una política adaptativa para los workers de pipelines, la reducción de asignaciones transitorias confirmadas en la ruta de texturas y la indexación/caché de lecturas de AFS. Los cambios de batching, EDRAM, sincronización o backend quedan expresamente fuera hasta que sus métricas demuestren un beneficio y pasen pruebas de regresión visual y de jugabilidad.

## Línea base medida — 2026-09-01

Se ejecutó una sesión caliente que incluyó menús y selector, con la escala interna elegida por el usuario (`2x`), VSync y límite de 60 FPS. El CSV se habilitó solo para esta toma y se retiró de `rb1.toml` al terminar.

| Escena clasificada por el contador de draws | p50 cuadro | p95 cuadro | p50 GPU | p95 GPU | Subidas escaladas p50 | Draws p50 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Selector (`>= 600` draws) | 16,99 ms | 19,01 ms | 13,73 ms | 14,76 ms | 58,89 MiB/frame | 735 |
| Menú (`250–450` draws) | 17,00 ms | 33,01 ms | 12,82 ms | 16,75 ms | 59,89 MiB/frame | 355 |

El selector realiza normalmente 7–9 recargas de textura y 26–30 dispatches de cómputo por frame. La codificación CPU de esas recargas mide `0,01–0,02 ms`. Inicialmente se sospechó de su coste GPU/ancho de banda; la instrumentación posterior no confirmó que fuese dominante. Dos buffers RGBA de 1280×720 alternan cada frame y, a 2x, cada uno supone 14,06 MiB tras el escalado. No se deben omitir ni reutilizar como si fueran texturas estáticas, pues contienen la salida dinámica de la escena.

Las esperas de valla fueron nulas en p50 y el envío D3D12 quedó en 1,08 ms p50 en el selector. Tampoco hubo creación de PSO durante la medición estable. Por tanto, el siguiente candidato no es desactivar sincronización ni alterar la calidad: es investigar una vía correcta de muestreo directo de render targets/resolves escalados y medir antes las fases de render target implicadas. Esa modificación afecta a la coherencia de EDRAM y se tratará como trabajo de riesgo alto, con regresión visual completa.

## Cambios de bajo riesgo validados

`TextureCache::RequestTextures` ya no reserva tres `std::vector` transitorios por cada draw. Usa almacenamiento fijo reutilizable para un máximo de 32 fetch constants, sus dos variantes de signo y sus rangos base/mip. La deduplicación, el orden de carga y las rutas de fallo se conservan. Una ejecución posterior cerró normalmente y no mostró creación de PSO ni errores de textura.

F3 incorpora `Texture load: N / X ms CPU` y el CSV los campos `texture_loads` y `texture_load_cpu_time_us`. Son instrumentación ligera para separar la carga GPU de la codificación CPU; se mantienen disponibles, mientras que la escritura de CSV queda apagada en uso normal.

La configuración portátil ya no fuerza `native_2x_msaa = false`. Se usa de nuevo la detección de ReXGlue: en el adaptador de desarrollo el backend acepta MSAA 2× nativo, eliminando la emulación previa con 4×; en adaptadores o formatos que no lo admitan, el fallback sigue siendo automático. El cambio se verificó con un arranque correcto hasta el opening y no altera `resolution_scale`.

La opción experimental `direct_host_resolve` queda desactivada por defecto. La implementación presente solo prepara sus dispatches y, acto seguido, ejecuta el mismo volcado EDRAM de la ruta normal; por ello recorría los rectangles y consultaba pipelines adicionales sin evitar ninguna conversión. Mantenerla opt-in elimina ese trabajo CPU redundante sin cambiar el resolve ni la imagen. La telemetría de F3/CSV también se activa únicamente mientras F3 o una captura CSV están abiertos; fuera de esos casos se evitan los incrementos atómicos por draw y el intercambio de todos los contadores cada cuadro. Al abrir F3, la toma comienza limpia y se rellena en el siguiente cuadro.

## Revisión de medición — 2026-09-02

Se añadió un rango de timestamps D3D12 alrededor de la conversión y copia de cada textura dinámica. Es asíncrono como el tiempo GPU de cuadro y no inserta una espera; sólo se emite mientras F3 o el CSV están activos. Corrige la hipótesis inicial de que los ~59 MiB por cuadro fueran el coste GPU dominante.

Una muestra reciente del selector, a escala interna `2x`, registró 815 draws, 13,95 ms GPU, 1,49 ms de envío D3D12, 0 ms de espera de valla, 7 cargas de textura y **0,54 ms GPU** para sus conversiones/copias. Las subidas dinámicas no explican por sí solas los 13,95 ms. Falta separar trabajo de rasterización, estados, render targets, esperas y ejecución recompilada; no se puede atribuir todo el intervalo restante a rasterización por exclusión. No se ha eliminado ni simplificado ningún resolve ni efecto visual.

Un muestreo de 20 segundos del proceso durante el selector contabilizó aproximadamente 49 segundos de CPU acumulada entre los hilos del proceso. El hilo principal recompilado concentró 19,7 s y el procesador de comandos GPU 8,8 s; los trabajadores invitados restantes terminaban su trabajo y esperaban en objetos de sincronización normales en el instante de inspección. No se detectaron esperas de valla, creación de PSO ni contención de regiones críticas que justificasen una sincronización global.

### Cambio validado: espera inactiva del procesador de comandos

El hilo de comandos hacía hasta 500 llamadas a `SwitchToThread` al agotarse los comandos antes de consultar el evento que `UpdateWritePointer` ya señaliza cuando llega trabajo nuevo. Se redujo esa ventana activa a 64 iteraciones y, a continuación, se espera el evento durante un máximo de 1 ms. El wake-up habitual sigue siendo inmediato; el límite sólo evita un polling prolongado si no hay ningún productor. Se validó después en arranque, opening, selector, combate, episodio de historia y cierre normal, sin reintroducir los bloqueos o fallos de carga anteriores. El riesgo residual es una latencia máxima adicional de 1 ms únicamente si se pierde una señal de evento.

### Corrección validada: presentación después de recuperar el foco

La interfaz esperaba su propio tick vertical antes de presentar siempre. Cuando VSync de DXGI también estaba activado, tras perder y recuperar el foco podía encadenar dos esperas verticales y fijar erróneamente el juego cerca de 30 FPS aun cuando los timestamps GPU estaban por debajo de 9 ms. La espera de la interfaz ahora sólo se aplica cuando VSync de la superficie está desactivado; al recuperar el foco se reinicia además la cadencia almacenada y se solicita un repaint. Una segunda corrección evita sumar la espera del limitador host a `Present(1)`: actualmente el límite numérico host se aplica con VSync desactivado; con VSync activado marca la cadencia DXGI. No se redujeron frames en vuelo, escala interna o calidad. El usuario confirmó la recuperación de foco tras esta corrección. Sigue pendiente validar combinaciones de límite inferior al refresco y VSync, no deben anunciarse como plenamente compatibles.

### Workers automáticos de pipelines: arranque comprobado, beneficio pendiente de medir

El valor automático de `d3d12_pipeline_creation_threads` abría tres workers en un equipo de cuatro hilos lógicos (`3 / 4`), además del hilo principal recompilado, el procesador de comandos GPU y el driver. Eso puede producir picos de planificación cuando se crean PSO de forma diferida, especialmente en equipos modestos. La nueva política automática reserva capacidad: usa un worker con hasta cuatro hilos lógicos y, desde cinco, entre dos y cuatro workers. Un valor explícito de la cvar sigue prevaleciendo por completo. Los registros de arranque confirman cuatro workers en el Ryzen de doce hilos de desarrollo. No hay todavía una comparación de arranque frío y tirones en equipos de cuatro hilos que cuantifique el beneficio.

## Revisión 2026-09-07: coste del propio profiler y CPU real

### Experimento retirado: eliminar timestamps vacíos de F3/CSV

`D3D12CommandProcessor::EndFrameTiming` rellena con pares de timestamps vacíos todos los huecos de textura hasta 32 cuando hay algún resolve. Con cinco cargas son **54 marcas GPU sin trabajo medido cada cuadro**. Se ensayaron dos resolves de queries, separados para los rangos inicializados de texturas y resolves. La prueba rindió peor y se retiró el cambio tanto del código como del ejecutable habitual. No se da por demostrado que esos dos resolves sean la causa: la espera de envío también aparece al restaurar el resolve único. Antes de reintentarlo, estudiar la interacción con DXGI. Una posible implementación posterior sería un bloque de queries compacto, sin huecos, que siga usando un único resolve.

### Cambio 2: distinguir intervalo de CPU ocupada

F3 denomina `Cmd interval` al antiguo `Guest CPU`; se conserva el nombre CSV por compatibilidad. Se añade `RT update` (`render_target_update_cpu_time_us`, `render_target_updates`) para medir el tiempo host dentro de la actualización de render targets. Acumula ticks antes de convertirlos a microsegundos una vez por cuadro, evitando perder las llamadas inferiores a 1 us. Fuera de F3/CSV no consulta el reloj por draw.

La instrumentación nueva está compilada en la copia de diagnóstico, no instalada en el ejecutable habitual restaurado. `d3d12_trace_slow_submissions=true`, junto con F3/CSV, desglosa setup, reset, record, execute y signal para envíos de al menos 8 ms. Como máximo escribe una muestra por segundo; está desactivada por defecto. Son tiempos transcurridos en las llamadas host, no tiempo CPU ocupado del planificador.

### Referencia de esta sesión

Ryzen 5 3600 (6C/12T), RTX 5060, Windows 10, Release D3D12, escala 2x sin modificar. Se conservaron ejecutable/DLL/configuración y una copia de userdata en `out/baseline-20260907`. El usuario dejó el selector quieto, en primer plano; la compilación ya había terminado. No se han probado PCs de bajos recursos.

En una ventana de 20,040 s, el proceso consumió 43,125 s de CPU acumulada; el hilo principal invitado 19,766 s y el procesador de comandos 7,969 s. Working set: 850,73 MiB; memoria privada: 2012,09 MiB (no equivale a VRAM). El último minuto del CSV de referencia contiene 3204 cuadros: 53,39 FPS medios, 1% low 26,77 y 0,1% low 19,89; p50/p95/p99 de cuadro 17,003/32,992/34,020 ms. No hubo nuevos PSO. Esta toma es exploratoria, no tres repeticiones independientes.

El usuario confirmó Goku base (000) / Vegeta base (017) en las tres tomas. Resultados del último minuto, con la misma escala y VSync activado:

| Variante | FPS medios | 1% low | 0,1% low | p50 cuadro | p50 GPU | p50 envío host |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Referencia | 53,39 | 26,77 | 19,89 | 17,003 ms | 11,623 ms | 1,659 ms |
| Queries separadas + RT update | 32,56 | 27,99 | 23,79 | 33,003 ms | 11,695 ms | 15,901 ms |
| Query resolve único restaurado + diagnóstico | 48,89 | 26,24 | 19,86 | 16,005 ms | 11,722 ms | 8,901 ms |

**Ninguna variante nueva se acepta como mejora.** En la segunda toma la CPU acumulada bajó a 36,219 s/20,041 s, pero también bajó la cantidad de cuadros: no es una mejora de eficiencia demostrada. La actualización de RT midió unos 0,24 ms en las revisiones instrumentadas. En el registro detallado del selector el bloqueo se concentra en `ID3D12CommandQueue::ExecuteCommandLists`: ~7–11 ms en muestras lentas; la codificación ronda 0,9–1,1 ms y reset/signal sólo centésimas. El runtime y la presentación DXGI comparten la cola directa. La siguiente prueba aislará VSync, sin presentar ese cambio de configuración como una optimización ni modificar los ajustes habituales.

Las tres instancias alcanzaron el selector por intervención del usuario y terminaron con el mensaje de cierre normal. No se validó combate/historia en esta sesión. Los CSV están en `out/baseline-20260907/logs/baseline.csv` y `out/candidate-20260907/logs/{candidate,diagnostic}.csv`. El módulo experimental de queries separadas se conservó como `rexgpu-xenos-rb1-sparse.dll` dentro de la copia candidata; no lo carga el ejecutable habitual.

El muestreo previo y la lectura del código apuntan al sondeo de sincronización `sub_8250F920`, utilizado por varios bucles de espera del invitado. La traducción omite las instrucciones de espera/prioridad `db16cyc`/`cctpl`; no se ha sustituido el bucle por un `Sleep` ni omitido su condición. Ese cambio necesita estudiar sus llamadores y señales de finalización antes de alterar temporización.

### Reproducibilidad

`tools/summarize_perf.ps1 -CsvPath <archivo> -LastSeconds 60` analiza el tramo final sin filtrar draws ni descartar tirones. Los percentiles usan nearest-rank; los lows son 1000 dividido por la duración media del 1%/0,1% de cuadros más lentos. Cerrar normalmente o desactivar CSV antes de leerlo: actualmente se abre en modo exclusivo en Windows. Mantener escena, personajes, formas, escala, foco, caché caliente y configuración iguales. Repetir tres veces por variante antes de generalizar; una prueba en este PC no valida los objetivos de hardware del plan.

La captura visual automática está bloqueada en este Windows por `SetIsBorderRequired: interfaz no compatible (0x80004002)`. La selección de escena se verifica con el usuario. No se debe registrar como validación visual automática.

### Prueba sin VSync y revisión retirada del planificador (7 septiembre, tarde)

**RETIRADA:** el usuario comunicó ralentización general con esta revisión. Se restauraron los tres módulos anteriores de la copia candidata y se revirtieron los cuatro archivos fuente afectados. No instalar ni repetir esta revisión como candidata a mejora.

La copia de diagnóstico se ejecutó con `--vsync=false --frame_limit=60`, escala 2x, sin cambiar el TOML habitual. El usuario confirmó que llevaba unos quince minutos en el selector y cerró normalmente a las 19:49:05. El último minuto de `logs/diagnostic-vsync-off.csv` contiene 3243 cuadros: **54,05 FPS medios**, 1% low **27,75**, 0,1% low **21,38**, p50/p95/p99 **16,998 / 32,998 / 34,022 ms**. GPU p50 11,660 ms; envío host p50 1,366 ms, p95 16,612 ms. No hubo nuevos pipelines. Desactivar VSync no elimina los saltos largos. Es una prueba de configuración, no una optimización aceptada. El depurador se adjuntó brevemente varios minutos antes; no durante este tramo final.

La revisión del código encontró dos decisiones que no se habían actualizado al añadir VSync explícito y el limitador host a D3D12:

- `AreUITicksNeededFromUIThread` seguía habilitando el reloj vertical auxiliar con F3; con VSync desactivado, `PaintFromUIThread` podía esperar además ese reloj antes del limitador.
- `GetDesiredPaintModeFromUIThread` permitía presentar desde el productor de comandos al ocultar los overlays, aunque esa presentación ahora puede dormir o esperar a VSync.

La capacidad experimental `IsSurfacePresentationPacedFromUIThread` identificaba los backends que ya controlaban la cadencia. D3D12 devolvía true porque aplicaba `Present(1)` o el límite host de 30–240 FPS. El planificador evitaba su tick adicional y conservaba la presentación en el hilo UI incluso sin overlays. Aunque parecía evitar esperas redundantes, la prueba empeoró. La capacidad ya no está en el código; se recuperó la política anterior.

Se compilaron `rexruntime` y `rexgpu-xenos` en Release correctamente; pasó también la prueba del analizador CSV. Sólo se había preparado `out/candidate-20260907`; sus módulos anteriores se guardaron en `before-pacing-20260907`. La versión habitual sigue siendo la referencia. No se cambiaron resolución, efectos, lógica, audio ni recursos. Los FPS del CSV son intervalos del invitado, no una medida de imágenes únicas presentadas en pantalla; no basta con que aumenten para aceptar un cambio.

El proceso de prueba cerró normalmente a las 19:56:27. `logs/pacing-vsync-off.csv`, último minuto: 2024 cuadros, **33,73 FPS medios**, 1% low **15,34**, 0,1% low **6,68**; p50/p95/p99 **32,010 / 35,015 / 49,042 ms**. El tramo no es una escena idéntica durante todo el minuto (draws medios 639 frente a ~686 del selector), por lo que no se presenta un porcentaje de mejora/regresión A/B estricto. La captura del usuario sí confirma el selector Goku/Vegeta con intervalo de comandos ~33,29 ms, envío D3D12 ~16,12 ms y GPU ~11,57 ms. El usuario informa además ralentización en todo el juego: evidencia suficiente para rechazar el cambio, sin exigir más pruebas de una versión peor.

Los módulos rechazados se conservaron bajo `out/candidate-20260907/rejected-pacing-20260907`. La copia candidata fue restaurada desde `before-pacing-20260907` y se verificaron sus tres SHA256 contra el respaldo. Ejecutable, runtime, plugin y TOML de la versión habitual siguen coincidiendo con `out/baseline-20260907`. El tiempo de espera sigue concentrado en `ExecuteCommandLists` (~12–15 ms en el log del fallo), pero estos datos no prueban aún su causa interna. No acumular más cambios de planificación antes de aislar el envío y la presentación compartida.

### Presentación externa y espera invitada — 11 septiembre

Se añadió a `tools/portable/presentmon-2.5.1` el ejecutable portátil oficial de PresentMon 2.5.1 (firma Authenticode válida; SHA256 `9BEC3083069F58F911E6A512F4806DB51A27BD096103087BC1D05EF54C80A191`). Permite observar la cola DXGI sin activar F3/CSV dentro del juego. En una captura de 44,85 s del selector de referencia con F3 cerrado se registraron 2666 llamadas a Present, **59,44 presentaciones/s**, 15,66 ms medios dentro de Present y 12,09 ms medios de trabajo GPU atribuido. No demuestra 59,44 cuadros nuevos de simulación: el patrón alterna presentaciones con trabajo gráfico alto y bajo. Además, la sesión cambió repetidamente entre `Independent Flip` y `Composed Flip` al alternar el foco para coordinar la prueba, por lo que no es aún el benchmark final estable.

El muestreo del hilo invitado lo localizó en `sub_8251D8A0`, cuyo bucle llama a `sub_8250F920` mientras espera progreso de una cola. Esta última conserva en el XEX un bloque de 32 instrucciones `db16cyc` por iteración, pero el generador actual las emitía sólo como comentarios. El resultado era una espera host sin ninguna pausa de procesador, ocupando prácticamente un núcleo completo.

Se preparó una optimización incremental mediante `[[midasm_hook]]` en `0x8250F940`: `Rb1GuestPollPause` ejecuta ocho `_mm_pause` por vuelta del bloque, cuatro vueltas como en el invitado, recuperando 32 indicaciones de espera. No modifica la lectura de progreso, el watchdog de 5000 ticks, los valores de retorno ni llama a `Sleep`. Codegen informó **1 unidad escrita y 188 intactas**; la compilación Release terminó correctamente. El símbolo está enlazado en la candidata y la versión habitual fue restaurada byte a byte desde la referencia.

La prueba vive en `out/candidate-pollpause-20260911` (rb1.exe SHA256 `2188D090D91B0EB8D01FD4E2054E6471C91D2CF819F5F32A5FBEF0D2AD12465F`). Está pendiente confirmar selector, comparar desde fuera durante 30 s y probar cierre/combate. Una muestra no confirmada de 10 s dio 19,516 s de CPU de proceso; el hilo más activo siguió cerca de un núcleo (9,94 s/10 s), algo esperable porque `PAUSE` sigue siendo espera activa. El posible beneficio es reducir contención de ejecución/SMT, no necesariamente bajar el contador de tiempo CPU. No promover esta candidata antes de validar rendimiento y estabilidad.

## Candidata de bajos recursos — 1 diciembre 2026

Build limpia e independiente en `out/lowend-20261201`. Durante las mediciones la versión habitual no se modificó (hashes iguales a `baseline-20260907`); después se promovió a ella con autorización del usuario, con copia previa en `out/backup-habitual-20261201`. Parche completo del SDK en esa carpeta (`sdk-changes-20261201.patch`); fuentes anteriores en `out/sdk-backup-20261201`.

### Causa 1 (GPU): transferencias EDRAM inútiles

El nuevo perfilador por draw (`perf_draw_profile="logs/dp.csv"`, apagado por defecto, captura un cuadro de cada 300) atribuyó **8,8 de 12,5 ms** del selector a `rt_update`, no a draws (2,9), resolves (0,39) ni texturas (0,24). Esto corrige la hipótesis previa: `RT update` (~0,24 ms) sólo medía CPU.

RB1 limpia depth/stencil y color dibujando un rectángulo con el EDRAM reinterpretado como 4xMSAA (VS `1E6883FCCDE1F688`, sin PS). El port copiaba antes todo lo que se iba a sobrescribir y, sin `SV_StencilRef` (NVIDIA), el stencil en ocho pasadas.

1. `execute_unclipped_draw_vs_on_cpu` pasa a `true` (valor original de Xenia). Evita suponer que una limpieza con scissor 8192 toca todo el EDRAM.
2. `skip_overwritten_edram_transfers` (nueva, `true`, conmutable en F4). `DrawExtentEstimator::GetFullyCoveredRectangle` calcula de forma conservadora la zona cubierta; lo que el draw sobrescribe no se transfiere, y los tiles con depth 0/1 o stencil constantes se restauran con un clear. Sólo D24S8, sin pixel shader, z ALWAYS con escritura y stencil ALWAYS/REPLACE. Cualquier otra escritura invalida el seguimiento.

### Causa 2 (CPU): espera activa invitada

El hilo principal pasaba el 83 % de las muestras en la espera de `sub_8251D8A0`/`sub_8250F920`. `Rb1GuestPollPause` gira 64 sondeos y después duerme 0,5 ms con un temporizador de alta resolución (Windows 10 1803+; si no existe, cede el hilo como antes). Predicado, watchdog y retorno intactos. Sustituye a la candidata PAUSE, que seguía siendo espera activa.

### Causa 3 (ritmo): cola DXGI saturada

Los cuadros >25 ms de los tramos con caída coinciden con envíos bloqueados >12 ms. En la referencia, `Present(1)` bloqueaba 16,2 ms y la imagen tardaba 82,8 ms en mostrarse. `d3d12_max_frame_latency` (nueva, 2; 0 restaura lo anterior; requiere reinicio) usa una swap chain esperable: la espera ocurre en CPU antes de enviar nada a la cola compartida. No reintroduce la política de planificación rechazada el 7 de septiembre.

Una toma con la ruta de render original (sin estos cambios, sólo con el perfilador) quedó fija en 29,9 FPS por este bloqueo. Por tanto, **las regresiones a ~32 FPS atribuidas a las queries separadas y al planificador no eran concluyentes**: pudieron ser este enganche. No se han vuelto a probar.

### Mediciones (Ryzen 5 3600 + RTX 5060, selector Goku/Vegeta, 2x, 686 draws)

| | Referencia | Candidata |
| --- | ---: | ---: |
| GPU por cuadro, perfil por draw | 12,5 ms | 4,5 ms (a menor reloj) |
| Transferencias EDRAM | 8,8 ms | 0,25 ms |
| Uso GPU / potencia | 78 % / 86 W | 29 % / 42 W |
| CPU del proceso, 12 hilos | 219 % | 116 % (antes de la swap chain esperable) |
| CPU del hilo principal, 12 hilos | 98 % | 12 % |
| Afinidad 2C/4T: FPS | 29,99 | 60,00 |
| Afinidad 2C/4T: 1 % low | 27,2 | 54,5 |
| Afinidad 2C/4T: cuadros >25 ms | 1650 de 1650 | 0 de 3301 |
| Present / retardo a pantalla (12 hilos) | 16,2 / 82,8 ms | 0,21 / 49,6 ms (*) |

(*) La toma de presentación de la candidata fue con Androide 17/Vegeta, no con Goku. A 1x en 2C/4T: 60,00 FPS y GPU p50 2,62 ms. La CPU total en 2C/4T (136 % a 60 FPS frente a 151 % a 30 FPS) no es comparable directamente porque la referencia producía la mitad de cuadros.

Combate completo jugado por el usuario (Buu/Goku, 2C/4T, 2x): 59-60 FPS por tramo de 10 s, ningún envío >12 ms; picos aislados de hasta 101 ms en cargas y transiciones. Imagen comprobada en menú, selector, combate (sombras, aura, HUD) y WMV, y en pausa alternando la opción. Pantalla completa, maximizar y minimizar/restaurar sin errores ni cuadros largos.

### Límites

- Una toma por variante; había otras aplicaciones abiertas (inactivas). La afinidad 2C/4T de un Ryzen 3600 **no es** un PC modesto: conserva su frecuencia, caché y la RTX 5060.
- Sin probar: GPU Intel/AMD (usan otra ruta de stencil), portátil con iGPU, modo historia, VSync desactivado, monitor a 75 Hz con esta build.
- `tools/measure_scene.ps1` mide CPU por hilo y GPU desde fuera del proceso. No adjuntar depuradores ni muestreadores durante una medición: suspenden hilos y contaminan el ritmo.

## Paquete para Steam Deck (Proton) - 1 diciembre 2026

`out/RB1-SteamDeck.zip`: build de Windows para Proton, 1x, pantalla completa. **No probado en una Deck ni con vkd3d-proton.** No es nativo: el backend Vulkan no tiene los arreglos de RB1.

- Vídeo: `op.rbv` (generado con `tools/dump_wmv_nv12.cpp` y `tools/convert_movie.py`) evita depender del WMV de Media Foundation. Un JPEG en gris por plano; 2789 cuadros, PSNR medio 53,9 dB (peor 45,1), 3,1 ms por cuadro (máx. 6,9). Sólo se usa si existe junto a `op.wmv`; en la versión de PC no existe y sigue Media Foundation.
- Ruta AMD (stencil reference): una limpieza sólo de depth con stencil constante ya no copia. Validada con WARP (`--d3d12_adapter=-2`) en vídeo, menús y selector: imagen correcta, transferencias 15,6 de 618 ms. Falta combate en esa ruta.
- La versión habitual no incluye estos dos cambios (binarios del 1 de diciembre a la 01:26). El SDK sí: parche en `out/deck-work/sdk-changes-deck.patch` más `host_wmv_decoder.*`.

### Resultado en la Deck y sustitución por la versión nativa

El usuario probó el paquete de Proton: arranque de 3-4 min, menús bien, selector a cámara lenta y combate lento con los dos personajes cerca. Análisis de sus registros, cambios y mediciones en `STEAMOS.md`.
