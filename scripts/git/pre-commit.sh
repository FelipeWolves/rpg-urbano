#!/bin/sh
# LOBO - Git for Windows. Check the index without calling PowerShell.
set -eo pipefail
root=$(git rev-parse --show-toplevel)
git -c core.longpaths=true ls-files --cached -z |
while IFS= read -r -d '' file; do
    if [ "${#file}" -gt 150 ] || [ $((${#root} + 1 + ${#file})) -gt 240 ]; then
        printf >&2 'LOBO: caminho longo (%s). Encurte antes do commit. Consulte scripts/README.md.\n' "$file"
        exit 1
    fi
done
