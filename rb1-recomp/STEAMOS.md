# Versión nativa para SteamOS

Estado: 1 diciembre 2026. Paquete `out/RB1-SteamOS.zip`, montado desde `out/RB1-SteamOS`.
Binario Linux x86-64-v3 con render Vulkan; sin Proton ni Wine. **No probado todavía en una Deck.**

`out/RB1-SteamOS/assets` usa junctions y hardlinks: no borrarla con herramientas que sigan enlaces.

## Por qué (registros de la Deck con Proton)

| Zona | Dato | Conclusión |
| --- | --- | --- |
| Arranque | 75 s validando 34.000 rutas con `weakly_canonical`, más la traducción de ficheros de Wine | Validación léxica: 12 s → 0,15 s en el PC |
| Selector | GPU 11,2 ms, envío 1,8 ms, pero cuadro invitado de 33 ms | La GPU no es el límite |
| Selector | 47 fallos de página y 129 cambios de protección por cuadro (18 y 33 en los menús) | Trabajo de CPU y sincronización que Wine encarece |
| Contador de la Deck | 60, con el juego a cámara lenta | Cuenta presentaciones; la simulación va atada al cuadro invitado |

## Cambios en el SDK

Esperas (`core/threading_posix.cpp`, reescrito). Antes: sondeo cada 1 ms en `WaitMultiple`, y en las esperas
alertables el resto menor de 1 ms se truncaba a 0 y giraba: un núcleo al 100 % en el hilo de la GPU.
Ahora, listas de hilos en espera y un futex por hilo; nada sondea ni reserva memoria.

| Prueba (`tw.cpp`, WSL1) | Antes | Ahora |
| --- | --- | --- |
| Ida y vuelta entre dos hilos | 5,99 µs | 0,5-1,4 µs |
| CPU en 100 ms de esperas alertables de 1 ms | 93,8 ms | 0 |
| Semáforo, 4 productores y 6 consumidores, 120.000 | 47 ms | 21 ms |
| Auto-reset con 6 hilos, por señal | 15,5 µs | 6,9 µs |
| `WaitAll` (5 filósofos) | 22 ms | 8-10 ms |

Además: suspensión aplazada mientras el hilo tiene el cerrojo de un objeto, doble `pthread_join` corregido,
sin `SCHED_FIFO`, timer slack de 1 ns y cola de temporizadores que duerme en vez de sondear.

- Reloj (`clock_posix.cpp`): la frecuencia se deducía de la resolución del reloj. Con resolución de 100 ns el juego iba 100 veces acelerado.
- Memoria (`memory_posix.cpp`, `xmemory.cpp`, `mmio_handler.cpp`): `memfd`, sin leer `/proc/self/maps` en cada fallo de página, y kernels sin `MAP_FIXED_NOREPLACE`.
- Señales (`exception_handler_posix.cpp`): un fallo no atendido volvía a ejecutar la instrucción sin fin. Ahora se registra y pasa al manejador anterior o termina.
- `exceptions.h`: `pthread_exit` (ExTerminateThread) atravesaba los `catch (...)` generados y ejecutaba la recuperación.
- Audio: sin salida utilizable se usa el controlador silencioso de SDL; si no, el juego llamaba a una función inexistente y se cerraba.
- SDL: bibliotecas con número de versión (`libX11.so.6`...). Sin él no habría ventana ni sonido fuera de un sistema de desarrollo.
- Vulkan: transferencias EDRAM omitidas, vídeo del port, sesgo de exponente de texturas (SPIR-V leía la palabra 4 en vez de la 3; colores saturados), `clear_memory_page_state=false` (269 copias y 258 pases menos por cuadro: de 2,7 veces el coste de D3D12 a uno similar), contadores para el CSV (dibujos, vértices, GPU con timestamps, envíos, esperas) e hilos de pipelines con menos prioridad.

## Compilar

Herramientas en `tools/portable`; nada se instala. Compilador: el mismo llvm-mingw, con `--target=x86_64-linux-gnu`.

- Sysroot: Steam Runtime 3 «sniper» de Valve (`tools/portable/steamrt-sniper`), glibc 2.31, libstdc++ 14 estática.
- `linux-steamrt.cmake`, `pkgconf.py` (pkg-config mínimo).
- `out/deck-work/scripts`: `lcfg.sh` (configurar), `lb.sh rb1` (compilar en `out/linux-release`), `lt.sh <s>` (compilar, copiar y ejecutar en WSL), `lr.sh <s>` (sólo ejecutar), `tw.sh` (pruebas de esperas).
- Paquete: `python tools/package_steamos.py out/RB1-SteamOS out/RB1-SteamOS.zip --strip <llvm-strip>`. El ZIP debe llevar permisos de Unix; 7-Zip y el Explorador no los guardan.
- Caché de pipelines: `convpso.cpp` convierte `4E4D0803.fbo.vk.xpso` de Windows a Linux (2 bytes de relleno menos por registro).

## Probar en WSL1

