#requires -Version 7.3
param([string]$Edificio='Biblioteca',[string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe')
$ErrorActionPreference='Stop'
if($Edificio -notmatch '^[\p{L}0-9_-]{1,40}$'){throw 'Nome inválido'}
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$src="$root/entregas/07-cenarios3d-personagens-animacoes/recebidos/Edificios/$Edificio"
if($Edificio -eq 'Biblioteca' -and !(Test-Path -LiteralPath $src)){$src=Join-Path (Split-Path $src) BIB}
$files=@(Get-ChildItem -LiteralPath $src -Recurse -File)
$fbx=@($files|Where-Object Extension -eq '.fbx')
if($fbx.Count -ne 1){throw 'Esperado um FBX por edifício'}
$dir=(New-Item -ItemType Directory "$root/build/qa-p2/edificios/$Edificio-$(Get-Date -Format yyyyMMdd-HHmmss-fff)").FullName
$dir
$inventory=foreach($item in $files){
    $relative=[IO.Path]::GetRelativePath($src,$item.FullName)
    $dest=Join-Path $dir $relative
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))|Out-Null
    Copy-Item -LiteralPath $item.FullName -Destination $dest
    $hash=(Get-FileHash -LiteralPath $item.FullName).Hash
    if((Get-FileHash -LiteralPath $dest).Hash -ne $hash){throw 'Cópia divergente'}
    [pscustomobject]@{Nome=$relative;Bytes=$item.Length;SHA256=$hash;Longo=([IO.Path]::GetRelativePath($root,$item.FullName).Length -gt 150)}
}
$inventory|Export-Csv "$dir/fontes.csv"
$line='-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'/edificios.py" -- "'+$dir+'"'
$p=Start-Process $Blender -ArgumentList $line -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$dir/blender.log" -RedirectStandardError "$dir/erro.log"
if($p.ExitCode -ne 0){throw "Falha no Blender em $dir"}
Get-Content "$dir/resumo.json" -Raw
