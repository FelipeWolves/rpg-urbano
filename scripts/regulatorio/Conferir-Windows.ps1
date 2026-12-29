#requires -Version 7.3
param(
    [string]$Versao='0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub',
    [string]$Unreal=(& "$PSScriptRoot/../unreal/Localizar.ps1")
)
$ErrorActionPreference='Stop'
if ($Versao -notmatch '^[0-9][a-z0-9._-]+$'){throw 'Versão inválida'}
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
$b="$root/build/versoes/LOBO-$Versao"
$engine="$Unreal/Engine"
$meta=Get-Content -Raw -LiteralPath "$b/build.json"|ConvertFrom-Json
$target='Windows\RpgEngineProbe\Binaries\Win64\RpgEngineProbe.exe'
$game="$b/$target"
$hash=(Get-FileHash -LiteralPath $game).Hash
if ($meta.Version -ne $Versao -or $hash -ne ($meta.Artifacts|Where-Object Path -eq $target).SHA256){throw 'EXE diferente do manifesto'}
$stage=(Get-Content -Raw -LiteralPath "$b/snapshot.json"|ConvertFrom-Json).Root
$rsp="$stage/experiments/unreal/RpgEngineProbe/Intermediate/Build/Win64/x64/RpgEngineProbe/$($meta.Configuration)/RpgEngineProbe.exe.rsp"
$line=Get-Content -LiteralPath $rsp | Where-Object {$_ -match 'websockets_static\.lib'}
$libraryVersion='Não localizada'
if($line){
    $library=Join-Path "$engine/Source" $line.Trim().Trim('"')
    $bytes=[io.file]::ReadAllBytes($library)
    $libraryVersion=[regex]::Match([text.encoding]::ASCII.GetString($bytes),'\d+\.\d+\.\d+ unknown-build-hash').Value
    if(!$libraryVersion){$libraryVersion='Indeterminada'}
}
function Read-PdbInfo([string]$path) {
    # MSF 7.0 directory, PDB identity (stream 1), DBI module records (stream 3).
    $stream=[IO.File]::OpenRead($path)
    try {
        function Read-At([long]$offset,[int]$size) {
            if($offset -lt 0 -or $size -lt 0 -or $size -gt 64MB -or ($offset+$size) -gt $stream.Length){throw 'Intervalo inválido no PDB'}
            $stream.Position=$offset
            $bytes=[byte[]]::new($size)
            $stream.ReadExactly($bytes,0,$size)
            return ,$bytes
        }
        $h=Read-At 0 56
        if(![Text.Encoding]::ASCII.GetString($h).StartsWith('Microsoft C/C++ MSF 7.00')){throw 'Esperado MSF 7.0'}
        $bs=[bitconverter]::ToUInt32($h,32)
        $dirSize=[bitconverter]::ToUInt32($h,44)
        if($bs -notin 512,1024,2048,4096,8192 -or $dirSize -gt ($bs*$bs/4)){throw 'Diretório MSF não suportado'}
        function Read-Pages($map,$pos,$size) {
            if ($size -gt 64MB){throw 'Fluxo de metadados grande demais'}
            $result=[byte[]]::new($size)
            for($i=0;$i -lt $size;$i+=$bs){
                $page=[bitconverter]::ToUInt32($map,$pos)
                $data=Read-At ([long]$page*$bs) ([math]::Min([int]$bs,([int]$size-$i)))
                $data.CopyTo($result,[int]$i)
                $pos+=4
            }
            return ,$result
        }
        $map=Read-At ([long][bitconverter]::ToUInt32($h,52)*$bs) $bs
        $dir=Read-Pages $map 0 $dirSize
        $pos=4+4*[bitconverter]::ToUInt32($dir,0)
        for($idx=0;$idx -lt 4;$idx++){
            $length=[bitconverter]::ToInt32($dir,4+4*$idx)
            if($length -lt 0){continue}
            if($idx -eq 1){$info=Read-Pages $dir $pos $length}
            if($idx -eq 3){$dbi=Read-Pages $dir $pos $length}
            $pos+=4*[int][math]::Ceiling($length/$bs)
        }
        $limit=64+[bitconverter]::ToInt32($dbi,24)
        if($limit -gt $dbi.Length -or $limit -le 64){throw 'DBI inválido'}
        $items=@(for($pos=64;$pos -lt $limit;){
            $start=$pos+64
            $end=[array]::IndexOf($dbi,[byte]0,$start)
            $next=[array]::IndexOf($dbi,[byte]0,($end+1))
            if($end -lt $start -or $next -le $end -or $next -ge $limit){throw 'Registro DBI incompleto'}
            [pscustomobject]@{
                Module=[Text.Encoding]::UTF8.GetString($dbi,$start,($end-$start))
                Object=[Text.Encoding]::UTF8.GetString($dbi,($end+1),($next-$end-1))
            }
            $pos=($next+4) -band (-4)
        })
        if($pos -ne $limit){throw 'Fim de DBI inválido'}
        [pscustomobject]@{Guid=[guid]::new([byte[]]$info[12..27]);Age=[bitconverter]::ToUInt32($info,8);Modules=$items}
    } finally {$stream.Dispose()}
}

