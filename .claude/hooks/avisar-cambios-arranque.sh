#!/usr/bin/env bash
# Hook informativo para sesiones de Claude Code ejecutadas en WSL.
python3 -c '
import json
import os
import sys

try:
    event = json.load(sys.stdin)
    path = event.get("tool_input", {}).get("file_path", "")
    root = os.path.realpath(event.get("cwd") or os.environ.get("CLAUDE_PROJECT_DIR", "."))
    path = os.path.realpath(os.path.join(root, path))
    relative = os.path.relpath(path, root).replace(os.sep, "/")
    if relative.startswith("src/boot/") or relative in ("linker.ld", "Makefile"):
        print(json.dumps({"hookSpecificOutput": {
            "hookEventName": "PostToolUse",
            "additionalContext": "Se ha modificado un archivo sensible del arranque o la compilación. Comprueba la coherencia de direcciones, sectores cargados y punto de entrada; verifica los cambios cuando sea posible."
        }}))
except (ValueError, TypeError, OSError):
    pass
'