`tools/portable/linux-test` ejecuta el binario con Xvfb y lavapipe, sin instalar nada. `shim.so` suple lo que WSL1 no tiene:

- no hay `memfd` ni sitio en `/dev/shm`: la memoria invitada va a `arena.bin`, truncado en cada arranque;
- rechaza `MAP_FIXED_NOREPLACE` con `EOPNOTSUPP`;
- las señales no traen `REG_ERR` ni `fpregs`, **y pierden la mitad alta de los registros AVX** (`t3.c` lo reproduce sin el juego): `shim.c` los guarda y restaura;
- temporizadores de 15,6 ms.

El rendimiento en WSL no dice nada de la Deck. `LD_LIBRARY_PATH` tiene prioridad sobre `$ORIGIN`: no dejar un `librexruntime.so` en `linux-test`.

## Validación (WSL1 + lavapipe, 1 diciembre 2026)

- 18 minutos seguidos sin errores: carga, intro completa (`op.rbv`), título en 3D y demo Goku/Vegeta (personajes, sombras, auras, polvo, ráfagas).
- Color idéntico a D3D12 en la misma escena (`out/baseline-20260907`): rojo del logotipo (237,1,0) en la demo y (228,1,3) en el título; blanco 255. La demo lleva un filtro oscuro propio del juego.
- El binario sin símbolos extraído del ZIP arranca con `rb1-medir.sh`, crea 293 de 293 pipelines en 1,3 s, escribe el CSV y termina al recibir SIGTERM.
- Las pruebas usan el mismo código de render que la build Vulkan de Windows, comprobada en menús, selector y combate.
- Sin probar: RADV, gamescope, mando de la Deck, sonido real, rendimiento.

`demo.ps1` abre una copia de prueba de Windows sin mando ni sonido y captura sólo su ventana; aun así puede confundir al usuario si está jugando: avisar antes.

## Segunda versión (2 diciembre 2026)

Tras la primera prueba en la Deck (OLED, RADV VANGOGH, Mesa 24.3, MAILBOX 1280x800): 60 fps a 7 W, pero tirones visuales puntuales, imagen 16:9 estirada a 16:10, y petición de la opción «Botones».

### Tirones

- **RenderDoc.** El SDK hacía `dlopen("librenderdoc.so")`, que SteamOS trae, y todo Vulkan pasaba por su capa de captura. Ahora sólo se usa si ya está cargado (`DynamicLibrary::LoadIfAlreadyPresent`, `RTLD_NOLOAD` / `GetModuleHandleExW`), y `rb1.sh` hace `unset ENABLE_VULKAN_RENDERDOC_CAPTURE`.
- **Ritmo.** El vblank del invitado es un temporizador libre de 60,000 Hz y la pantalla tiene su propio reloj: en MAILBOX, el momento en que el fotograma está listo deriva por el intervalo de refresco y, al cruzar el momento en que el compositor lo toma, hay refrescos sin fotograma nuevo y otros con dos, aunque el contador marque 60. Medido en Windows con una pantalla simulada de 59,8 Hz: 60 repetidos y 73 sustituidos por minuto.
  `src/ui/frame_pacing.cpp` (cvar `match_display_refresh`, por defecto sólo en Linux) lee el vblank real con `DRM_IOCTL_WAIT_VBLANK` relativo 0 sobre `/dev/dri/cardN` (no hace falta ser el compositor; en Windows, `DwmGetCompositionTimingInfo`), estima el periodo con 30-600 muestras y ajusta el intervalo del vblank del invitado (`graphics_system.cpp`) al de la pantalla con una corrección PI de ±0,5 % para que el fotograma esté listo al 40 % del intervalo. El momento «listo» lo da una valla propia tras el envío del pintado (`VulkanPresenter::FrameReadyMonitor`, hilo «Frame Pacing»). Sólo actúa si la pantalla está a ±2,5 % de un múltiplo de 60 Hz (a 90 Hz no; recomendar límite 60 en la Deck OLED). Contadores CSV `display_phase_percent`, `display_repeated_frames`, `display_replaced_frames` y una línea «Frame pacing» por minuto en el log. `match_display_refresh_test_hz` simula una pantalla. Con la simulación: 59,80 fps exactos, fase estable en 39 %, 0 repetidos.
  En Linux el hilo del vblank duerme hasta el siguiente vblank en vez de despertar cada milisegundo.
- **Presentación desde el hilo de interfaz.** El aviso de logros del SDK está siempre registrado como diálogo, así que la presentación pasa por el hilo de la interfaz (evento SDL); en Windows además espera el vblank de DXGI. `achievement_toast_on_demand=true` lo registra sólo mientras hay un logro y presenta desde el hilo de la GPU, pero con lavapipe/X11 en WSL eso corrompe el montón de lavapipe (3 de 3 caídas; sin ello, 0 de 4): queda desactivado por defecto.

### 1280x800 sin estirar (`src/graphics/util/extended_height.cpp`)

