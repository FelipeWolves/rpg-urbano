#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$project=(Resolve-Path "$PSScriptRoot/../../experiments/unreal/RpgEngineProbe").Path
$base=(Resolve-Path "$PSScriptRoot/../../build/qa-p2/pve08").Path
$editor=Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$lock=[IO.File]::Open("$base/transfer.lock",'OpenOrCreate','ReadWrite','None')
try {
    $dir=Join-Path $base ('lab-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
    New-Item -Path $dir -ItemType Directory | Out-Null
    $descriptor=Get-Content "$project/RpgEngineProbe.uproject" -Raw | ConvertFrom-Json -AsHashtable
    $descriptor.Remove('Modules')
    if('ACLPlugin' -notin $descriptor.Plugins.Name){
        $descriptor.Plugins+=@(@{Name='ACLPlugin';Enabled=$true})
    }
    $descriptor.Description='Jackky - Somente teste interno'
    $descriptor | ConvertTo-Json -Depth 10 | Set-Content "$dir/JackkyLab.uproject" -Encoding utf8
    $folder='Content/Characters/Elenco'
    foreach($sub in 'JackkySmart','Movimentos'){
        New-Item "$dir/$folder/$sub" -ItemType Directory -Force | Out-Null
    }
    foreach($name in 'SK_JackkySmart','SK_JackkySmart_Skeleton','M_JackkySmart','T_JackkySmart_Cor'){
        Copy-Item -LiteralPath "$project/$folder/JackkySmart/$name.uasset" -Destination "$dir/$folder/JackkySmart"
    }
    Copy-Item -LiteralPath "$project/$folder/Movimentos/AN_Jackky_Agree.uasset" -Destination "$dir/$folder/Movimentos"
    $dir=$dir.Replace('\','/')
    foreach($step in 'importar','conferir'){
        if($step -eq 'conferir'){Set-Content "$dir/conferir.flag" -Value 'Somente leitura'}
        $log="$dir/$step.log"
        $argsLine='"{0}/JackkyLab.uproject" -run=pythonscript -EnablePlugins=EditorScriptingUtilities,SkeletalMeshModelingTools -script="{1}/laboratorio.py" -abslog="{0}/{2}.log" -AllowCommandletRendering -RenderOffscreen -culture=en -unattended -nop4 -nosplash -nosound' -f $dir,($PSScriptRoot.Replace('\','/')),$step
        $p=Start-Process $editor -ArgumentList $argsLine -WindowStyle Hidden -Wait -PassThru
        if($p.ExitCode -or !(Select-String -Path $log -Pattern "LAB_OK $step" -Quiet)){
            Select-String -Path $log -Pattern 'LogPython: Error' | Select-Object -Last 5
            throw "Falha em $step. Consulte $log"
        }
    }
    if(!(Test-Path "$dir/retorno.json")){throw "Relatório ausente em $dir"}
    Select-String -Path $log -Pattern 'LogPython: LAB medidas' | ForEach-Object { $_.Line }
    "Laboratório: $dir"
}finally{$lock.Dispose()}