$exe=[IO.File]::OpenRead($game)
try{
    $pe=[System.Reflection.PortableExecutable.PEReader]::new($exe)
    try{
        $entry=@($pe.ReadDebugDirectory()|Where-Object Type -eq CodeView)
        if ($entry.Count -ne 1){throw 'Registro CodeView ausente ou ambíguo'}
        $cv=$pe.ReadCodeViewDebugDirectoryData($entry[0])
    }finally{$pe.Dispose()}
}finally{$exe.Dispose()}
$pdb=Read-PdbInfo ([IO.Path]::ChangeExtension($game,'pdb'))
if($cv.Guid -ne $pdb.Guid -or $cv.Age -ne $pdb.Age){throw 'Símbolos de outra compilação'}
$objects=@($pdb.Modules | ForEach-Object {
    [pscustomobject]@{Modulo=[io.path]::GetFileName($_.Module);Objeto=[io.path]::GetFileName($_.Object)}
})
$ws=@($pdb.Modules|Where-Object {"$($_.Module) $($_.Object)" -match 'websocket|(?:^|[/\\])lws_'})
$cef=@(Get-Item "$b/Windows/Engine/Binaries/ThirdParty/CEF3/Win64/*/libcef.dll")
if($cef.Count -ne 1){throw 'Pacote CEF ausente ou ambíguo'}
$cef=$cef[0]
$comparison=foreach($name in 'libcef.dll','resources.pak'){
    $installed="$engine/Binaries/ThirdParty/CEF3/Win64/$($cef.Directory.Name)/$name"
    $packaged=Join-Path $cef.DirectoryName $name
    $one=(Get-FileHash -LiteralPath $installed).Hash
    $two=(Get-FileHash -LiteralPath $packaged).Hash
    [pscustomobject]@{Nome=$name;Instalado=$one;Pacote=$two;Identico=$one -eq $two}
}
$out="$root/build/regulatorio/REG-IA-02A-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
New-Item -ItemType Directory -Path $out | Out-Null
$objects|Export-Csv "$out/modulos-pdb.csv" -Encoding utf8BOM
$comparison|Export-Csv "$out/cef.csv" -Encoding utf8BOM
$result=@(
    "$Versao | $($meta.Configuration) | $($meta.Engine)"
    "EXE SHA256 $hash"
    "CodeView e PDB coincidem: $($cv.Guid) / $($cv.Age)"
    "Registros DBI: $($objects.Count)"
    "Entrada websockets_static.lib no linker: $([bool]$line)"
    "Indicador de versão na biblioteca instalada: $libraryVersion"
    "Correspondências WebSockets por nome de módulo ou objeto DBI: $($ws.Count)"
    "Objetos libcef_dll_wrapper.lib: $(@($objects|Where-Object Objeto -eq 'libcef_dll_wrapper.lib').Count)"
    "CEF $($cef.VersionInfo.ProductVersion)"
    $comparison|ForEach-Object {"$($_.Nome) idêntico ao instalado: $($_.Identico)"}
    'O resultado não atesta ausência de código, configuração do FFmpeg ou autorização comercial.'
)
$result|Set-Content "$out/resumo.txt" -Encoding utf8BOM
$result
$out
