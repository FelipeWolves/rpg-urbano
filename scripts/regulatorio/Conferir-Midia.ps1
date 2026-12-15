#requires -Version 7.3
param([switch]$Gravar)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=(Get-Item "$PSScriptRoot/../..").FullName
$ue='experiments/unreal/RpgEngineProbe'
$content="$ue/Content"
$present="$content/Presentation"
$src="$root/$ue/Source/RpgEngineProbe"
$credits=Get-Content "$src/ProbeCredits.cpp" -Raw
$issues=[Collections.Generic.List[string]]::new()
$inventory=@{}
function Inspect-File($relative){
    $path="$root/$relative"
    if(!(Test-Path -LiteralPath $path -PathType Leaf)){$issues.Add("Ausente $relative");return ''}
    if(!$inventory.ContainsKey($relative)){
        $inventory[$relative]=(Get-FileHash -LiteralPath $path).Hash
    }
    return $inventory[$relative]
}
function Check-Copies($names){
    $values=@(foreach($name in $names){Inspect-File $name})
    if(@($values|Sort-Object -Unique).Count -ne 1){$issues.Add("Cópias divergentes $($names[0])")}
}
foreach($folder in 'assets','entregas','data',$content){
    Get-ChildItem -LiteralPath "$root/$folder" -Recurse -File -Force|ForEach-Object {
        $rel=[IO.Path]::GetRelativePath($root,$_.FullName).Replace('\','/')
        if($rel -like 'entregas/11-distribuicao-servicos-e-direitos/privado/*'){return}
        if($_.Extension -in '.ogg','.wav','.opus','.flac','.mp3','.aac','.m4a','.wma','.mp4','.webm','.mov','.avi','.mkv','.bik','.bk2'){
            [void](Inspect-File $rel)
        }elseif($_.Extension -eq '.uasset' -and $rel -like "$content/*"){
            $data=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($_.FullName))
            if($data -match '\b(SoundWave|SoundCue|DialogueWave|MetaSoundSource)\x00'){[void](Inspect-File $rel)}
        }
    }
}
foreach($manifest in 'startup','story-previews'){
    $name="data/presentation/$manifest.json"
    Check-Copies @($name,"$present/$name")
    [void]$inventory.Remove($name)
    [void]$inventory.Remove("$present/$name")
}
$startup=Get-Content "$root/data/presentation/startup.json" -Raw|ConvertFrom-Json
foreach($role in 'IntroDesktop','IntroMobile'){
    $orientation=if($role -eq 'IntroDesktop'){'paisagem'}else{'retrato'}
    $leaf="sonhando-abertura-$orientation.mp4"
    $path="assets/runtime/video/$leaf"
    $match=@($startup.assets|Where-Object {$_.role -eq $role -and $_.path -ceq $path -and $_.status -eq 'Ready'})
    if($match.Count -ne 1 -or !$match[0].rights -or !$match[0].origin){$issues.Add("Revisar manifesto $role")}
    Check-Copies @("entregas/06-video-e-cinematics/recebidos/$leaf",$path,"$present/$path")
}
foreach($leaf in 'intro-desk.mp4','intro-mobile.mp4'){
    Check-Copies @("assets/sources/$leaf","assets/runtime/video/$leaf","$present/assets/runtime/video/$leaf")
}
$preview=Get-Content "$root/data/presentation/story-previews.json" -Raw|ConvertFrom-Json -AsHashtable
if($preview.chapters.Count -ne 1 -or $preview.chapters['ultimo-embarque-qa'] -cne '44lawFCu0PA' -or $preview.pilotPhases.Count){$issues.Add('Rever prévias externas')}
foreach($credit in '1skyland','543167','CC0 1.0','Sonhando'){
    if(!$credits.Contains($credit)){$issues.Add("Crédito ausente $credit")}
}
function Check-Import($asset,$source,$code){
    $rel="$content/$asset.uasset"
    $found=@($inventory.Keys|Where-Object {($_ -split '/')[-1] -ceq $source})
    if($found.Count -ne 1 -or !$inventory.ContainsKey($rel)){$issues.Add("Rever fonte ou importação $asset");return}
    $hash=(Get-FileHash -LiteralPath "$root/$($found[0])" -Algorithm MD5).Hash
    $metadata=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes("$root/$rel"))
    if(!$metadata.Contains($source) -or $metadata -notmatch $hash){$issues.Add("Importação divergente $asset")}
    if(!(Get-Content "$src/$code" -Raw).Contains("/Game/$asset.")){$issues.Add("Rever uso $asset")}
}
Check-Import 'Audio/Battle/spookloopable' 'spookloopable.ogg' 'ProbeMedia.cpp'
Check-Import 'Characters/Lobo/Jovem/S_BolaChute' '543167__1skyland__kicking-a-ball-against-a-wall-owi.wav' 'ProbeStoryShelf.cpp'
$ref=Import-Csv -LiteralPath "$PSScriptRoot/midia-referencia.csv"
foreach($row in $ref){
    $hits=@($inventory.Values|Where-Object {$_ -ceq $row.SHA256})
    if($hits.Count -ne [int]$row.Copias){$issues.Add("Quantidade ou versão divergente $($row.Nome)")}
}
$rows=@(foreach($key in $inventory.Keys|Sort-Object){
    $hash=$inventory[$key]
    $known=@($ref|Where-Object SHA256 -ceq $hash)
    if($known.Count -ne 1){$issues.Add("Revisar nova mídia $key")}
    [pscustomobject]@{Arquivo=$key;SHA256=$hash;Revisao=$(if($known.Count -eq 1){$known[0].Revisao}else{'Pendente'})}
})
if($Gravar){
    $out='build/regulatorio/REG-IA-07-'+(Get-Date -Format yyyyMMdd-HHmmss-fff)
    foreach($p in 'build','build/regulatorio',$out){
        if((Test-Path "$root/$p") -and ((Get-Item "$root/$p" -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirecionamento recusado'}
    }
    git -C $root check-ignore -q -- "$out/midia.csv"
    if($LASTEXITCODE){throw 'Falta exclusão Git'}
    [void][IO.Directory]::CreateDirectory("$root/$out")
    $rows|Export-Csv -LiteralPath "$root/$out/midia.csv" -NoClobber
    if($issues.Count){$issues|Out-File "$root/$out/divergencias.txt" -NoClobber}
    $out
}
$issues|Select-Object -First 6
$pending=@($ref|Where-Object Revisao -ne 'CC0-543167').Count
"$($rows.Count) arquivos | $($issues.Count) divergências técnicas | $pending referências a revisar | prévia externa sujeita a revisão"
# A prévia externa ainda está pendente, independentemente da comparação local.
exit 2
