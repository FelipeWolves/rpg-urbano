#requires -Version 7.3
param(
    [string]$Versao='0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub',
    [string]$Aapt2='D:/AndroidSDK/build-tools/36.0.0/aapt2.exe'
)
$ErrorActionPreference='Stop'
if ($Versao -notmatch '^[0-9][a-z0-9._-]+$'){throw 'Versão inválida'}
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
$b="$root/build/versoes/LOBO-$Versao"
$meta=Get-Content -Raw -LiteralPath "$b/build.json"|ConvertFrom-Json
$rec=@($meta.Artifacts|Where-Object Path -match '\.apk$')
if ($rec.Count -ne 1){throw 'Esperado exatamente um APK no manifesto'}
$apk=Join-Path $b $rec[0].Path
$hash=(Get-FileHash -LiteralPath $apk -Algorithm SHA256).Hash
if ($hash -ne $rec[0].SHA256){throw 'APK divergente do build.json'}
function Read-ApkDump([string]$Kind){
    $extra=if ($Kind -eq 'xmltree'){@('--file','AndroidManifest.xml')}
    $lines=& $Aapt2 dump $Kind $apk @extra
    if ($LASTEXITCODE -ne 0 -or !$lines){throw "Falha do aapt2 em $Kind"}
    $lines
}
$info=Read-ApkDump badging
if (!$info[0].Contains("versionName='$Versao'")){throw 'Versão divergente no pacote'}
$perms=@(Read-ApkDump permissions | Where-Object {$_ -match '^uses-permission'})
$tree=Read-ApkDump xmltree
$evidence=@($tree|Select-String -CaseSensitive 'PlayGamesInitProvider|InitializationProvider|Initializer"|SignInHubActivity|RevocationBoundService|GamesResolutionActivity|GoogleApiActivity|AdActivity|games.APP_ID|bPackageDataInsideApk|bVerifyOBBOnStartUp|allowBackup|dataExtractionRules|fullBackupContent' -Context 0,3 | ForEach-Object {
    $_.Line.Trim()
    foreach($line in $_.Context.PostContext){
        if ($line -match '^\s*E:'){break}
        if ($line -match 'android:(value|exported|initOrder)'){$line.Trim()}
    }
})
$resources=@(Read-ApkDump resources | Select-String 'string/app_id\b' -Context 0,1 | ForEach-Object {
    $_.Line.Trim()
    $_.Context.PostContext[0].Trim()
})
$zip=[IO.Compression.ZipFile]::OpenRead($apk)
try {
    $dex=@(foreach($entry in $zip.Entries|Where-Object FullName -match '^classes\d*\.dex$'){
        $stream=$entry.Open()
        $buf=[IO.MemoryStream]::new()
        try {
            $stream.CopyTo($buf)
            $s=[Text.Encoding]::ASCII.GetString($buf.ToArray())
            [ordered]@{
                DEX=$entry.FullName
                Referencias=@('Lcom/google/android/gms/games/provider/PlayGamesInitProvider;','AutomaticGamesAuthenticator','Lcom/epicgames/unreal/GooglePlayLicensing;','Lcom/android/billingclient/api/BillingClient;'|Where-Object {$s.Contains($_)})
            }
        } finally {$buf.Dispose();$stream.Dispose()}
    })
    if (!$dex.Count){throw 'DEX não localizado'}
} finally {$zip.Dispose()}
$out="$root/build/regulatorio/REG-IA-02B-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
New-Item -ItemType Directory -Path $out|Out-Null
[ordered]@{
    Escopo='Estático. Referências não comprovam execução, login ou tráfego.'
    SHA256=$hash
    Pacote=@($info -match '^(package:|minSdkVersion:|targetSdkVersion:|application-debuggable)')
    Permissoes=$perms
    Manifesto=$evidence
    AppId=$resources
    DEX=$dex
}|ConvertTo-Json -Depth 6|Set-Content -Encoding utf8 "$out/android.json"
Write-Output "$out/android.json"
