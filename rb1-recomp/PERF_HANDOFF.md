# Estado vigente — 6 diciembre 2026

- **Repositorio de GitHub y v1.0.0 (6 de diciembre)**: la copia de trabajo del repositorio `LBFury/dbz4` (privado) es `G:/DB Raging Blast PC PORT Project/dbz4`: `rb1-recomp/` (fuentes, sin `generated/`, `out/` ni `assets/`, que es un junction a los datos de `rb1-recomp/assets`), `patches/rexglue-sdk.patch` (SDK limpio del p81 frente a `f5337cd`, sin el prototipo de resoluciones fraccionarias de la otra sesión) y `tools/` (toolchain de Linux con `RB1_TOOLS`). `dbz4/thirdparty/rexglue-sdk-build` es una copia del SDK con ese parche, independiente de la compartida. Novedades solo en `dbz4`: `rb1-launcher` (instalador desde la ISO con interfaz, dibujo por software porque el SDL del SDK no trae renderer; también comprueba y aplica actualizaciones), `src/update_check.cpp` (sin datos abre el instalador; con `version.json`, aviso de actualización; cvar `check_for_updates`) y `tools/make_release.py` (paquetes Windows .zip, Linux y SteamOS .tar.gz en `out/releases`). Antes de cada release, pasar a `dbz4` los cambios hechos en `rb1-recomp/` y regenerar el parche si cambia el SDK. `data/` (texturas de PS3/Deck y rótulos) va en el repositorio por decisión del usuario.
- **Candidata sin instalar (6 de diciembre, 02:10)**: `out/lowend-20261201` con el ritmo fijo del límite de FPS (ya no vuelve a 60 a ratos) y «Modo de pantalla» sólo Ventana / Pantalla completa (ver `STEAMOS.md`). La versión habitual sigue con la cuarta actualización; instalarla necesita un nuevo sí del usuario y copia previa.
- **Cuarta actualización de la versión habitual, 6 de diciembre hacia las 01:40, con autorización del usuario** («Sí, instálalo»: límite de FPS por salto de fotogramas, `draw_fps_limit`, fila «Límite de FPS» en Opciones > Pantalla; ver `STEAMOS.md`): los cuatro binarios de `out/lowend-20261201` (probada oculta en combate a 3x) en `out/portable-release-rex010-proc`; cambian `rb1.exe` y las dos DLL de la GPU, `librexruntime.dll` es igual; `rb1.toml`, partida y `steam_api64.dll` sin cambios. Copia anterior verificada en `out/backup-habitual-20261206` (cuatro binarios, `rb1.toml`, `steam_api64.dll`); para volver, copiarlos con el juego cerrado. Al compilar alternando `out/vulkan-win` y `out/lowend-20261201`, borrar antes `thirdparty/rexglue-sdk-build/out/win-amd64/librexruntime.dll(.a)`: comparten esa carpeta y ninja puede copiar la DLL de la otra configuración.
- **Tercera actualización de la versión habitual, 5 de diciembre hacia las 18:50, con autorización del usuario** («Sí, instálalos»: Steam que no contestaba y modos del monitor con frecuencia, ver `STEAMOS.md`): los cuatro binarios de `out/lowend-20261201` recompilada (`ninja rb1`; arranca oculta hasta el menú principal sin errores) en `out/portable-release-rex010-proc`; `rb1.toml`, partida y `steam_api64.dll` sin cambios. Copia anterior verificada en `out/backup-habitual-20261205c` (cuatro binarios, `rb1.toml`, `steam_api64.dll`); para volver, copiarlos con el juego cerrado.
- **Segunda actualización de la versión habitual, 5 de diciembre a las 17:20, con autorización del usuario** (arreglo de Partida igualada, ver `STEAMOS.md`): los cuatro binarios de `out/lowend-20261201` recompilada (`ninja rb1`; probada oculta hasta el menú principal) en `out/portable-release-rex010-proc`; `rb1.toml`, partida y `steam_api64.dll` sin cambios. Copia anterior verificada en `out/backup-habitual-20261205b` (cuatro binarios, `rb1.toml`, `steam_api64.dll`); para volver, copiarlos con el juego cerrado.
- **Versión habitual actualizada el 5 de diciembre con autorización del usuario** (para tener las opciones de Opciones > Pantalla, ver `STEAMOS.md`): los cuatro binarios de `out/lowend-20261201` (D3D12, compilados el 5 a las 02:56 con el arreglo de «Resolución interna» a 1280x720, idénticos byte a byte) en `out/portable-release-rex010-proc`; DLL de apoyo sin cambios (iguales). Trae también todo lo hecho desde el 1 de diciembre: botones PS3/X360/SteamOS (se copiaron `buttons/` y `textures/` de `out/vulkan-win`), Batalla online por Steam (`steam_api64.dll` copiado de `out/vulkan-win` después de que el usuario intentara entrar y viera el aviso de Steam; Steam muestra «Spacewar», AppID 480, mientras el juego está abierto; para quitarlo, borrar la DLL), Rich Presence de Discord (`discord_app_id`), país de los marcadores, validación de AFS. `rb1.toml`: se añadió `clear_memory_page_state = true` para conservar el dibujado de la referencia (el SDK pasó a `false`); `resolution_scale = 3` y la partida, sin cambios. Copia anterior verificada (cuatro binarios y `rb1.toml`) en `out/backup-habitual-20261205`; para volver, copiarlos con el juego cerrado y borrar `buttons/` y `textures/` si se quiere. No se ejecutó el juego desde la carpeta habitual (para no tocar la partida): la build es la probada en copia oculta.

