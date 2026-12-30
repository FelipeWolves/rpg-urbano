#requires -Version 7.3
# Read only. The UE 5.9 editor serializes custom expressions as ASCII inside these assets.
$ErrorActionPreference='Stop'
$art="$PSScriptRoot/../../experiments/unreal/RpgEngineProbe/Content/Hub/SceneArt"
$source=(Get-Content "$PSScriptRoot/materiais-praca.py" -Raw).ReplaceLineEndings()
$pool=(Get-Content "$PSScriptRoot/poca-praca.py" -Raw).ReplaceLineEndings()
foreach($name in 'M_HubPedraPraca','M_HubFountain_Water','M_HubPoca'){
    $text=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes("$art/$name.uasset")).ReplaceLineEndings()
    $parts=switch($name){
        'M_HubPoca' {'shore'}
        'M_HubPedraPraca' {'film','wear'}
        'M_HubFountain_Water' {'basin'}
    }
    $code=if($name -eq 'M_HubPoca'){$pool}else{$source}
    foreach($part in $parts){
        $shader=[regex]::Match($code,'(?ms)^'+$part+' = """(.*?)"""').Groups[1].Value.Trim()
        if(!$shader -or !$text.Contains($shader)){throw "Conferir expressão $part em $name"}
    }
    $params=if($name -eq 'M_HubPoca'){'BLEND_Translucent','MSM_Unlit'}else{'PlazaSky','Umidade'}
    foreach($param in $params){
        if(!$text.Contains($param)){throw "Parâmetro $param ausente em $name"}
    }
    "OK | $name | $($parts -join ', ')"
}
