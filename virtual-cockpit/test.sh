#!/bin/sh
# Contrôle le script hors du jeu.
cd "$(dirname "$0")" && { echo 'local function SCRIPT(vise: any)'; sed 1d virtual_cockpit.luau; echo 'end'; cat test-script.luau; } > tout.luau && ../luau/bin/luau.exe tout.luau; r=$?; rm -f tout.luau; exit $r
