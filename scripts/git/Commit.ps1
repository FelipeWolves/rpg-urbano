#requires -Version 7.3
[CmdletBinding()]
param([string]$Mensagem,[switch]$Gravar)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName

function Invoke-LoboGit {
    $out=@(& git -C $root @args 2>&1)
    if($LASTEXITCODE){throw (($out | Select-Object -First 4) -join ' ')}
    $out
}

try {
    if($Gravar -and [string]::IsNullOrWhiteSpace($Mensagem)){throw 'Informe -Mensagem para gravar.'}
    if($env:GIT_DIR -or $env:GIT_WORK_TREE -or $env:GIT_INDEX_FILE){throw 'Ambiente Git redirecionado. Use um terminal normal.'}
    if([IO.Path]::GetFullPath((Invoke-LoboGit rev-parse --show-toplevel)) -ne $root){throw 'Raiz Git diferente da pasta do projeto.'}
    $gitDir=Invoke-LoboGit rev-parse --absolute-git-dir
    foreach($flag in 'MERGE_HEAD','CHERRY_PICK_HEAD','REVERT_HEAD','rebase-apply','rebase-merge','sequencer'){
        if(Test-Path -LiteralPath (Join-Path $gitDir $flag)){throw "Operação em andamento ($flag). Resolva pelo Git."}
    }
    $branch=Invoke-LoboGit branch --show-current
    if(!$branch){throw 'Selecione uma branch antes de continuar.'}
    $tree=Invoke-LoboGit write-tree
    $files=@(Invoke-LoboGit diff --cached --name-only)
    if(!$files.Count){throw 'Nada preparado. Use git add -- com os caminhos escolhidos.'}
    if($files -match '(^|/)privado/'){throw 'Arquivo de pasta privada no índice. Revise a seleção.'}
    foreach($script in @($files -match '\.ps1$')){
        $source=(Invoke-LoboGit show ":$script") -join "`n"
        $issues=$null
        [void][System.Management.Automation.Language.Parser]::ParseInput($source,[ref]$null,[ref]$issues)
        if($issues.Count){throw "Rever $script linha $($issues[0].Extent.StartLineNumber) · $($issues[0].Message)"}
    }
    $game=@($files -match '^(src/|include/|data/|experiments/unreal/)')
    if($game.Count){
        if(!($files -match '^docs/projeto/(PRIORIDADE-[12]|ESTADO|PENDENCIAS|TAREFAS)\.md$')){
            Write-Warning 'Alteração de jogo sem nota técnica selecionada. Rever ESTADO, prioridade e pendências.'
        }
        if($files -notcontains 'docs/projeto/VALIDACOES-P1-P2.md'){
            Write-Warning 'Conferir se o roteiro de validação por ambiente precisa de novos casos.'
        }
    }
    if(($files -match '^scripts/') -and $files -notcontains 'scripts/README.md'){
        Write-Warning 'Rever exemplos e instruções de scripts/README.md.'
    }
    $panelArgs=@('-NoProfile','-File',"$root/scripts/projeto/Atualizar-Paineis.ps1",'-ParaCommit')
    if($Gravar){$panelArgs+=@('-Gravar','-Mensagem',($Mensagem.Trim() -split '[\r\n]')[0])}
    $report=@(& pwsh @panelArgs 2>&1)
    if($LASTEXITCODE){throw (($report | Select-Object -First 6) -join ' ')}
    if($Gravar){
        if($tree -ne (Invoke-LoboGit write-tree)){throw 'A seleção mudou durante a revisão.'}
        $outputs=@($report | ConvertFrom-Json -ErrorAction Stop)
        if($outputs.Count){
            $null=Invoke-LoboGit add -u -- @outputs
            $tree=Invoke-LoboGit write-tree
            $files=@(Invoke-LoboGit diff --cached --name-only)
            "Painéis sincronizados: $($outputs.Count)"
        }
    }
    if($Gravar){
        $verify=@(& pwsh -NoProfile -File "$root/scripts/projeto/Atualizar-Paineis.ps1" -ParaCommit 2>&1)
        if($LASTEXITCODE){throw ($verify -join ' ')}
    }
    $paths=@(& pwsh -NoProfile -File "$root/scripts/Central.ps1" Caminhos 2>&1)
    if($LASTEXITCODE){throw (($paths | Select-Object -First 4) -join ' ')}
    Invoke-LoboGit diff --cached --check
    if(!$Gravar){
        "OK | $branch | $($files.Count) preparados | sem commit"
        $files | Select-Object -First 6
        if($files.Count -gt 6){'Lista completa em git diff --cached --name-only'}
        exit 0
    }
    if($tree -ne (Invoke-LoboGit write-tree)){throw 'A seleção mudou. Revise e repita.'}
    $null=Invoke-LoboGit commit --quiet -m $Mensagem
    $hash=Invoke-LoboGit rev-parse --short HEAD
    $pending=@(Invoke-LoboGit status --porcelain).Count
    "OK | $branch | $hash | $($files.Count) no commit | $pending pendências locais"
    try {
        & "$root/scripts/conteudo/Publicar-Docs.ps1"
    } catch {
        Write-Warning "Commit $hash preservado. Sincronização do Obsidian pendente. $($_.Exception.Message)"
    }
}catch{
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
