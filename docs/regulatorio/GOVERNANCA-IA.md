# REG-IA · Governança, autoria e licenças

**15/12/2026** · [Política do projeto](../projeto/POLITICA-VERSIONAMENTO.md) · [Entregas 11](../../entregas/11-distribuicao-servicos-e-direitos/README.md)

A sigla REG-IA distingue a governança do bloco REG de regras de combate. Cada etapa tem aceite próprio. A aprovação do inventário não autoriza publicação nem altera a maturidade do jogo.

## Fluxo de execução

| Etapa | Entrega e condição de conclusão | Estado |
|---|---|---|
| REG-IA-01 | Inventariar arquivos, comparar editáveis com o último commit e apontar lacunas de preservação. | Aceito em 15/12/2026 |
| REG-IA-02 | Registrar dependências diretas e transitivas do C++ e plugins, versão, origem, licença, avisos e LICENSE.txt. Identificar separadamente os componentes oficiais da Unreal. | [Comparador disponível](LICENCAS.md#reg-ia-02d), revisão comercial aberta |
| REG-IA-03 | Vincular cada geração à tarefa, data, fonte, termos aplicáveis, plano e evidência privada. | [14 tarefas conferidas](GERACOES.md), comprovação pendente |
| REG-IA-04 | Verificar prompts antes de gerar, registrar revisão de referências de terceiros e confirmar filtros de código público nas ferramentas. | [Triagem executada](PREVENCAO.md), duas revisões abertas |
| REG-IA-05 | Reconciliar caminhos e comprovar restauração das fontes a partir de backup autorizado. | [Ensaio local concluído](RECUPERACAO.md), segunda unidade pendente |
| REG-IA-06 | Registrar e revisar a intervenção criativa humana por versão do ativo. Separar automação de decisões e alterações manuais. | [Controle 3D disponível](AUTORIA.md). 72 fichas aguardam revisão humana. Demais formatos em aberto. |
| REG-IA-07 | Verificar música, efeitos, voz, vídeos e atribuições. Priorizar spookloopable e as aberturas Sonhando. | [Triagem local](MIDIA.md) concluída. Chute conferido. Direitos das demais mídias em revisão. |
| REG-IA-08 | Verificar autorização de uso do logo e origem dos fundos. Conferir fontes e avisos no pacote. | [r18 conferida](VISUAL.md). Autorizações abertas e avisos atuais a validar no próximo pacote. |
| REG-IA-09 | Integrar à geração de pacotes o controle de entrada dos ativos e o bloqueio de distribuição sem evidência. | [Controle incremental integrado](ENTRADAS.md). 17 versões na rodada original. Na P1, 19 em teste interno controlado, incluindo duas do Jovem Lobo. Com os três derivados do Igor, conferir resultado e decisão para cada uma das 22 por caminho e SHA-256. Em 21/12, dois materiais do vento aguardavam revisão entre 302 entradas. Na triagem da UE 5.9, 309 entradas, quatro em revisão e 29 experimentais aguardando resultado. Após P2-08O, 319 entradas, quatro em revisão e 39 experimentais, incluindo dez derivados locais do Jackky. Distribuição bloqueada. |
| REG-IA-10 | Revisar direitos, monetização, benefícios a apoiadores e declarações aplicáveis a cada loja antes da distribuição. | [Revisão concluída](DISTRIBUICAO.md). Distribuição bloqueada até conferência e aprovação por pacote e canal. |

O gerador verifica entradas incrementais. Manter a revisão humana da política e do legado. Preservar as fontes e exigir intervenção humana substancial registrada antes da inclusão, com a exceção controlada de personagens prevista na [política](../projeto/POLITICA-VERSIONAMENTO.md). Antes de distribuição, conferir o [inventário final](../../entregas/11-distribuicao-servicos-e-direitos/CONFERENCIA-PACOTE.md). Antes de qualquer uso comercial, verificar os direitos e termos específicos. Não gerar recursos citando terceiros nos prompts. Usar apenas código próprio ou dependências auditadas permitidas pela política.

## Executar o inventário

Abrir [Auditar-Ativos.cmd](../../scripts/regulatorio/Auditar-Ativos.cmd) no Windows com Git e PowerShell 7.2 ou superior. O atalho procura pwsh no PATH e depois no campo PowerShell da configuração local de versões. Para automação, usar o argumento `--sem-pausa`. O processo lê o projeto em disco e o HEAD local, sem chamar o Tripo, abrir a Unreal ou gerar pacotes.

Cada execução cria uma pasta datada em `build/regulatorio/`. O resumo registra o commit de comparação. Os relatórios locais não devem ser publicados. O código de saída zero indica leitura concluída, mesmo se o relatório apontar pendências.

- **ativos.csv** — caminhos relativos, tamanho, SHA-256, presença no índice Git, registros de geração e declaração do catálogo do Hub quando disponíveis.
- **editaveis-git.csv** — comparação das fontes editáveis de entregas no HEAD com o conteúdo local. Uma cópia idêntica permite localizar uma mudança de caminho. Não comprova backup remoto.
- **editaveis-adicionais.csv** — fontes locais sem correspondência binária no HEAD de entregas. Conferir também arquivos modificados.
- **geracoes.csv** — tarefas, disponibilidade de prompt e existência das saídas declaradas. Não exporta o texto do prompt.
- **catalogo-hub.csv** — integridade dos arquivos declarados em hub-resources.json e de suas cópias em Content/Presentation.

**Limites.** O script lê Content e formatos de produção selecionados de assets, data e entregas. Não interpreta o interior de .uasset, não determina quais arquivos entraram na r18 nem infere autoria a partir de um hash. Um recurso pode ter várias cópias. Os editáveis comparados incluem Blender e formatos de arte em camadas ou vetoriais. Modelos de intercâmbio FBX e GLB ficam no inventário geral. Guardar recibos, dados pessoais e comprovantes fora do repositório. Nunca anexar chaves, tokens ou faturas aos relatórios.

## Primeiro levantamento · 15/12/2026

Base 59441dc e alterações locais. 685 arquivos no recorte, dos quais 285 em Content. Das 20 fontes Blender, 16 foram reencontradas em caminhos novos com SHA-256 idêntico ao HEAD. Faltam reconciliar os caminhos no Git e confirmar backup de HubPracaArvore.blend, PracaPiso-LOBO.blend, Hub-Urbano.blend e Kouryshuu_Asas_Cauda.blend. Nenhum binário foi movido ou adicionado ao índice.

As 14 tarefas encontradas têm todas as saídas declaradas. Treze são de texto e uma usa múltiplas vistas. Os seis registros do catálogo do Hub e suas seis cópias conferem. A autorização do logo continua aberta. O fundo diurno tem origem declarada pelo usuário e requer documentação de criação. A trilha de batalha requer prova de licença. A presença dos arquivos de licença das fontes e o registro CC0 do chute servem como evidência inicial.

## Registro mínimo para revisão humana

Para cada versão, registrar ID, caminho, hash, origem, data, ferramenta e tarefa quando aplicáveis, prova de permissão, fonte editável, intervenção humana, responsável, destino em Content, atribuição e decisão datada. Usar o [modelo de registro](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md). Se faltar evidência, manter a revisão aberta.
