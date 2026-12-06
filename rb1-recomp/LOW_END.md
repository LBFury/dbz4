# Hardware modesto: estado real y opciones disponibles

El objetivo de 30–60 FPS en equipos modestos **aún no está validado**. Las pruebas actuales son de un Ryzen 5 3600 con RTX 5060. No hay todavía presets LOW/ORIGINAL/HIGH ni `low_end_mode`; añadir esos nombres a TOML no implementa sus efectos.

## Configuración que sí existe

F4 expone las cvars del runtime. El archivo `rb1.toml`, junto al ejecutable, usa claves planas, no las secciones del ejemplo conceptual del plan. Editarlo con el juego cerrado evita que se sobrescriban ajustes al salir.

| Opción | Comportamiento y límites actuales |
| --- | --- |
| `resolution_scale` | Escala entera de ambos ejes; 1 es la resolución invitada y 2 duplica ancho y alto. Requiere reiniciar. No admite todavía 50/67/75/125/150 %. La escala elegida por el usuario no se cambia durante las optimizaciones. |
| `vsync` | `true` sincroniza mediante DXGI; `false` permite presentación inmediata. Cambiable en F4. |
| `frame_limit` | Límite de presentación host, rango 30–240, por defecto 60. Actualmente se aplica sólo con `vsync=false` para evitar la doble espera que causaba ralentización al recuperar foco. No existe aún un valor de ilimitado documentado ni se ha validado desacoplar 30 Hz de presentación y 60 Hz de simulación en todas las escenas. |
| `d3d12_pipeline_creation_threads` | -1 automático: un worker hasta 4 hilos lógicos; de 2 a 4 workers en CPUs mayores. Un valor explícito prevalece. Requiere reiniciar. Afecta compilación de pipelines, no reduce por sí mismo el coste estable de dibujar personajes. |
| `native_2x_msaa` | Mantener la detección automática del backend. Ponerlo en `false` **no desactiva el MSAA del juego**: puede forzar su emulación con 4 muestras y encarecer el render. |
| `direct_host_resolve` | Experimental, desactivado por defecto. No habilitarlo como supuesto «modo rápido»: la ruta actual no evita todo el volcado EDRAM. |
| `perf_log_csv` | Ruta de captura, por ejemplo `"logs/selector.csv"`. Vacía desactiva la escritura. F3 o CSV activan contadores/timestamps; cerrarlos elimina ese coste en juego normal. |

El backend de esta compilación es **D3D12**, aunque el plan proponga Vulkan como futuro backend principal. Copiar DLL de DXVK/OpenGL/DX11 no transforma el renderizador Xenos en un backend diferente. No se han aplicado cambios al driver ni ajustes del sistema.

Las cachés de shaders/pipelines se almacenan en `userdata/cache`. Conservarlas evita trabajo de traducción en reinicios calientes, aunque aún hay creación de objetos de pipeline al arrancar. No se promete ausencia total de compilación durante escenas nuevas.

## Qué falta antes de recomendar un equipo mínimo

- Reducir el sondeo activo del hilo invitado respetando sus señales, timeouts y dependencias.
- Separar CPU ocupada, esperas y GPU; medir selector, combate e historia con repeticiones.
- Evaluar ThinLTO y O2/O3 con los mismos recursos y parámetros; la variante ThinLTO sigue experimental.
- Probar escala fraccionaria sin romper resolves, EDRAM, HUD y vídeo antes de exponer opciones inferiores a 1x.
- Diseñar los presets después de las optimizaciones, con controles reales y regresión visual, no flags sin implementación.
- Validar equipos modestos reales. Una mejora en la RTX 5060 no es una prueba en una iGPU ni en Steam Deck/Proton.

Ver `PERFORMANCE.md` para evidencias, riesgos y protocolo. `tools/summarize_perf.ps1` calcula los percentiles/lows de un CSV cerrado sin descartar tirones.

## Actualización — 1 diciembre 2026

La candidata `out/lowend-20261201` mantiene 60 FPS con el proceso limitado a 2 núcleos/4 hilos, donde la referencia quedaba en 30 (selector, 2x). Sigue sin validarse en un equipo modesto real.

Configuración recomendada para probar en un equipo modesto: `resolution_scale = 1` y `vsync = true`, dejando lo demás por defecto. A 1x la GPU baja de ~3,7 a ~2,6 ms en la RTX 5060.

| Opción nueva o cambiada | Valor | Para qué |
| --- | --- | --- |
| `execute_unclipped_draw_vs_on_cpu` | `true` | Evita mover EDRAM que no participa en las limpiezas. |
| `skip_overwritten_edram_transfers` | `true` | Omite copias de contenido que se va a sobrescribir. Si algo se ve mal, desactivarla en F4 es la primera comprobación. |
| `d3d12_max_frame_latency` | `2` | Evita que la cola de presentación frene el render. `0` = comportamiento anterior. |

Steam Deck: usar la versión nativa (`STEAMOS.md`), no Proton. Con Proton el límite era la CPU y la sincronización bajo Wine, no la GPU.
