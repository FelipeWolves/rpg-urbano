# REG-IA-02 · Dependências e licenças

15/12/2026 · [Governança](GOVERNANCA-IA.md) · [Regras internas](../projeto/POLITICA-VERSIONAMENTO.md)

**Triagem executada. Liberação comercial pendente.** Escopo da r18 Development, Unreal Engine 5.8.4 CL58902052, Windows e Android arm64. A pesquisa de indicadores no código próprio usa a árvore local atual. Não abrange iOS nem uma futura compilação Shipping.

## Reproduzir

Na raiz do projeto com PowerShell 7.2 ou superior, executar `pwsh -NoProfile -File scripts/regulatorio/Auditar-Dependencias.ps1`. O script assume a r18. Para outra rodada com os mesmos dois alvos, informar -Versao, -Unreal e, se necessário, -GradleCache. Preservar o estágio indicado em snapshot.json, recibos, respostas do linker e cache Gradle. A auditoria usa arquivos locais e não chama Gradle nem a Unreal.

O [script](../../scripts/regulatorio/Auditar-Dependencias.ps1) cria uma pasta datada em build/regulatorio. O relatório válido requer resumo.txt e execução concluída. Os CSVs distinguem módulos, plugins declarados, recibos por alvo, ligação, binários, manifesto Android, declarações Gradle e documentos candidatos. O [mapa de fontes](../../scripts/regulatorio/fontes-licencas.csv) controla as cópias locais em evidencias/ID/LICENSE.txt. O nome genérico inclui documentos que são apenas avisos. A coluna Fonte preserva o nome original e o hash permite conferir cada cópia. Não distribuir essa pasta como pacote de licenças.

## Resultado da r18

- Conferidos o SHA-256 do APK e os quatro hashes de configuração do projeto no snapshot. Os demais arquivos Windows foram inventariados localmente, sem atestar a integridade da pasta inteira. O estágio e o cache são evidências auxiliares.
- 105 arquivos de código e configuração pesquisados. Nenhum indicador textual de GPL, AGPL, LGPL, SPDX ou inclusão externa pelos padrões pesquisados. A triagem não identifica autoria de trechos e não comprova a configuração dos filtros das ferramentas de IA.
- 11 módulos diretos do jogo e cinco exclusivos do editor no Build.cs. Sete plugins ativados no projeto. Os recibos registram WmfMedia no Windows, AndroidDeviceProfileSelector, AndroidMedia e AndroidPermission no Android e 13 plugins no alvo Editor, incluindo dependências adicionais. O alvo Editor não descreve o pacote entregue.
- Entradas distintas dos arquivos de ligação da r18 — Windows com 199 módulos e 88 bibliotecas, Android com 193 módulos e 32 bibliotecas. As listas incluem bibliotecas de sistema. Uma entrada não confirma quais objetos foram incorporados.
- Windows com 27 DLLs. O NOTICES.txt na raiz do pacote menciona apenas FreeType. Conferir avisos adicionais dentro do jogo e dos pacotes antes de decidir o que falta.
- Android com sete bibliotecas nativas e 15 DEX. Dos 53 componentes identificados por metadados, 45 versões vieram do APK e oito do relatório de fusão do manifesto. Os POMs locais indicam Apache 2.0 para 44 e Android Software Development Kit License para nove do Google Play Services. Entre os últimos estão Auth 20.7.0 e Games v2 19.0.0. Presença de biblioteca não demonstra login ou coleta de dados. Revisar necessidade, termos e avisos. Essa contagem não cobre todo o conteúdo dos DEX.
- 32 documentos candidatos localizados e copiados com SHA-256 verificado. Não há correspondência automática integral entre documentos e componentes.

## Pendências antes de distribuir