# Estado anterior — 1 diciembre 2026

- Candidata: `out/lowend-20261201` (build limpia, con copia propia de userdata/TOML). **Promovida el 1 de diciembre con autorización del usuario**: `rb1.exe`, `librexruntime.dll`, `librexgpu-xenos.dll` y `rexgpu-xenos-rb1.dll` instalados en `out/portable-release-rex010-proc` (TOML y partida sin cambios). Versión anterior completa y verificada en `out/backup-habitual-20261201`; para volver, copiar esos cuatro archivos con el juego cerrado. `out/baseline-20260907` sigue siendo la referencia de medición. Detalle y tablas al final de `PERFORMANCE.md`.
- Cambios: transferencias EDRAM omitidas, espera híbrida invitada, swap chain esperable. Interruptores: `skip_overwritten_edram_transfers`, `execute_unclipped_draw_vs_on_cpu`, `d3d12_max_frame_latency`.
- Sustituye a la candidata PAUSE del 11 de septiembre (no promover aquella).
- Para compilar sin tocar la habitual: `cmake --build out/lowend-20261201 --target rb1`.
- El SDK (`thirdparty/rexglue-sdk-build`) tiene los cambios sin confirmar en git. Compilar el target `rb1` de la carpeta habitual los instalaría allí.
- Pendiente: GPU Intel/AMD real, modo historia, VSync desactivado, 75 Hz; después, reevaluar las queries separadas y ThinLTO ya sin el bloqueo de presentación.

---

# Estado de rendimiento — 2026-09-07, tarde

## Conservar

- Proyecto y herramientas en G:. No instalar en C:.
- Resolución 2x elegida por el usuario; no cambiarla para favorecer mediciones.
- WMV ya corregido según el usuario. No reabrir cambios de vídeo sin una regresión demostrada.
- La versión habitual `out/portable-release-rex010-proc` conserva la referencia, no las pruebas fallidas. `out/baseline-20260907` contiene copia de ejecutable/DLL/configuración/partida.

## Últimos resultados

Ver `PERFORMANCE.md`: selector Goku base 000 / Vegeta base 017; referencia 53,39 FPS, queries separadas 32,56 (retiradas), diagnóstico con query único 48,89. Prueba sin VSync y límite 60: 54,05 FPS, 1% low 27,75. Aún no hay mejora nueva aceptada ni prueba de hardware débil.

El envío lento se concentra en `ExecuteCommandLists`, no en la actualización de render targets (~0,24 ms). La cola directa es compartida por el renderer y la presentación. No confundir tiempo transcurrido del driver con CPU ocupada ni timestamp GPU con ocupación GPU exclusiva.

## Revisión rechazada y retirada

El usuario informó que todo el juego iba mucho más lento. Su captura del selector muestra ~33,29 ms de intervalo de comandos y ~16,12 ms de envío D3D12, con ~11,57 ms GPU. Último minuto del CSV: 33,73 FPS, 1% low 15,34. El minuto contiene variaciones de escena; no calcular un porcentaje A/B estricto. La regresión está confirmada por el usuario y no se le debe pedir que repita esta versión.