El juego dibuja todo en una única superficie 1280x720 (color en la EDRAM 0, profundidad en 0x2D0), hace tres resolves completos (color, profundidad, frontbuffer) y un pase final. En vez de parchear el código del juego, el backend Vulkan modifica el estado de cada dibujo y lo restaura después (`ExtendedHeightScope` en `IssueDraw` / `IssueCopy`):
- la profundidad 0x2D0 pasa a 16·ceil(alto/16) teselas;
- en la superficie principal, el viewport pasa a alto/2 y `ndc_scale.y` se multiplica por 720/alto: todo se dibuja igual de grande y centrado, pero el recorte llega a las 800 líneas, así que el 3D muestra más arriba y abajo;
- los quads que cubren exactamente ±1 (limpiados, posproceso, fundidos con texturas pequeñas o que leen copias de la superficie) se estiran a la superficie entera; una imagen grande a pantalla completa no;
- los rectángulos de limpiado en píxeles (1280x720, o 640x360 con 4xMSAA) se escalan;
- los resolves completos de 1280x720 se redirigen a memoria propia de 1280x800 (8 copias de 4 MB reservadas al arrancar, antes de que el juego ocupe la memoria física; el juego usa 7) y las fetch constants que las leen se reescriben;
- el frontbuffer se presenta como 1280x800 con aspecto 16:10.
Cvar `picture_height`: 0 automático según el tamaño de la superficie de la ventana (Linux), 720 desactivado (Windows), o un valor fijo hasta 800. Probado en Windows (título, menú principal, sagas, selector, escena y combate) y en WSL (5,5 minutos, sin errores). Lo que el juego descarta por estar fuera de su pantalla 16:9 no aparece en las franjas.

### Botones

`src/button_icons.cpp` (ver su cabecera). Los dos textos añadidos a la pantalla de Controles (copias del 18 con cadenas propias en memoria del sistema) deben existir sólo durante su actualización por fotograma: si siguen ahí cuando el juego destruye la pantalla al salir de Opciones, el hilo principal acaba leyendo un puntero nulo en bucle (bloqueo). `--buttons_option=false` quita la fila.
Las texturas de los demás paquetes (QTE de `instruction_controller`, L/R del museo, la selección de mapa, el historial y los ránkings) se generan para PS3 y SteamOS a partir de los iconos 00–25 de cada estilo si no hay un DDS propio (`GetGenerated`: escalado bilineal con alfa premultiplicado, centrado, «_off» atenuado, codificación DXT5 propia). `mapselect_hard` es de 32 bits sin comprimir: el gancho de carga también informa de `k_8_8_8_8`. Las flechas de la música, el «+» y la explosión de los QTE se dejan.

En la Deck aparecían franjas arriba y abajo: el juego dibuja cada fotograma, tras la copia final, una rejilla de 200 quads (VS `88FD4757BA423D4F`) que vuelve a muestrear la imagen; ahora siempre cubre la superficie entera. Texturas de PS3 en `buttons/ps3` (iconos 00-25 de `dbz_font_pad` y `option_hard/` con el panel `pl_controller` 1024x512 en mosaico, comprobado con una imagen de prueba). `buttons/steamos/LEEME.txt` explica nombres y tamaños. Panel original exportado con `out/deck-work/scripts/export_controller.py`.

### Herramientas de prueba

- `test_input_file` (`src/input/input_system.cpp`): sustituye los mandos por pulsaciones de un fichero; sólo para copias ocultas (`deck-work/scripts/start.py`, `go.py`, `nav.sh`, `ctl.sh`, `fight2.sh`, `stop.py`).
- `deck-work/scripts/trace_build.py`: ejecutable instrumentado (escrituras en una dirección, llamadas con tiempo).
- `deck-work/scripts/fdump.py on|off`: volcado de los dibujos de un fotograma en el backend Vulkan (`framedump.txt`).
- `cpl.sh` copia la build de Linux: el post-build de `rb1` no actualiza `librexgpu-xenos-rb1.so` si sólo cambia el plugin.

## Batalla online por Steam (3 diciembre 2026)

Sustituye a Xbox LIVE (textos «Steam» en todos los idiomas, «Steam Party» en las texturas `text_common_menu/tx_online_{off,on}004.dds`). Todo en el SDK:

- `kernel/xam/online.{h,cpp}`: backend `steam` (por defecto) o `local` (`--online_backend=local --online_local_id=N --online_local_dir=<carpeta compartida>`, para probar varias copias en un PC sin Steam). `steam_api64.dll` / `libsteam_api.so` se cargan en tiempo de ejecución desde la carpeta del ejecutable (API plana, `ManualDispatch`); sin ellos o sin Steam abierto, el juego sigue sin modo online. AppID 480 (`--online_steam_appid`). Identidad: XUID = `0x0009<<48 | cuenta`, dirección virtual 10.x.y.z por jugador, XNADDR con la cuenta en `abOnline`. Cabeceras de Steamworks en `kernel/xam/steam/`.
- `apps/xgi_app.cpp`: XSession* sobre salas de Steam (crear/unirse/buscar/borrar/detalles, contextos y propiedades como datos de la sala, filtro `game=rex-<TITLEID>-1`). Las peticiones lentas se completan después (`online::BeginRequest/TakeRequestOverlapped`).
- `xam_net.cpp`: los sockets UDP del juego van a `127.0.0.1` y un puente reenvía lo que mandan a 10.x.y.z por `SteamNetworkingMessages` (cabecera de 6 bytes con los puertos virtuales); lo que llega entra por sockets de relevo que representan al remitente. `WSARecvFrom` tenía mal los argumentos (faltaba `fromlen`; el overlapped es el 9.º) y ahora completa en segundo plano; `WSAGetOverlappedResult`, `XNetQosListen/Lookup` (datos QoS en la sala, ping estimado por Steam), `XNetXnAddrToInAddr/InAddrToXnAddr`, claves y conexiones implementadas.
- Invitaciones: `XamShowGameInviteUI` abre el diálogo de Steam; aceptar una invitación (o «Unirse») con el juego abierto lanza `XN_LIVE_INVITE_ACCEPTED` y `XInviteGetAcceptedInfo` (0x58023) devuelve la sesión. `XamShowGamerCardUIForXUID` abre el perfil de Steam; `XamUserAreUsersFriends` usa los amigos de Steam; 0x5800E (lista de silenciados) responde que nadie lo está. Nombre del jugador = nombre de Steam (Latin-1, 15 caracteres).
- `config/rb1_codegen.toml`: 43 funciones a las que sólo se llega por tablas virtuales (0x823BC498 cerraba el juego al acabar el primer combate online). 0x82600A64 es un thunk de importación: no se declara.

- Sin el overlay de Steam (juego no lanzado desde Steam), la tarjeta de jugador abre el perfil en el cliente (`steam://url/SteamIDPage/<id>`) y el diálogo de invitar abre la lista de amigos (`steam://open/friends`).

### Icono y Discord

- `res/rb1.ico` (copia de `dbz4.ico`) va como recurso del exe (`res/rb1.rc`); SDL lo usa para la ventana y la barra de tareas. En Linux la ventana carga `icon.bmp` de la carpeta del ejecutable (`window_sdl.cpp`), y `rb1.png` sirve para el acceso directo de Steam (`cpl.sh` los copia al paquete).
- `src/discord_presence.cpp`: Rich Presence por la IPC local de Discord (tubería `discord-ipc-N` en Windows; socket en `$XDG_RUNTIME_DIR`, Flatpak o Snap en Linux), sin SDK. Muestra «Jugando a <nombre de la aplicación de Discord>» con el tiempo de juego. Cvar `discord_app_id`, por defecto `1578131608823795733` (la aplicación «Dragon Ball: Raging Blast» creada por el usuario; vacía = desactivado). Comprobado en Windows: el log dice `Discord: showing the game in the activity`.

Probado con dos copias ocultas y el backend local (`deck-work/scripts/online_test.ps1`): crear partida, partida rápida que la encuentra, sala con los dos jugadores, «Listo», selección de personajes, combate de 3 minutos sincronizado y `XSessionEnd`. Falta: prueba real con dos cuentas de Steam y voz (la partida igualada, más abajo); los marcadores se describen abajo. Si el juego no está abierto al aceptar una invitación, Steam abre Spacewar.

## Marcadores, país y sockets de Linux (3 diciembre 2026, noche)

- **Marcadores** (`kernel/xam/xam_stats.cpp`, `include/rex/kernel/xam/stats.h`): las vistas de estadísticas del título se leen de la sección XVC2 del XDBF (propiedad de la puntuación, agregación «mejor» `0x800B` o «última» `0x8001`, columnas). Cada vista es un marcador del servicio online (`rex-<TITLEID>-view-<id>`, en Steam descendente, `KeepBest`/`ForceUpdate`, columnas como *details* int32); en el backend local, `board_*.txt` en la carpeta compartida. Implementados `XamUserCreateStatsEnumerator` (por rango/XUID/puntuación), `XUserReadStats` (0x0B0021) y `XSessionWriteStats` (0x0B0025; los desplazamientos eran xuid@8, vistas@16/20). La sesión de un jugador con estadísticas (`0x706`, sin host ni datos) se trata como local. Vistas de RB1: 5/6 Partida igualada (puntos de batalla, victorias), 7–B Prueba de superbatalla. Probado con el backend local: subida al entrar en Marcadores, «Mejores jugadores», «Mi clasificación», tablas vacías. Steam (Spacewar, compartido por todos los que usen el port) sin probar en Windows para no escribir en los marcadores de la cuenta del usuario.
- **País** (`p69_country.py`): la columna `0x10000007` lleva en el byte alto el *locale* de la consola, que el juego dibuja como bandera. `user_country` vale 0 (automático) por defecto: país de Steam por IP (`GetIPCountry`), si no la ubicación de Windows (`GetUserGeoID`) o el territorio de `LC_ALL`/`LC_MESSAGES`/`LANG`; EE. UU. si no se sabe. Lo usan `XamGetLocale`, `XamGetCountry` y `XCONFIG_USER_COUNTRY`. Log: `Locale: country ES (31)`.
- **Sockets en Linux** (`p68_linux_sockets.py`): `FIONBIO`/`FIONREAD` de Winsock (argumento big endian en memoria del invitado) se traducen a `fcntl(O_NONBLOCK)`/`ioctl`; las opciones `SOL_SOCKET` (0xFFFF) a las de POSIX; `select` recibe el descriptor más alto + 1. El socket de «Batalla online» quedaba bloqueante y su primera lectura congelaba el juego en la Deck (`rb1_010.log`). Falta comprobarlo en la Deck.

