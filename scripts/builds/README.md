# Geração de versões do LOBO

Em outro checkout, copie o exemplo versao.exemplo.json para versao.json e ajuste os caminhos locais. Nesta máquina, o arquivo já está configurado.

Edite o resumo da próxima entrega em `versao.json` e abra o atalho correspondente. Os atalhos usam o PowerShell 7 e as ferramentas Unreal e Android já instaladas. O campo PowerShell em versao.json aponta para a cópia local do Codex quando o PowerShell 7 não está no PATH. Atualize esse caminho se o aplicativo mudar de pasta.

| Atalho | Resultado |
| --- | --- |
| `Gerar-Windows.cmd` | EXE e dados do jogo no diretório Windows da entrega. |
| `Gerar-Android.cmd` | APK ARM64 com texturas ASTC, dados internos e validação de assinatura. |
| `Gerar-Completa.cmd` | EXE e APK gerados a partir do mesmo snapshot. |
| `Conferir-Nome.cmd` | Exibe o nome e confere os caminhos das ferramentas. |

Os arquivos ficam em `build/versoes`. O EXE pode ser aberto pelo atalho com o nome da versão dentro da entrega. Mantenha a pasta Windows inteira ao mover o jogo. O APK com o nome da versão fica na raiz da entrega. A geração acontece em uma cópia do projeto e preserva as entregas anteriores.

## Controle de entrada antes da compilação

Use PowerShell 7.3 ou superior. A opção E da Central mostra os ativos novos ou alterados que exigem revisão. Consulte [REG-IA-09](../../docs/regulatorio/ENTRADAS.md) para preencher o registro privado. A simulação e a preparação continuam disponíveis com pendências. O empacotamento é interrompido antes de reservar o número Android caso haja bloqueio de entrada. Uma falha na conferência inicial não cria pasta de trabalho.

Personagens experimentais com entrada válida podem integrar o teste isolado antes do acabamento. O relatório REG-IA-09.json lista os IDs, caminhos e hashes autorizados somente para o ensaio. Registrar os resultados no controle privado. [Política e critérios](../../docs/projeto/POLITICA-VERSIONAMENTO.md). Todos os atalhos geram exclusivamente Development para teste interno. O campo Destino aceita Interno e assume esse valor em configurações anteriores. Beta aberto e produção permanecem bloqueados neste gerador. O exemplo de produção abaixo ilustra apenas a nomenclatura.

## Nome da versão

`principal.base.progresso-maturidade-resumo`

Em `1.0.89-producao-ajuste-de-batalha`, `1` identifica o ciclo principal, `0` a base estável desse ciclo e `89` indica 89% do trabalho rumo à base `1.1.0`. A maturidade e o resumo dão contexto ao arquivo. Os valores de planejamento são informados em `versao.json`. A mudança de base e de maturidade segue a decisão do projeto.

Para identificar a entrega vigente, consulte o [estado oficial](../../docs/projeto/ESTADO.md) e o build.json da pasta gerada. O APK de referência em versao.json serve à geração do pacote seguinte. O `56` da r18 mantém a medição de 10/12. Antes de uma próxima geração autorizada, confira `pwsh -NoProfile -File scripts/Central.ps1 Paineis` e use o campo `rounded_percent` do [relatório](../../docs/relatorios/atuais/PROGRESSO-GERAL.json) para revisar `Progresso`. A sincronização de painéis preserva o arquivo de configuração local e o versionCode. Os atalhos geram pacotes locais em Development. A maturidade indicada no nome registra a situação do projeto.

## Execução automatizada

Com o PowerShell 7, na raiz do projeto:

```powershell
& ./scripts/builds/Gerar-Versao.ps1 -Plataforma Ambos -Simular
& ./scripts/builds/Gerar-Versao.ps1 -Plataforma Ambos -Preparar
& ./scripts/builds/Gerar-Versao.ps1 -Plataforma Ambos
```

`-Preparar` copia, confere e aplica as configurações somente no snapshot, sem empacotar. `-Configuracao` aceita outro arquivo JSON no mesmo formato. Em Android, `ApkDeReferencia` aponta para um APK aprovado para atualização sobre a instalação existente. O código Android sobe de forma independente, a partir da referência e do contador em `build/ultimo-codigo-android.txt`. Preserve esse contador se limpar os intermediários. Uma tentativa interrompida pode deixar um intervalo na numeração.

## Registro e retomada

Cada entrega pronta inclui `NOTAS-DA-VERSAO.md`, `build.json`, `snapshot.json`, `SHA256SUMS.txt` e logs das plataformas pedidas. As notas registram o resumo, a configuração, o commit-base e a presença de alterações locais. A validação jogável continua sendo registrada no aceite do projeto.

Se a geração falhar, o terminal indica a pasta `.em-preparo-*` com os logs. A pasta final só recebe o nome da versão depois que os artefatos solicitados passam pelas verificações. Em caso de falha, corrija a causa e execute o mesmo atalho novamente. A geração preserva uma entrega pronta se o nome já estiver em uso.
