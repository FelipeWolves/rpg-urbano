#requires -Version 7.3
param([string]$Python='D:/Games_Steam/steamapps/common/Blender/5.3/python/bin/python.exe')
$ErrorActionPreference='Stop'
& $Python -B -X utf8 "$PSScriptRoot/movimento.py"
exit $LASTEXITCODE