## Opciones de pantalla en el menú del juego (5 diciembre 2026)

`src/display_options.cpp` (ver su cabecera) añade páginas a Opciones > Pantalla, tras las cuatro filas del juego: se pasa a ellas bajando desde la última fila (y subiendo desde la primera), con un indicador «n/N». Mismo panel, resaltado, descripciones, sonidos y botones Confirmar/Atrás que el juego (ganchos de `sub_82378578` por fotograma, `sub_82379C60` entrada y `sub_8237B4B8` colocación de los sprites; textos propios en memoria del sistema dibujados con `sub_8229D010`). Español si `user_language` es 5; si no, inglés.

| Fila | Valores | Cuándo se aplica |
|---|---|---|
| Modo de pantalla | Ventana, Pantalla completa (escritorio sin bordes), modos exclusivos del monitor `AnchoxAlto` | al confirmar |
| Frecuencia | las del monitor para ese modo (sólo con modo exclusivo) | al confirmar |
| VSync | Sí / No | al momento |
| Antialiasing | No, FXAA, FXAA extremo (`swap_post_effect`) | al momento |
| Reescalado | Bilineal, AMD CAS, AMD FSR 1.0 (`present_effect`) | al momento |
| Resolución interna | 1280x720 × k (k ≤ máximo de la GPU y ≤ 2× el escritorio) | al reiniciar (se dice en la descripción) |

La escala que muestra «Resolución interna» se calcula como `TextureCache::GetConfigDrawResolutionScale` (1 es también el valor por defecto: no significa «sin elegir»; antes 1280x720 se mostraba como la escala en uso). Atrás deshace todo lo cambiado desde que se abrió el panel. Confirmar guarda en `userdata/display.cfg` (líneas `cvar valor`) sólo lo elegido en el menú: no los valores de la línea de órdenes (un lanzador) ni los predeterminados. Al arrancar, `display.cfg` gana a `rb1.toml` y la línea de órdenes gana a `display.cfg`.

SDK:
- `ui/window_sdl.cpp`: cvar `fullscreen_mode` (`AnchoxAlto@Hz`, vacío = escritorio) con `SDL_SetWindowFullscreenMode`; `rex_get_display_modes` (modos del monitor, en `include/rex/ui/display_info.h`) y `rex_get/set_draw_resolution_scale` (el backend informa de la escala real y la máxima: D3D12 `ClampDrawResolutionScaleToMaxSupported`, Vulkan 7).
- Cambios en caliente: `present_effect` y nitidez de CAS/FSR (`Presenter::ReloadGuestOutputPaintConfigFromUIThread`), `vsync` (rehace la swapchain en Vulkan; D3D12 lo lee en cada presentación), `swap_post_effect` (`CommandProcessor::SetDesiredSwapPostEffect`; la cola `pending_fns_` del hilo de la GPU ahora tiene mutex), `fullscreen` desde cualquier hilo.
- `REX_HAS_FIDELITYFX_SDK=1` en todos los objetivos que incluyen el `Presenter` (cambia su tamaño): shaders FSR 1 / CAS precompilados.
- `cvar::SetFlagByNameOrDefer`: los cvars del plugin de la GPU (efectos, resolución interna) aún no existen al leer `display.cfg`; el valor espera a su registro, antes de que la GPU se configure con él.
- Línea de órdenes: una opción repetida se queda con el último valor. Antes CLI11 fallaba y se perdían todas las opciones siguientes (las copias de prueba pasaban `--window_width` dos veces y arrancaban a pantalla completa).
- `test_input_file`: `SET <cvar> <valor>` cambia un cvar durante la prueba.

No se ofrece: SMAA (necesita código y texturas de fuera del SDK), FSR 2/3 (necesitan vectores de movimiento y profundidad reales que el juego no da; la ruta del SDK es experimental), resoluciones internas menores que la nativa (la escala es entera) ni cambiar la resolución interna sin reiniciar (habría que rehacer todo el contexto de la GPU).

