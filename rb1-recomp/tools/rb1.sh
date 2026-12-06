#!/bin/sh
# Lanzador de la version nativa de SteamOS. Se puede anadir a Steam directamente.
cd "$(dirname "$(readlink -f "$0")")" || exit 1
chmod +x ./rb1 2>/dev/null
mkdir -p logs
# Con X11 funciona igual en el modo juego y en el escritorio (XWayland).
unset SDL_VIDEODRIVER
export SDL_VIDEO_DRIVER=x11
# Sin la capa de captura de RenderDoc, que SteamOS trae y ralentiza Vulkan.
unset ENABLE_VULKAN_RENDERDOC_CAPTURE
exec ./rb1 "$@"