1. **Win64 · libwebsockets.** A resposta de ligação cita websockets_static.lib. O descritor libWebSockets.tps cita 1.7.3 e o cabeçalho Win64/VS2015/lws_config.h declara 3.0.0. O aviso local não identifica a revisão compilada. Ambas as licenças de origem têm exceções próprias ([1.7.3](https://raw.githubusercontent.com/warmcat/libwebsockets/v1.7.3/LICENSE), [3.0.0](https://raw.githubusercontent.com/warmcat/libwebsockets/v3.0.0/LICENSE)). Confirmar binário, alterações da Epic e condições exatas antes de decidir compatibilidade com a lista interna ou substituir a dependência. Não há aprovação automática por vir com a engine.
2. **Win64 · WebBrowser e CEF.** libcef.dll e EpicWebHelper.exe presentes. CEF 128.4.13, Chromium 128.0.6613.138. CEF3_Chromium_License.txt inclui FFmpeg e referências a GPL/LGPL. Verificar configuração e componentes efetivos, exceções e obrigações de redistribuição. Menção no documento agregado não comprova inclusão de código GPL. Não remover o navegador sem revisar as prévias de história.
3. **Licenças transitivas.** Conferir versões e alternativas por alvo, principalmente Ogg 1.2.2, Vorbis 1.3.2, OpenSSL 1.1.1t e FreeType, SDKs de plataforma, codecs, camadas de diagnóstico e binários nativos Android. Cruzar a ligação e os avisos do motor com o pacote final. Verificar a [EULA da Unreal, seção 7(b)](https://www.unrealengine.com/eula/unreal) e os termos complementares aplicáveis. Encaminhar itens fora da política para decisão explícita, substituição ou retirada.
4. **Fechamento.** Identificar cada versão distribuída e titular, registrar licença completa aplicável, atribuição e obrigações por artefato. Conferir avisos acessíveis ao jogador e revisar a compilação de distribuição. O processo atual sinaliza pendências. O bloqueio automatizado de publicação pertence ao REG-IA-09.

## REG-IA-02A

**15/12/2026 · Windows r18 Development · investigação local executada.** Atualiza os itens 1 e 2 acima. A revisão comercial do navegador continua aberta.

### O que foi ligado

O [verificador do Windows](../../scripts/regulatorio/Conferir-Windows.ps1) confere o hash do EXE de jogo em Binaries/Win64 com build.json, compara o identificador e a idade CodeView com o PDB e percorre os registros DBI. Rodar na raiz com `pwsh -NoProfile -File scripts/regulatorio/Conferir-Windows.ps1` (PowerShell 7.3 ou superior, .NET 7+). Requer pacote, símbolos, etapa de ligação da versão e instalação correspondente. Relatórios privados em build/regulatorio/REG-IA-02A-*. O script não abre nem recompila o jogo.

- O EXE confere com o manifesto. GUID bde0e2c8-bb51-4e83-9f89-f6baa8a20e78 e idade 1 coincidem com os símbolos. Foram lidos 2.926 registros de módulos e objetos. Método baseado nos formatos [MSF](https://llvm.org/docs/PDB/MsfFile.html) e [DBI](https://llvm.org/docs/PDB/DbiStream.html).
- O linker recebeu websockets_static.lib. A biblioteca instalada traz a identificação 3.0.0 e não informa o hash da revisão. Corrobora o cabeçalho Win64 e diverge do descritor 1.7.3. Não houve correspondência de nomes de módulos ou objetos WebSockets no PDB, nem da identificação da biblioteca no EXE. Isso reduz a prioridade da hipótese de incorporação direta na r18. Não exclui código renomeado, dependências em DLLs ou outro resultado em Shipping. Repetir no pacote destinado à distribuição. Se houver incorporação, conferir a variante e suas modificações conforme a [licença 3.0.0](https://raw.githubusercontent.com/warmcat/libwebsockets/v3.0.0/LICENSE) e a [EULA da Epic](https://www.unrealengine.com/eula/unreal), seções 6(c) e 7(b).
- Um módulo WebBrowser, 119 registros de libcef_dll_wrapper.lib e um de libcef.lib confirmam a integração. ProbeStoryVideo.cpp usa SWebBrowser para as prévias incorporadas. Manter a funcionalidade nos testes internos enquanto se verifica a distribuição.

### Evidência do navegador e decisão pendente

O CEF 128.4.13+ge76af7e usa Chromium 128.0.6613.138. libcef.dll e resources.pak da r18 são idênticos por SHA-256 às cópias da instalação Win64 +v2 da Unreal 5.8.4 CL58902052. O resultado atesta a origem local, sem certificar os parâmetros de compilação.

Na inspeção complementar do pacote r18, a DLL apresentou referências aos decodificadores FFmpeg e o recurso 42651 do resources.pak contém a página de créditos gerada, inclusive a seção FFmpeg. O identificador é específico desta revisão. O texto agregado inclui possibilidades de licença e não determina quais opções foram habilitadas. Para a tela 02C, conferir a disponibilidade ao jogador dos avisos completos do CEF, Chromium e componentes aplicáveis. O NOTICES.txt externo só menciona FreeType.

O [DEPS do Chromium de referência](https://raw.githubusercontent.com/chromium/chromium/128.0.6613.138/DEPS) aponta FFmpeg d941d9677bb4802f01750fd908ec284fb72c84df. Esse identificador não comprova a revisão nem as opções do pacote +v2 da Epic. Não foram localizados na instalação consultada os parâmetros de compilação correspondentes.

**Antes da distribuição** — obter da Epic ou do fornecedor o registro de compilação correspondente ao hash da DLL, a configuração efetiva de FFmpeg (CONFIG_GPL, CONFIG_NONFREE, CONFIG_VERSION3, codecs e bibliotecas externas), fontes e alterações aplicáveis. Confrontar com os [termos do FFmpeg](https://ffmpeg.org/legal.html) e a política do projeto. Se não for possível validar, avaliar uma candidata sem o navegador no Windows, com alternativa para as prévias e conferência do pacote resultante. Não há autorização para publicação nem decisão de retirar o recurso.

## REG-IA-02B

**15/12/2026 · Android r18.** O usuário confirmou a instalação e o uso do jogo de teste sem login. O progresso, as preferências e o equipamento são exemplos de estado local. Não foi identificado uso direto de conta Google pelo código do jogo examinado.

No estágio da r18, ProbeHub.cpp lê a hora local com FDateTime::Now(). O clima inicia limpo e muda pelo seletor de teste, pelos cenários noturnos ou por HubCaptureWeather. Não foi identificada consulta meteorológica por localidade nesse fluxo. O APK declara INTERNET e ACCESS_NETWORK_STATE. Não foram encontradas permissões de localização precisa ou aproximada.

O manifesto empacotado inclui PlayGamesInitProvider e o recurso app_id está vazio. ProbeStoryVideo.cpp prevê uma prévia incorporada do YouTube. Esses achados não demonstram transmissão ou autenticação efetiva. Antes de declarar coleta ou ausência de coleta, verificar inicialização, uso comum sem abrir vídeos e abertura voluntária de prévia separadamente. Registrar a versão, o ambiente e as conclusões sem guardar credenciais ou identificadores pessoais. Tráfego ainda não avaliado.

### Conferência estática concluída em 15/12/2026

Executar `./scripts/regulatorio/Conferir-Android.ps1` com PowerShell 7.3+ na raiz. O script compara o SHA-256 com o build.json local e confere a versão antes de inspecionar o manifesto, os recursos e referências nos DEX. Usar `-Versao` e `-Aapt2` para outras candidatas ou instalações. Evidência local em `build/regulatorio/REG-IA-02B-20261215-113611-068/android.json`. A comparação de hash verifica correspondência com o inventário local. Não verifica o certificado de assinatura nem uma cópia entregue pela loja.

- **Pacote** — `com.YourCompany.RpgEngineProbe`, versionCode 18, SDK mínimo 26, alvo 36, depuração habilitada. Repetir a análise na versão destinada à distribuição.
- **Nove permissões solicitadas** — INTERNET, ACCESS_NETWORK_STATE, ACCESS_WIFI_STATE, WAKE_LOCK, MODIFY_AUDIO_SETTINGS, VIBRATE, CHECK_LICENSE, BILLING e a permissão interna DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION. A última também é definida pelo pacote e foi contada uma vez. Sem declaração de localização, câmera, microfone, contatos, GET_ACCOUNTS ou AD_ID. Essa lista não determina o tráfego.
- **Serviços de jogos** — A Unreal inclui Auth 20.7.0 e Games v2 19.0.0 em `Engine/Build/Android/Java/aar-imports.txt`. O valor padrão de bEnableGooglePlaySupport é falso e o recurso apontado por games.APP_ID está vazio. Ainda assim o manifesto registra PlayGamesInitProvider interno com ordem 99. O classes.dex contém esse descritor e AutomaticGamesAuthenticator. No JAR correspondente do Gradle, onCreate chama a inicialização que registra observadores do ciclo de vida. Há um caminho automático a conferir mesmo com acesso ao jogo sem conta. Ver [autenticação da plataforma](https://developer.android.com/games/pgs/migration_overview).
- **Compras e licença** — `Engine/Config/Android/BaseAndroidEngine.ini` habilita bSupportsInAppPurchasing em OnlineSubsystemGooglePlay.Store. UEDeployAndroid.cs adiciona BILLING por essa opção e CHECK_LICENSE separadamente. A busca literal pelo descritor BillingClient não encontrou correspondência nos 15 DEX. A r18 inclui dados no APK e desativa a verificação inicial de OBB. No Java gerado, GameActivity chama GooglePlayLicensing.Init fora de standalone. Init guarda referências. A rotina separada CheckLicense pode ler ANDROID_ID e consultar a licença. Não foi identificada chamada do jogo a essa rotina. Nenhuma conclusão de compra, leitura efetiva ou envio decorre dessas referências.
- **Progresso local** — Sem regras explícitas allowBackup, dataExtractionRules ou fullBackupContent no manifesto inspecionado. Conferir os diretórios elegíveis e a política desejada de [backup do Android](https://developer.android.com/identity/data/autobackup) antes de afirmar que o save nunca sai do aparelho.

### Verificações ainda abertas

1. Em sessão de teste autorizada, separar primeira abertura, navegação comum sem vídeos, prévia externa voluntária e retorno. Comparar com execução offline. Distinguir tráfego atribuível ao app de atividade do sistema. Registrar apenas versão, cenário, serviço e resultado agregado, sem tokens, IDs ou conteúdo pessoal. Se a atribuição for inconclusiva, manter a dúvida aberta.
2. Em futura candidata de teste sem compras, avaliar desativar IAP na configuração do projeto e revisar a necessidade dos SDKs. Conferir novamente manifesto, dependências, abertura e retomada do save antes de adotar a alteração.
3. Conferir o pacote efetivamente distribuído e revisar [Segurança dos dados do Google Play](https://support.google.com/googleplay/android-developer/answer/10787469?hl=pt-BR) incluindo SDKs. A inspeção local deixa coleta, compartilhamento e autenticação efetiva sem confirmação.

## REG-IA-02C

**15/12/2026 · Implementada no código, aceite em pacote pendente.** [Opções → Sobre → Licenças e créditos](../projeto/TAREFAS.md) usa a versão gravada em ProjectVersion pelo gerador. Sem versão configurada, mostra “Versão de desenvolvimento”. O menu volta por nível, respeita a área segura do Slate, oferece rolagem e botões de 48 unidades mínimas com escala da interface. A tela não exige login, navegador ou rede. A r18 já distribuída permanece inalterada.

- [Interface](../../experiments/unreal/RpgEngineProbe/Source/RpgEngineProbe/ProbeCredits.cpp) e [textos locais](../../experiments/unreal/RpgEngineProbe/Content/Notices). O Build.cs declara o grupo comum e o grupo do alvo como dependências UFS. Os documentos longos são exibidos em páginas. Falha de leitura gera aviso visível.
- Base de revisão da r18 em REG-IA-02-20261215-110757-887. Dos 32 candidatos, selecionados oito textos comuns e quatro Windows a partir da evidência de ligação e dos binários. Os demais continuam sujeitos à avaliação. A versão original dos textos permanece na auditoria. Conversão para UTF-8 e normalização de quebras de linha para exibição. No Android, dois documentos reúnem os 44 componentes AndroidX e Kotlin com indicação Apache 2.0 no POM e os nove do Google Play. O texto Apache veio da seção padrão do documento oneTBB. A lista do Google identifica componentes, sem conceder licença ou comprovar revisão dos termos.
- Conferência local das 14 referências e dos 53 nomes e versões Android. Incluídos a obra, o vídeo de abertura, o [efeito de 1skyland](../projeto/ROTA-DOURADA-BOLA-PERDIDA.md), FreeType e avisos da [Unreal, seção 7(a)](https://www.unrealengine.com/eula/unreal). Confirmar créditos nominais autorizados, trilhas, avisos adicionais e ano de distribuição. As pendências de codecs, versões e licenças em 02A e 02B continuam abertas.
- Aceite na próxima candidata, em Windows e Android sem rede. Conferir versão, retorno por nível, leitura com fonte ampliada, áreas de toque, rolagem até o fim e abertura dos 12 avisos Windows ou 10 Android. Conferir o pacote real e interromper a aprovação se faltar texto ou surgir aviso indevido. Sem liberação comercial por esta etapa.

## REG-IA-02D

**15/12/2026 · Comparação automática disponível na [central](../../scripts/README.md).** A referência técnica em [referencia-r18](../../scripts/regulatorio/referencia-r18/) contém nove tabelas e o resumo do inventário REG-IA-02-20261215-110757-887. Não representa aprovação jurídica. Alterar a referência exige decisão explícita, revisão das diferenças e registro da origem. Os relatórios gerados e as cópias de evidências permanecem locais.

O comparador confere módulos, plugins, ligação, arquivos e hashes Windows, componentes Android, manifesto, declarações Gradle, licenças e hashes dos textos candidatos, motor e configuração. A triagem opcional do código local compara arquivo, indicador e quantidade. Uma mudança no conteúdo de uma linha que mantém o indicador pode passar despercebida. A comparação não inspeciona tráfego, permissões, o conteúdo interno dos DEX ou hashes dos binários Android individualmente. A conferência específica do APK continua em 02B.

**Resultado reproduzido.** A própria referência retornou zero. O inventário REG-IA-02-20261215-115057-416 gerou REG-IA-02D-20261215-115059-909 com duas entradas em triagem-codigo. Ambas correspondem a RuntimeDependencies.Add em RpgEngineProbe.Build.cs para os avisos comuns e por plataforma do 02C. As tabelas da build r18 permaneceram iguais. Manter o alerta visível até revisão da próxima base. A r18 permanece sem a nova tela.

O teste isolado cobre reordenação, mudança de linha, troca de SHA-256, mudança de versão e licença POM e tabela vazia. O resultado técnico não fecha revisão comercial, autoria nem aceite visual.