Probado en Windows con Vulkan (copia oculta, `deck-work/scripts/fx_probe.ps1`): FSR/CAS/bilineal y FXAA en caliente, VSync (modo de presentación 1 → 0 → 1), páginas en español e inglés, Atrás, Confirmar (`display.cfg` con `vsync false` y `swap_post_effect fxaa`) y su carga al arrancar. Con D3D12 (`out/lowend-20261201`, copia oculta): las mismas páginas sin errores en el log; en el título, nitidez media 5,1 con bilineal, 7,0 con FSR 1.0 y 4,8 con FXAA, cambiados al momento. Linux (WSL1 + lavapipe): `SET` de FSR, FXAA y VSync aceptados y VSync rehace la swapchain (modo 1 → 0 → 1); `display.cfg` se carga al arrancar (VSync desde la primera swapchain, FXAA/FSR sin rechazos). En WSL el juego va 4–5 veces más lento y la navegación por tiempos no llega al menú: las páginas en Linux están por ver en la Deck (el código del menú es el mismo que en Windows).

Paquete: `out/RB1-SteamOS-20261205/RB1-SteamOS.zip` (el de `out/RB1-SteamOS.zip`, del 3 de diciembre, se deja tal cual).

## Partida igualada (5 diciembre 2026, tarde)

- **Arbitraje** (`xgi_app.cpp`, `RegisterArbitration`, `p75_registrants.py`): el juego lee `wNumRegistrants` de `XSESSION_REGISTRATION_RESULTS` con `lwz` (palabra entera, en `sub_824A9580`); se escribía como `uint16`, así que leía unos 131 000 inscritos. El anfitrión recorría memoria de más hasta leer la dirección 0 sin fin y el invitado, al no encontrarse los miembros entre los inscritos, sacaba al anfitrión de la sesión 5 s después. Ahora se escribe como `uint32`.
- **Diagnóstico** (`p74_faultlog.py`, `mmio_handler.cpp` y `xmemory.cpp`): los 4 primeros fallos de memoria del invitado que nadie maneja anotan el código y la pila del anfitrión (`rb1.exe+0x…`, se buscan con `llvm-nm -n rb1.exe`). El mensaje «Unhandled guest access violation» sale los 16 primeros y luego uno de cada 65 536, para que una avalancha no rote los logs.
- Probado con dos copias ocultas y el backend local: emparejamiento, registro de arbitraje, `XSessionStart`, combate de 3 minutos, `XSessionWriteStats` de cada jugador (vista 5 «Puntos de batalla» 48/47, vista 6 = 2), `XSessionEnd`, vuelta al menú de Partida igualada. En Marcadores > Partida igualada salen los dos con su bandera y la clasificación «H». Cada copia sube sólo sus valores.
- Menú «Batalla en línea»: Partida igualada, Partida de jugador, Torneo mundial, Steam Party, Marcadores, Récord batalla.
- **Torneo mundial** probado con dos copias ocultas (`online_test.ps1 -Sub 'DOWN 150;WAIT 2500;DOWN 150;WAIT 2500;A 150;WAIT 5000'`; mismo submenú que Partida de jugador): sesión de 4 plazas (flags `0x2F`, búsqueda `0x800A=1`), la partida rápida la encuentra, con dos jugadores va directa a la final, combate de 3 minutos, pantalla «Campeón», `XSessionEnd` a la vez en las dos y otra ronda (`XSessionStart`) juntas. Sin errores y sin estadísticas que escribir. Con 3 o 4 jugadores, sin probar. `deck-work/scripts/board_test.ps1` abre los marcadores en una copia oculta con los `board_*.txt` de una prueba.
- Entra también lo hecho a las 03:13–03:17 del 5 de diciembre (copia en `deck-work/bak70/*.p73`): la petición XGI fallida deja un error Win32 en el *overlapped* (con un HRESULT el juego esperaba para siempre si Steam fallaba), registro de las respuestas de Steam, cvar `online_steam_self_test` (desactivado) y la línea «VdSwap: the title presents».
- **Versión habitual actualizada con autorización del usuario** (5 de diciembre, 17:20): los cuatro binarios de `out/lowend-20261201` (D3D12, recompilada con `ninja rb1`; arrancada oculta hasta el menú principal sin errores) en `out/portable-release-rex010-proc`; `rb1.toml`, partida y `steam_api64.dll` sin cambios. Copia anterior verificada (cuatro binarios, `rb1.toml`, `steam_api64.dll`) en `out/backup-habitual-20261205b`; para volver, copiarlos con el juego cerrado.
- **Paquete de SteamOS**: `out/RB1-SteamOS-20261205b/RB1-SteamOS.zip` (el de `out/RB1-SteamOS-20261205`, de la mañana, se deja tal cual). Build de Linux con `lb.sh rb1` y `cpl.sh`; en WSL1 con lavapipe arranca y llega al vídeo de introducción sin errores. `LEEME-STEAMOS.txt` con la novedad (copia anterior en `deck-work/LEEME-STEAMOS.txt.bak75`). La partida del paquete no cambió (copia en `deck-work/userdata-steamos-20261205b`). Su LEEME aún dice «Torneo mundial, sin probar»; la carpeta `out/RB1-SteamOS` ya lleva el texto nuevo para el próximo paquete.