Se revirtieron los cuatro archivos del SDK: `include/rex/ui/{presenter.h,d3d12/d3d12_presenter.h}` y `src/ui/{presenter.cpp,d3d12/d3d12_presenter.cpp}`. Se eliminó `IsSurfacePresentationPacedFromUIThread` y se restauró la anterior política VSync/UI tick/hilo. Los módulos de `out/candidate-20260907` se restauraron desde `before-pacing-20260907`, verificados por SHA256. Los rechazados se conservan en `rejected-pacing-20260907`, no cargados. CSV conservado: `logs/pacing-vsync-off.csv`.

La prueba (PID 1000) se cerró normalmente a las 19:56:27. No hay una prueba nueva pendiente del usuario. No abrir otra automáticamente. La versión habitual nunca recibió este experimento.

## Continuación

1. Mantener retirada la política de presentación fallida; no reintroducirla en builds posteriores. La recompilación Release de `rexruntime rexgpu-xenos` tras revertir terminó con código 0. El analizador CSV pasa su prueba y no quedan referencias a la capacidad rechazada en los fuentes de UI.
2. Aislar el bloqueo interno de envío/presentación antes de otro cambio de planificador. No promover sólo porque suba FPS del invitado.
3. Conservar referencia hasta validar. Medir varias repeticiones y combate/historia/WMV antes de generalizar.
4. El analizador es `tools/summarize_perf.ps1`; su prueba `tools/tests/test_summarize_perf.ps1` pasa. CSV tiene apertura exclusiva; no puede leerse mientras sigue abierto.
5. Los builds del SDK escriben módulos centrales en `thirdparty/rexglue-sdk-build/out/win-amd64`. Compilar `--target rb1` también los instala en la versión habitual: no hacerlo inadvertidamente. Usar targets `rexruntime rexgpu-xenos` para probar por separado.

La captura automática falló con `SetIsBorderRequired` en este Windows; las escenas las confirma el usuario. ThinLTO sigue experimental, sin comparación completa. No se ha instalado Ghidra ni alterado el sondeo guest `sub_8250F920`.

## Candidata PAUSE — 2026-09-11

PresentMon 2.5.1 oficial está en `tools/portable/presentmon-2.5.1` (firma válida, SHA256 documentado en PERFORMANCE). La captura externa del selector de referencia, F3 cerrado, está en `out/baseline-20260907/logs/presentmon-selector-no-f3.csv`: 59,44 Present/s, pero con cambios de foco/modo de presentación; no es benchmark final.

`sub_8250F920` contenía 32 `db16cyc` omitidas por codegen. `config/rb1_codegen.toml` añade un hook en `0x8250F940`; `src/manual_functions.{h,cpp}` define `Rb1GuestPollPause` con ocho `_mm_pause` por cada una de las cuatro vueltas. Predicado, timeout y resultado guest intactos. Codegen: 1 archivo cambiado/188 iguales. Build Release correcto.

La candidata está abierta desde `out/candidate-pollpause-20260911`, último PID observado 33680 (no reutilizar sin verificar). La captura automática volvió a fallar con `SetIsBorderRequired`; se pidió confirmación manual de selector Goku/Vegeta y F3 cerrado. Aún no fue recibida en este punto. No promover ni retirar hasta medir. La versión habitual fue restaurada y sus cinco archivos clave verificaron hashes contra baseline.

## Steam Deck y SteamOS

**Vigente: versión nativa, ver `STEAMOS.md`** (`out/RB1-SteamOS.zip`). El paquete de Proton (`out/RB1-SteamDeck.zip`) queda como referencia: el usuario lo probó y tardaba 3-4 min en arrancar, con el selector y parte del combate a cámara lenta.

- `thirdparty/rexglue-sdk-build/out/win-amd64` vuelve a contener las DLL de D3D12 (1 dic, 21:03; compilan con todos los cambios de SteamOS). `out/bench-20261201` conserva las de Vulkan para Windows. Parche del SDK: `out/deck-work/sdk-changes-steamos.patch` más `out/deck-work/sdk-untracked`.
- `out/lowend-20261201` se recompiló después de promoverla: incluye la validación rápida de AFS y los contadores de fallos, que la habitual no tiene.
- `clear_memory_page_state` pasa a `false` por defecto en el SDK; la habitual sigue con `true`.
