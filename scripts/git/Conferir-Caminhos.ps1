#requires -Version 5.1
[CmdletBinding()]
param([switch]$Indice,[switch]$EntregasLocais,[string]$Destino)
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
if(!$Destino){$Destino=$root}
$prefix=[IO.Path]::GetFullPath($Destino).TrimEnd('\','/') + '/'
$limit=150
$absolute=240
$issues=[Collections.Generic.List[string]]::new()
$paths=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
$windows=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$proc=[Diagnostics.Process]::new()
$proc.StartInfo.FileName='git'
$proc.StartInfo.WorkingDirectory=$root
$proc.StartInfo.Arguments='-c core.longpaths=true ls-files --cached -z'
if(!$Indice){$proc.StartInfo.Arguments+=' --others --exclude-standard'}
$proc.StartInfo.UseShellExecute=$false
$proc.StartInfo.RedirectStandardOutput=$true
$proc.StartInfo.StandardOutputEncoding=[Text.UTF8Encoding]::new($false,$true)
try{
    [void]$proc.Start()
    $raw=$proc.StandardOutput.ReadToEnd()
    $proc.WaitForExit()
    if($proc.ExitCode -or !$raw){throw 'Falha ao consultar o indice Git.'}
}finally{$proc.Dispose()}
foreach($p in $raw.Split([char]0)){
    if($p){[void]$paths.Add($p)}
}
if($EntregasLocais){
    foreach($f in Get-ChildItem -LiteralPath "$root/entregas" -Recurse -File -Force){
        [void]$paths.Add($f.FullName.Substring($root.Length+1).Replace('\','/'))
    }
}
$max=0
foreach($p in $paths){
    $max=[Math]::Max($max,$p.Length)
    $reason=if($p.Length -gt $limit -or $prefix.Length+$p.Length -gt $absolute){'longo'}
    elseif($p -match '[<>:"\\|?*\x00-\x1f]|[. ](/|$)|(^|/)(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])([./]|$)'){'nome Windows invalido'}
    elseif(!$windows.Add($p)){'colisao no Windows'}
    if($reason){
        $display=$p -replace '[\x00-\x1f]','?'
        if($display -match '(^|/)privado/'){$display='[arquivo privado]'}
        $issues.Add("$reason | $($p.Length) rel. | $($prefix.Length+$p.Length) total | $display")
    }
}
"LOBO | $($paths.Count) caminhos | maior $max/$limit rel. e $($prefix.Length+$max)/$absolute total | $($issues.Count) problemas"
if($issues.Count){
    $issues|Select-Object -First 8
    throw 'Encurte nomes, confira os vinculos e repita a verificacao. Consulte scripts/README.md.'
}