## Steam de verdad y modos del monitor (5 diciembre 2026, noche)

- **Steam no contestaba nunca** (`p76_steam_dispatch.py`, `online.cpp`): `SteamAPI_ManualDispatch_Init` iba antes de `SteamAPI_InitFlat`, y `steam_api.h` pide llamarla después. Así Steam no entregaba ningún callback («0 callbacks and 0 answers received» en los logs del usuario desde el 3 de diciembre): crear sala, buscar, marcadores, todo esperaba 20–30 s y fallaba («Espera.» en Crear partida). Comprobado con `deck-work/steam_probe` (crea una sala privada de 1 y la deja): antes, 0 callbacks; después, sala creada al momento. En el juego (copia oculta con la cuenta del usuario): Crear partida llega a «Esperando al adversario...» y Partida rápida recibe la lista de salas (0). Unirse entre dos cuentas de Steam, sin probar.
- **Modo de pantalla** (`p77_display_modes.py`, `src/display_options.cpp`): cada modo del monitor con su frecuencia («1680x1050 60 Hz»), de mayor a menor; se quitó la fila «Frecuencia». Los modos se anotan una vez en el log («Display options: N modes of the monitor»). En el monitor del usuario, 38 modos de 1920x1080 a 640x480. La «Resolución interna» sigue siendo 1280x720 por una escala entera (1280x720, 2560x1440, 3840x2160 con un monitor de 1080p): el SDK no admite escalas fraccionarias.
- Compiladas `out/lowend-20261201` (D3D12) y Linux (`out/RB1-SteamOS`, con el LEEME al día); las dos arrancan sin errores. Instaladas con el visto bueno del usuario: versión habitual (copia anterior en `out/backup-habitual-20261205c`) y paquete `out/RB1-SteamOS-20261205c/RB1-SteamOS.zip` (los anteriores se dejan tal cual).
- Límite de FPS pedido por el usuario: el usuario eligió saltar el dibujado (sección siguiente).

## Límite de FPS (6 diciembre 2026, madrugada)

- **Salto de fotogramas** (`deck-work/scripts/p78_frame_skip.py`, copias en `deck-work/bak78`): cvar `draw_fps_limit` del SDK (0 = todos; recarga en caliente). En `command_processor.cpp` (común a D3D12 y Vulkan), cada `XE_SWAP` decide si el fotograma siguiente se muestra, con un crédito `límite / ritmo del juego` (ritmo medido entre swaps, suavizado y redondeado a 60/30/20...). Un fotograma saltado conserva las escrituras de registros y memoria de su lista de comandos, no hace sus dibujos (salvo memexport) ni las copias de sus resolves, pero sí los borrados de los resolves (`Resolve(..., clear_only)`), para que el siguiente empiece igual; sus consultas de oclusión dan el resultado falso «visible»; termina con `IssueSkippedSwap` (cierra el fotograma sin presentar). Los vblank del juego los marca un temporizador del anfitrión, así que la velocidad no cambia. Seguridad: un resolve de un fotograma saltado a un destino no usado en los últimos 300 fotogramas (quizá algo que se dibuja una sola vez) detiene el salto durante 60 fotogramas. En el log: «Frame skipping: showing N of the M frames per second of the game» y «new resolve destination ... in a skipped frame».
- **Opción del menú** (`p79_fps_option.py`, `src/display_options.cpp`, copia en `deck-work/display_options.cpp.bak79`): Opciones > Pantalla > «Límite de FPS», de 15 a 60 de 5 en 5 (60 = sin límite), tras VSync; se aplica al momento y se guarda con las demás en `userdata/display.cfg`.
- **Pruebas** (copias ocultas, `deck-work/scripts/fsk_fight.ps1`: entra en un combate de la historia, Raditz contra Krilin, y pasa por 30, 60, 20 y 30): el juego mantiene 60 fotogramas por segundo («showing 20 of the 60»); en las capturas no falta nada (HUD, aura, rayos de luz, polvo, sombras, contador de golpes). GPU (RTX 5060, nvidia-smi): Vulkan a 1x 16 % / 21,1 W con 60, 12 % / 19,9 W con 30, 8 % / 18,3 W con 20; D3D12 a 3x 33 % / 51,6 W con 60, 21-23 % / 31-37 W con 30, 14 % / 25,6 W con 20. Los destinos nuevos aparecen en los cambios de escena (título, combate): el salto se detiene un segundo como se esperaba. La fila del menú, probada (60 → 50, al momento). Sin probar en la Deck ni con menús largos o el modo historia completo.
- `deck-work/scripts/fx_probe.ps1` acepta `WAITLOG <texto>` (espera a que el log lo contenga): la navegación espera al vídeo (`WAITLOG WMV fallback`) y no se desincroniza si el arranque tarda más. No lanzar dos copias ocultas a la vez: las capturas fallan.
- **Trampa al compilar**: `out/vulkan-win` y `out/lowend-20261201` enlazan las DLL del SDK en la misma carpeta (`thirdparty/rexglue-sdk-build/out/win-amd64`). Si la de una configuración es más nueva que los objetos de la otra, ninja no la vuelve a enlazar y copia la equivocada (Vulkan falló con símbolos `rex::ui::vulkan::*` sin definir y su carpeta recibió el `librexruntime.dll` de D3D12). Al cambiar de una a otra, borrar antes `out/win-amd64/librexruntime.dll(.a)` (y `librexgpu-xenos.dll(.a)` si no cambia el código de la GPU) para que se enlacen de nuevo.
- Compiladas `out/vulkan-win`, `out/lowend-20261201` (D3D12) y Linux (`out/RB1-SteamOS`, LEEME con la novedad). Instaladas con el visto bueno del usuario: versión habitual (copia anterior en `out/backup-habitual-20261206`) y paquete `out/RB1-SteamOS-20261206/RB1-SteamOS.zip` (los anteriores se dejan tal cual).

## Ritmo fijo, «Modo de pantalla» y más de 60 Hz (6 diciembre 2026, madrugada)

- **Ritmo fijo con el límite** (`deck-work/scripts/p80_frame_skip_steady.py`, copias en `deck-work/bak80`): el usuario veía que a 30 volvía a 60 a ratos. Era la seguridad de 60 fotogramas tras un destino de resolve nuevo en un fotograma saltado. Quitada: ahora sólo se anota en el log. El log anota también el ritmo del juego cuando cambia («Frame skipping: the game draws N frames per second», como mucho cada 2 s). Riesgo aceptado: algo que se dibuje una sola vez en un fotograma saltado (una captura de la pantalla para un efecto) podría verse desfasado un instante.
- **«Modo de pantalla»** (`p81_output_modes.py`, copia en `deck-work/display_options.cpp.bak81`): el usuario no quiere resoluciones ni frecuencias en la salida, sino en «Resolución interna». Vuelve a ser Ventana / Pantalla completa (sin bordes, a la resolución del escritorio). `fullscreen_mode` ya no se guarda y el de un `display.cfg` antiguo se ignora (la línea de órdenes aún lo admite). Probado oculto en Vulkan: dos opciones y el texto nuevo.
- **Más de 60 Hz**: con `--video_mode_refresh_rate=120` (copia oculta sin tocar nada, `rb1_119` frente a `rb1_114` a 60) el juego dibuja 85-92 fotogramas por segundo, pero corre más deprisa. El vídeo de introducción dura lo mismo (acaba a +95 s; va por reloj), pero la pantalla de título pasa a la demo a los ~40 s en vez de ~70 s: a +180 s a 120 Hz ya se ve el título otra vez y a +201 s el vídeo, mientras que a 60 Hz a +177 s aún salía «Cargando...». La lógica cuenta fotogramas o vblank: subir la frecuencia acelera el juego. Por eso el límite no pasa de 60 y un modo de 75 Hz no daba más FPS (la frecuencia del invitado sigue en 60). Para más fluidez sin acelerarlo: generación de fotogramas del controlador (NVIDIA Smooth Motion, AMD Fluid Motion Frames) o un programa externo.
- **Resolución interna**: sólo múltiplos enteros de 1280x720. `draw_resolution_scale_x/y` son enteras y se usan en unos 207 sitios de 27 archivos más los traductores de shaders (EDRAM, resolves, caché de texturas). Las escalas fraccionarias (1,5 = 1920x1080; 0,75 = 960x540) serían un proyecto grande y arriesgado; pendiente de que el usuario decida.
- Compiladas `out/vulkan-win`, `out/lowend-20261201` (D3D12) y Linux (`out/RB1-SteamOS`, con el LEEME al día; copia del anterior en `deck-work/LEEME-STEAMOS.txt.bak81`). Combate oculto con D3D12 (`fsk_fight.ps1 -Tag l81`, log `rb1_020`): el juego a 60, el límite cambia al momento (30, sin límite, 20, 30) y no vuelve a 60 por su cuenta; sin errores. Sin instalar en la versión habitual ni empaquetar: falta el visto bueno del usuario.

## Pendiente

- Comprobar en la Deck «Batalla online» (sockets) y los marcadores con Steam.
- Franjas semitransparentes arriba y abajo con `picture_height=800`, sobre todo en combate.
- Tirones visuales en algunos arranques (otros arranques van fluidos).
- Optimizar para equipos muy modestos: hoy la Deck necesita unos 7 W para ir estable.
- Opciones de pantalla: probarlas en la Deck.

- Resultado de la segunda versión en la Deck (líneas «Frame pacing» del log y `logs/deck.csv` con `rb1-medir.sh`).
- Probar `achievement_toast_on_demand=true` en la Deck (RADV) por si mejora aún más el ritmo.
- Botones estilo SteamOS (los prepara el usuario).
- `ed.wmv`, `sh_in.wmv` y `sh_out.wmv`: el reemplazo de vídeo sólo conoce `op.wmv`.
