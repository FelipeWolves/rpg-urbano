# Central de automações do LOBO

Para uma conferência local, abra **[Central.cmd](Central.cmd)** no Windows. O menu oferece catálogo, verificação de avisos e controle histórico da r18. Nenhuma dessas opções escreve relatórios. A terceira exige o inventário local original e serve apenas para conferir a referência. Use PowerShell 7.3 ou superior.

## Escudos da arena · P2-01

Na raiz, use PowerShell 7.3 ou posterior. Os dois comandos retornam 0 ao completar e falham com código diferente de zero se faltar uma dependência ou um resultado. Nenhum deles gera pacotes do jogo.

- `pwsh -NoProfile -File scripts/testar-inspecao-arena.ps1 -Escudos` usa as ferramentas C++ do Visual Studio. Compila e executa sete suítes locais e grava o resultado em `build/qa-p2/escudos/resultado.log`. Mantenha a opção `-Escudos` para preservar os relatórios antigos.
- `pwsh -NoProfile -File scripts/unreal/Capturar-Escudos.ps1` usa o módulo já compilado do editor. Grava arena e detalhes em `Saved/ShieldQA/<rodada>/<formato>` no projeto Unreal, sem usar a tela. O padrão é `ShieldLayers` nos dois formatos. Escolha `-Caso ShieldSilver`, `ShieldRenewed`, `ShieldSilverExpired` ou outro cenário de escudo da inspeção. Use `-Formato Retrato` ou `-Formato Paisagem` para limitar a execução e `-Engine` para indicar a pasta da UE 5.8. A rotina verifica a existência e a resolução das capturas. O aceite visual e o teste em hardware são separados.

## Habilidades e alvos · P2-02

- `pwsh -NoProfile -File scripts/testar-inspecao-arena.ps1 -Habilidades` compila e executa dez suítes C++ locais com o Visual Studio. Consulte `build/qa-p2/habilidades/resultado.log`. Use um modo de teste por vez.
- `pwsh -NoProfile -File scripts/unreal/Capturar-Arena.ps1 -Caso Habilidades` requer o módulo atualizado do editor e abre a arena fora da tela. Um perfil isolado da UE 5.8 recebe gestos simulados a 40 quadros por segundo. O teste usa as regiões de toque desenhadas pelo HUD e confere seleção, ações aceitas, pausa e retomada. Grava sete imagens e um registro por formato em `Saved/AbilityQA/<rodada>/<formato>`. Para limitar a captura, escolha `-Formato Retrato` ou `-Formato Paisagem`. A opção `-Engine` indica a pasta da Unreal.
- Os comandos retornam 0 em sucesso e falham com código diferente de zero se uma verificação não passar. Não empacotam o jogo. O comando antigo de escudos continua disponível e encaminha os argumentos ao script da arena.

## Painéis e evidências

PowerShell 7.3+ na raiz. As opções **P** e **T** de [Central.cmd](Central.cmd) fazem somente consultas. Não abrem o editor nem geram pacotes.

```powershell
pwsh -NoProfile -File scripts/Central.ps1 Evidencias
pwsh -NoProfile -File scripts/Central.ps1 Paineis
pwsh -NoProfile -File scripts/Central.ps1 Paineis -Gravar
```

1. **Evidencias** chama [Conferir-Evidencias](projeto/Conferir-Evidencias.ps1). Compara pelo Git os caminhos monitorados de cada ensaio com o commit registrado, incluindo arquivos locais novos não ignorados. Retorno 0 indica insumos iguais nesse recorte. Retorno 2 indica diferença ou histórico ausente. Revisar a lista e agrupar cenários que usam a mesma execução. Uma mudança de script pode exigir só revisão do critério. Não atualizar a referência até registrar o novo ensaio. O controle não cobre arquivos ignorados, aparelho, compilador nem todas as dependências. Repetir se esses fatores mudarem. O resultado não é um teste do jogo.
2. Atualizar somente as fontes pertinentes. [Ciclo](../docs/projeto/ciclo.json) identifica a data documental, o commit técnico e a candidata. [Medição](../docs/projeto/medicao.csv) contém as 14 notas editoriais com motivo. Manter pesos, ordem e base r13. Registrar evidência e aceite em [P1](../docs/projeto/PRIORIDADE-1.md), andamento e dependência em [P2](../docs/projeto/PRIORIDADE-2.md) e estado das 20 [famílias](../docs/projeto/MAPA-FAMILIAS-E-PRIORIDADES.md). Evitar barras verticais dentro das células.
3. **Paineis** chama [Atualizar-Paineis](projeto/Atualizar-Paineis.ps1). Confere tabelas e pesos, calcula o avanço e lista saídas divergentes (2). Com `-Gravar`, atualiza somente trechos entre marcadores LOBO, os dois JSON e o CSV de progresso em `docs/relatorios/atuais`. Os originais de novembro estão em [histórico](../docs/relatorios/historico/2026-11/). Repetir a consulta deve resultar em 0 alterações. Revisar o diff. O script não atribui notas, aceite, permissão ou mudança de versão.
4. Ambas as rotinas devolvem 1 em caso de erro. Não usar `-Gravar` com Evidencias. A verificação de entradas e o [commit econômico](git/Commit.ps1) continuam separados.

## Prioridade 1

PowerShell 7.3+ na raiz. Executar uma rotina de cada vez e com o módulo do Editor atualizado. Nenhuma gera pacote ou envia arquivos.

- `scripts/unreal/preparar-igor-atlas.py` usa o Blender 5.3 em segundo plano com `-b --factory-startup --disable-autoexec --python-exit-code 1 --python scripts/unreal/preparar-igor-atlas.py` a partir da raiz. Só para refazer a variante interna. Substitui `IgorLivre.blend` e `SK_IgorLivre.fbx` em `Personagens/Igor/Mestico-integracao`. Preserve antes quaisquer edições manuais. Verifica os 61 quadros de contato e retorno antes de salvar. Saída 0 indica exportação, 1 indica falha. Reimportação na Unreal e renovação das fichas são separadas. Para apenas verificar, use `pwsh -NoProfile -File scripts/unreal/Conferir-Atlas.ps1`.
- `pwsh -NoProfile -File scripts/unreal/Conferir-Atlas-P1.ps1` chama a verificação do Atlas, confere materiais e UVs, exporta as poses do Editor e calcula os contatos no Blender em segundo plano. Parâmetros opcionais `-Engine` (pasta da Unreal) e `-Blender` (executável). Relatório em `build/qa-p1/malha.json`. Em Jackky Smart, `wrists` registra por lado a torção axial relativa à pose de origem, o menor determinante do ajuste afim local da pele em um raio de 4,4 cm e os contatos com o punho da manga. Triagem interna para torção acima de 90°, razão estimada fora de 0,45–1,50 ou qualquer interseção com a manga. Não mede o volume anatômico real. O relatório `sleeves` de Jackky Smart e Gib V2 mede por lado o menor determinante da mistura das transformações junto ao cotovelo (alerta abaixo de 0,40) e o percentil 95 das distâncias de vértices da roupa ao apoio mais próximo (pele no Gib, pele ou manga do mesmo braço no Jackky). Alerta de folga se exceder o repouso em 0,8 cm ou passar de 2,5 cm no punho direito do Jackky, já largo na origem. Na concordância do Jackky, `right_palm` também sinaliza rotação acima de 120° na base dos dedos em relação à palma de referência ou razão de alongamento acima de 1,85 no percentil 99 das arestas junto à palma. A reverência admite punho fechado e fica fora desta última regra. São limites locais de triagem. Para novos modelos, mapear ossos, ilhas de pele e punhos, calibrar limites e validar em movimento. Com `-Capturas`, inclui quadros de cor e iluminação. Com `-Capturas -Referencia pasta`, compara com oito PNGs independentes de 512 × 512 aprovados pelo responsável. Sinaliza mais de 1% das amostras com diferença RGB somada acima de 60. Não normalizar desvios usando a própria saída como referência. Retornos 0 para verificações solicitadas sem alertas, 2 para revisão ou ausência de referência visual e 1 para falha.
- `pwsh -NoProfile -File scripts/unreal/Testar-Lab-P1.ps1` usa a prévia do Editor com perfis temporários separados. Confere entrada no Clássico, avanço do relógio, abandono, retorno simulado do resultado, leitura do enquadramento e presença do áudio em retrato e paisagem. Aceita `-Engine`. Em uma execução separada, use `-Visoes` para entrar pelo Lab-Exp e conferir a projeção e a renderização recente dos seis modelos em Noroeste, Frente, Nordeste e Lateral. A verificação dos aliados à direita e adversários à esquerda se aplica à Lateral e a Noroeste. O ensaio simula a escolha de alvo no 3×3 e mede a volta do atacante ao ponto inicial (tolerância de 0,1 cm). Registra também duelo, 4×4, 5×5 e chefe na Lateral e em Noroeste (`-NO`). Acrescente `-RetratoAlto` para incluir 360×772. O registro LAB_PROJECTION mede a inclinação da vertical de cada ponto em graus, a interseção de retângulos aproximados de tronco em relação ao menor e a margem do painel e do fundo. Os limites internos de triagem são 4°, 15% e zero cortes estimados. Revise os PNGs para avaliar a silhueta real, incluindo asas, caudas, orientação e legibilidade. Logs e imagens locais em `build/qa-p1/teste-*`. Retornos 0 para sucesso e 1 para erro. Não avalia o som nos alto-falantes.

## Uso por pessoas, Dot e outros agentes

Na raiz do repositório, comece com a ajuda ou filtre pelo assunto. Os comandos funcionam sem usar a tela do jogo.

```powershell
pwsh -NoProfile -File scripts/Central.ps1
pwsh -NoProfile -File scripts/Central.ps1 Catalogo -Filtro atlas
pwsh -NoProfile -File scripts/Central.ps1 Avisos
pwsh -NoProfile -File scripts/Central.ps1 Comparar -Inventario REG-IA-02-20261215-114902-226
```

- **Catalogo** lista os scripts de `scripts/` e os atalhos da raiz. O filtro pesquisa o caminho. Leia o arquivo indicado e suas dependências antes de usar uma rotina fora da central. A categoria descreve a finalidade, sem autorização automática de execução.
- **Avisos** compara as referências de ProbeCredits.cpp com os arquivos UTF-8 em Content/Notices. Não avalia obrigações jurídicas ou o conteúdo de um APK.
- **Comparar** lê uma pasta concluída em `build/regulatorio/`. Troque o ID do exemplo pelo inventário da versão em análise. Com `-Gravar`, escreve apenas um novo relatório datado. Sem esse parâmetro, apenas imprime o resumo. A data do inventário determina a idade das evidências.
- **Auditar** exige uma versão explícita, arquivos locais confiáveis da build completa, estágio preservado, Unreal e cache Gradle. Gera inventário, cópias locais de evidências e comparação em `build/regulatorio/`. Não gera o jogo. Para instalações com caminhos diferentes, use os parâmetros do [auditor](regulatorio/Auditar-Dependencias.ps1) e depois Comparar.

```powershell
pwsh -NoProfile -File scripts/Central.ps1 Auditar -Versao 0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub
```

**Códigos de comparação** — 0 sem diferenças no escopo, 2 revisão necessária, 1 falha ou entrada incompleta. Uma alteração de versão aparece como saída e entrada. A comparação ignora ordem e número de linha. Preserve o código de saída ao chamar a partir de outra ferramenta. Execute em processo separado, sem carregar o script na sessão por dot sourcing.

## Onde fica cada rotina

- [regulatorio/](regulatorio/) reúne inventários, conferências de Windows e Android, [comparação](regulatorio/Comparar-Dependencias.ps1) e [teste isolado](regulatorio/Testar-Comparador.ps1). O teste cria e remove apenas sua pasta temporária. A referência r18 fica versionável e só muda com revisão explícita. Veja [escopo e limites](../docs/regulatorio/LICENCAS.md#reg-ia-02d).
- [builds/](builds/README.md) contém geração e versionamento. Pode consumir recursos e alterar saídas.
- [unreal/](unreal/) inclui rotinas que acionam o editor. Os scripts de preparação, testes nativos e verificações por área permanecem no nível principal desta pasta para preservar chamadas existentes. Mesmo um plano de teste antigo pode gravar documentos.
- Os atalhos de execução na raiz continuam nos caminhos conhecidos. Não duplicar implementações. Para novas rotinas, usar uma subpasta por domínio em `scripts/`, descrever entradas, efeitos e saída resumida, e só adicionar à central comandos fixos revisados.

## Gerações e autoria

Opção 5 ou `pwsh -NoProfile -File scripts/Central.ps1 Geracoes` para consulta local. Com `-Gravar`, cria fichas faltantes na pasta privada ignorada e um relatório local datado. Retorno 2 indica divergências ou documentação pendente. Consulte [REG-IA-03](../docs/regulatorio/GERACOES.md) antes de alterar uma referência.

## Origens do Atlas

- `pwsh -NoProfile -File scripts/regulatorio/Conferir-Origens-Atlas.ps1` confere as 17 referências de [REG-IA-09T](../docs/regulatorio/ORIGENS-ATLAS.md). Com `-Gravar`, salva vinculos.csv em build/regulatorio. Retornos 0 para vínculos técnicos conferidos, 2 para divergência e 1 para erro. Não autoriza o pacote.
- `blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python scripts/regulatorio/preparar-editaveis-atlas.py` requer as fontes locais e o Blender 5.3. Cria as sete bases ausentes na pasta 07 e testa a reabertura dos arquivos novos. Pula arquivos já existentes. Retorno 0 em sucesso e 1 em erro de script. A conversão é automatizada e não concede autoria.

## Distribuição e lojas

Opção D ou `pwsh -NoProfile -File scripts/Central.ps1 Distribuicao`. A [REG-IA-10](../docs/regulatorio/DISTRIBUICAO.md) confere a prévia atual ou, com `-Versao nome`, o snapshot da pasta LOBO-nome. Compara por caminho e SHA-256 com o cadastro privado de testes. Sem cadastro ou sem correspondências, exigir reconciliação manual. Leitura local por padrão. Com `-Gravar`, cria distribuicao.json em build/regulatorio/REG-IA-10-*. Retorna 2 para revisão obrigatória e 1 para falha. Não abre o pacote final, não autoriza envio e não publica.

## Entrada de ativos

Opção E ou `pwsh -NoProfile -File scripts/Central.ps1 Entradas`. A [REG-IA-09](../docs/regulatorio/ENTRADAS.md) compara o conteúdo previsto com a referência r18 e registros privados. Leitura por padrão. Com `-Gravar`, salva relatório e lista de pendências em build/regulatorio. Retornos 0 para entrada interna sem impedimento, 2 para revisão e 1 para erro. O número de experimentais aguardando resultado é independente dos impedimentos. Encerrar os ensaios na tabela privada conforme a REG-IA-09. Sem permissão de distribuição. O teste `pwsh -NoProfile -File scripts/regulatorio/Testar-Entradas.ps1` usa e remove uma pasta temporária fictícia. Retorna 0 em sucesso e 1 em falha.

## Identidade visual e tipografia

Opção V ou `pwsh -NoProfile -File scripts/Central.ps1 Visual`. Compara o recorte [REG-IA-08](../docs/regulatorio/VISUAL.md) com a r18. Aceita `-Versao nome` para outra pasta LOBO compatível e `-Gravar` para gerar visual.csv e versao.txt em build/regulatorio. Requer APK com OBB integrado, Windows, snapshot e manifesto locais. Somente leitura por padrão. Retorno 2 sinaliza revisão humana e inspeção separada dos PAKs, inclusive com hashes iguais. Retorno 1 indica falha ou inconsistência impeditiva.

## Áudio, vídeos e créditos

Opção 9 ou `pwsh -NoProfile -File scripts/Central.ps1 Midia` para comparar arquivos e créditos locais com a referência [REG-IA-07](../docs/regulatorio/MIDIA.md). Use `-Gravar` para salvar o inventário e divergências em build/regulatorio. Sem rede ou alteração da referência. Retorna 2 enquanto a prévia externa ou direitos estiverem em revisão, inclusive quando a parte técnica confere. Falha de execução retorna 1.

## Autoria por versão 3D

Opção 8 ou `pwsh -NoProfile -File scripts/Central.ps1 Autoria` para conferir a pasta 07 em leitura. Com `-Gravar`, cria apenas as fichas privadas ausentes e um relatório local com caminho, SHA-256, geração, último commit e estado. Retornos 0 para fichas documentadas, 2 para revisão e 1 para falha. Consulte [REG-IA-06](../docs/regulatorio/AUTORIA.md). O teste `pwsh -NoProfile -File scripts/regulatorio/Testar-Autoria.ps1` cria e remove um repositório temporário com dados fictícios. Retorna 0 em sucesso e 1 em falha.

## Backup de fontes e fichas

Opção 6 ou `pwsh -NoProfile -File scripts/Central.ps1 Backup` para verificar a última cópia privada. Com `-Gravar`, cria e verifica um ZIP local da pasta 07 e das fichas privadas de geração e autoria. Não enviar a terceiros. Para restaurar com isolamento, consultar [REG-IA-05](../docs/regulatorio/RECUPERACAO.md).

## Prevenção de referências indevidas

Opção 7 ou `pwsh -NoProfile -File scripts/Central.ps1 Prevencao` para triagem geral. Antes de gerar, examine o TXT privado com `-Rascunho nome.txt`. Acrescente `-Gravar` para guardar o relatório local sem o texto. [Procedimento e limites do REG-IA-04](../docs/regulatorio/PREVENCAO.md).

## Procedimento econômico

Consulte o resumo correspondente à tarefa e à revisão. Reutilize-o somente se as entradas continuarem válidas. Abra os registros divergentes ou o primeiro erro antes de ler arquivos extensos. Não envie evidências privadas, credenciais, dados de usuários ou logs brutos. A central não recebe comandos livres e não chama builds, editor, deploy, rede ou publicação. Use uma cópia confiável do projeto e confira mudanças nos scripts antes de executá-los. A central não isola código de terceiros.

## Commit local econômico

### Revisão documental antes do commit

1. Conferir a seleção existente e o resumo das alterações. Associar cada mudança às frentes afetadas e ler somente os trechos pertinentes.
2. Para entregas e correções, atualizar os registros vivos de prioridade, estado e pendências em `docs/projeto/`. Registrar testes, limites e aceites por ambiente em `VALIDACOES-P1-P2.md` quando aplicável. Separar implementação, validação técnica e aceite do jogador.
3. Se mudar o uso, atualizar instruções, exemplos e automações. Se mudar conteúdo, regra ou ativo, conferir diretrizes, inventários, procedência e registros regulatórios pertinentes. Preservar relatórios históricos e documentos recebidos. Manter evidências privadas fora do Git.
4. Rever `medicao.csv` e `ciclo.json` somente com novas evidências de avanço ou versão. Nunca elevar a nota ou alterar o estágio só porque houve commit.
5. Incluir na seleção os documentos revisados. Reutilizar verificações válidas. Se não houver impacto documental, evitar alterações artificiais.

Selecione somente o escopo revisado com `git add -- caminho1 caminho2`. Verifique antes se já existe uma seleção de outra tarefa. As caixas marcadas no GitHub Desktop podem não estar no índice do Git.

- Conferir sem criar commit — `pwsh -NoProfile -File scripts/git/Commit.ps1`
- Conferir e gravar em uma chamada — `pwsh -NoProfile -File scripts/git/Commit.ps1 -Mensagem "Resumo da alteração" -Gravar`

A consulta é somente leitura e sinaliza painéis divergentes. Com `-Gravar`, o atalho sincroniza os painéis antes do commit e acrescenta apenas as saídas automáticas necessárias. Se uma saída a regenerar tiver edição fora da seleção, a rotina para antes da escrita para preservar essa edição. O atalho usa as fontes do índice, mantém os hooks, confere caminhos e espaços e não executa push ou builds. Retorno 0 indica sucesso e 1 pede revisão. A checagem não substitui a revisão de conteúdo, segredos, licenças ou testes da tarefa.

## Caminhos portáveis no Windows

Use a opção **4** do menu ou `pwsh -NoProfile -File scripts/Central.ps1 Caminhos`. A consulta é local e inclui o índice Git, os arquivos novos não ignorados e os arquivos em entregas, inclusive os locais. Nenhum arquivo é enviado ou renomeado automaticamente. O verificador limita o resumo aos oito primeiros problemas.

- Limites internos de 150 caracteres desde a raiz do repositório e 240 incluindo o destino, o separador e a pasta extraída. Use um destino de até 89 caracteres para conservar a margem inteira. A meta para novos arquivos é 120 relativos. Evite nomes reservados pelo Windows, colisões de maiúsculas e minúsculas, pontos ou espaços finais e caracteres inválidos.
- Prefira `Personagens/<nome>/<variante>/<nome>-v02.fbx` e `<nome>-v02.jpg`. Use identificadores curtos e estáveis, por exemplo `parte-03-cor.jpg`. Guarde o identificador de origem e o nome recebido no inventário. Evite repetir pastas e transportar descrições inteiras ou UUIDs para nomes novos.
- Mantenha os arquivos originais recuperáveis. Se apenas uma mudança de pasta resolver o problema, preserve os vínculos internos, inclusive a pasta .fbm. Ao mudar uma imagem, corrija as referências, reimporte e confira materiais, rig e animações. Faça mudanças de assets internos da Unreal pelo editor. Preserve as regras de exclusão de materiais privados e confira o Git LFS.
- Para simular uma pasta de extração, use `pwsh -NoProfile -File scripts/git/Conferir-Caminhos.ps1 -Destino 'C:\Jogos\LOBO'`. Informe a pasta raiz final, incluindo a pasta adicional criada pelo descompactador. Os limites não cobrem automaticamente diretórios gerados em build, caches, versões antigas ou qualquer destino arbitrariamente longo.
- Em cada clone confiável, execute uma vez `pwsh -NoProfile -File scripts/git/Instalar-Verificacao.ps1`. O instalador copia a regra local de comprimento para pre-commit e preserva os hooks LFS. Se já houver outro pre-commit ou core.hooksPath, interrompe sem substituí-lo. O hook usa o índice do Git. O menu faz também as verificações de nomes e entregas locais. O gerador de versões em um clone Git executa a verificação do projeto antes de preparar o pacote.

## Formações e acessibilidade · P2-03

- \`pwsh -NoProfile -File scripts/testar-inspecao-arena.ps1 -Formacoes\` usa o Visual Studio e roda oito suítes locais. Confere a escala, a projeção, o toque e o espaço de uma a cinco linhas com e sem Especial. O registro fica em \`build/qa-p2/formacoes/resultado.log\`. Escolha uma única opção por execução para preservar os relatórios anteriores.
- \`pwsh -NoProfile -File scripts/unreal/Capturar-Arena.ps1 -Caso Formacoes\` usa o editor UE 5.8 atualizado em perfil isolado, com alto contraste e Movimento Reduzido. Gera imagens e logs em \`Saved/FormationQA/<rodada>/<formato>\` no projeto da Unreal. Verifica contagem, limites dos alvos e toque simulado no centro de cada marcador. A opção \`-Formato Retrato\` inclui 450 × 800 e 360 × 772. A opção \`-Formato Paisagem\` usa 1024 × 576. Por padrão executa os três tamanhos.
- \`pwsh -NoProfile -File scripts/unreal/Testar-Lab-P1.ps1 -Visoes -RetratoAlto\` confere a projeção e a abertura de Itens no Clássico com movimento normal. Acrescente `-Acessibilidade` para testar alto contraste, margens simuladas e ausência de avanço com Movimento Reduzido. Consulte \`build/qa-p1/teste-*/ensaio.log\` e as capturas. Use \`-Engine\` para indicar outra instalação da mesma Unreal nos dois ensaios do editor.
- Os ensaios retornam erro se uma medida sair dos limites. Revise a imagem indicada. As medidas usam aproximações do corpo e o centro de cada alvo. A legibilidade e a área física do toque ainda exigem conferência no aparelho. Nenhum comando empacota o jogo.

## Itens do Obsidian

`pwsh -NoProfile -File scripts/conteudo/Itens-Obsidian.ps1 -Cofre "CAMINHO_DO_COFRE"` valida os arquivos Markdown diretamente em `Jogo/Itens`. Use uma nota por ID, com os quatro campos simples abaixo no início. Exemplo fictício para copiar, com uma ficha fictícia em `Livros/Personagens/Teste.md` contendo a seção `## Acessórios e Equipamentos`. Títulos anteriores de vestimentas e acessórios são aceitos.

```yaml
---
id_item: PIN_01
origem_canonica: "Obra de teste, capítulo 1"
modo_alvo: cosmetico_ponte
portador: "[[Teste]]"
---
```

Modos aceitos são `padrao`, `classico` e `cosmetico_ponte`. A descrição livre fica após o cabeçalho. O script lê somente os campos de entrada e procura a seção na ficha. A origem informada exige revisão editorial. O indicador catalogado compara IDs exatos com itens clássicos e conjuntos do Padrão. Um ID novo pede mapeamento posterior.

Com `-Gravar`, substitui apenas `build/qa-p2/obsidian/itens.json` após validar todo o lote. Não altera o cofre, o save nem o catálogo. Retorno 0 indica sucesso, 1 indica erro e 2 indica falta de notas. Em falha ou ausência, uma exportação anterior permanece antiga. Para testar sem o cofre, use `pwsh -NoProfile -File scripts/conteudo/Testar-Itens-Obsidian.ps1`. O teste cria e remove notas fictícias temporárias e retorna 0 em sucesso ou 1 em erro.

### Consulta de filas e validações

O comando `pwsh -NoProfile -File scripts/Central.ps1 Paineis` verifica a fila, os tamanhos planejados e o índice de testes. Edite os estados e o esforço na tabela da P2. Marque cada aceite apenas na lista do aparelho correspondente em [Validações](../docs/projeto/VALIDACOES-P1-P2.md). Use títulos de quarto nível com PC, Pixel ou S23, seguidos de ponto médio e assunto. Execute novamente com `-Gravar` para recalcular os totais e atalhos. Nenhum aceite é marcado pela rotina.

## Diagnóstico de chefes

Na raiz, use PowerShell 7.3 ou superior com Blender instalado. O perfil disponível é [Kouryshuu](unreal/chefes/Kouryshuu.json). Para outro chefe, cadastrar um perfil com as partes e os mapas esperados. A rotina pressupõe os nomes de peças estáticas e a estrutura de pastas do projeto.

```powershell
pwsh -NoProfile -File scripts/unreal/Validar-Chefe.ps1 -Personagem Kouryshuu -Unreal
```

- Sem opções adicionais, o Blender executa em segundo plano com inicialização limpa, acesso online e execução automática de scripts da cena desativados. Usar somente arquivos do projeto de origem verificada. Conferir versão e permissões antes de novos ensaios. O script inspeciona as fontes, verifica os arquivos de conteúdo contra a r18 e confere os parâmetros da vitrine.
- `-Unreal` acrescenta leitura de limites e materiais pelo editor sem janela. Usar `-Blender` para informar o executável e `-Engine` para a pasta da Unreal. Os originais não são salvos. O editor pode atualizar caches locais. Sem importação, pacote ou serviço externo.
- Para economizar tempo, remova `-Unreal` e use `-Referencia "caminho/do/relatorio.json"` de uma execução local com o editor. O script reaproveita as medidas apenas se os hashes dos ativos coincidirem. Se mudarem, execute novamente com `-Unreal`. A referência não é sobrescrita.
- Saída em `build/qa-p2/chefes/<personagem>/<execução>/`, com resumo, JSON e logs. Código 0 significa que o recorte não apresentou divergências, 1 indica falha e 2 pede revisão. Para a [P2-05A](../docs/projeto/PRIORIDADE-2.md#p2-05a--diagnóstico-do-kouryshuu), espera-se 2 enquanto a cauda do FBX anterior divergir do Blender.
- O diagnóstico compara posições de vértices em ambos os sentidos, contagem de triângulos, vínculos de imagem, UVs colapsadas e presença de ossos e ações. Na Unreal compara limites das peças sob uma transformação de eixos comum. Não certifica topologia idêntica, aparência, deformações durante ataques, autoria ou permissão de distribuição.

### Rig de ensaio do Kouryshuu

Na raiz, com Blender 5.3 e permissão interna registrada para a versão de origem, repetir a conferência da v01 sem salvar alterações.

```powershell
& 'D:/Games_Steam/steamapps/common/Blender/blender.exe' -b --factory-startup --disable-autoexec --offline-mode --python-exit-code 1 --python scripts/unreal/preparar-rig-chefe.py -- 1
```

Sem o sufixo `-- 1`, gera a próxima cópia em `Kouryshuu-pve/Rig/`. Registrar cada derivado antes de usá-lo. A automação verifica a assinatura da fonte, os pesos na geração, o retorno à base, os pés e a deformação em poses isoladas. Abaixo de Z 0,35 há 12 faces da cauda em contato com o corpo original. O ensaio de −2° em X local de cauda_4 elimina esses contatos sem alterar o repouso salvo. Conferir o ciclo completo na 05C.

### Repouso do Kouryshuu

Revalidar a cópia de ensaio em `Kouryshuu-pve/Rig/Kouryshuu_Repouso_v01.blend` sem gravar.

```powershell
& 'D:/Games_Steam/steamapps/common/Blender/blender.exe' -b --factory-startup --disable-autoexec --offline-mode --python-exit-code 1 --python scripts/unreal/repouso-chefe.py
```

Para reconstruir a partir do rig v01 autorizado, acrescentar `-- gravar`. Recusa sobrescrita. A análise mede pés, arestas, interseções da região inferior da cauda com o corpo e continuidade de 1 a 121. Reproduzir apenas 1 a 120 para evitar duplicar a pose inicial. Uso interno, sem exportação.

### Primeiro ataque do Kouryshuu

Na raiz, validar o arquivo interno `Kouryshuu-pve/Rig/Kouryshuu_Ataque_v01.blend` e gerar o vídeo de conferência em `build/qa-p2/rig/ataque/Kouryshuu-Garra.mp4`. A segunda vista reproduz o golpe a meia velocidade. As câmeras são temporárias.

```powershell
& 'D:/Games_Steam/steamapps/common/Blender/blender.exe' -b --factory-startup --disable-autoexec --offline-mode --python-exit-code 1 --python scripts/unreal/ataque-chefe.py -- previa
```

Omitir `-- previa` para validar sem renderizar. Usar `-- ensaio` para reconstruir em memória a partir do Repouso_v01 autorizado ou `-- gravar` para criar a cópia se ainda não existir. A rotina acrescenta os ossos do braço livre, ajusta pesos e mede os dois movimentos. Confere a região inferior da cauda, os pés, a deformação das arestas, a garra contra a região central, o alcance e a volta à pose inicial. A animação dura 1,4 s entre os quadros 1 e 43 a 30 fps. A sincronização com o alvo depende da integração na Unreal.

### Ensaio da garra na Unreal

A P2-05E usa o Editor de desenvolvimento em Windows, sem empacotar. Os seis arquivos de `Content/Characters/Ensaios/Kouryshuu/` são exclusivos do ensaio. A vitrine, o modo com movimento reduzido e os executáveis independentes continuam com as peças estáticas.

- Com o módulo do Editor atualizado e as versões conferidas na REG-IA-09, rodar `pwsh -NoProfile -File scripts/unreal/Testar-Chefe.ps1`. Repetir com `-Retrato` para 450 × 800. A execução exige quatro PNGs por vista em `build/qa-p2/rig/arena-*/`. Inspecionar orientação, alcance e retorno. Retrato no PC não valida o Android.
- Apenas para reconstrução sem ativos instalados, `pwsh -NoProfile -File scripts/unreal/Importar-Chefe.ps1` verifica o destino. Com `-Gravar`, exporta o Ataque_v01 autorizado, importa malha, esqueleto e duas sequências, usando duas cópias dos materiais da vitrine para malha esquelética. Registrar os novos hashes antes de testar. Nunca substituir importações existentes automaticamente.
- O ponto de contato da garra usa 0,4 s do clipe no instante da ação aceita. A verificação visual não substitui o aceite humano ou autoriza distribuição.

### Regressão P2-06

`pwsh -NoProfile -File scripts/testar-integracao-tutoriais.ps1 -Pve06 -Sintaxe` verifica cinco suítes em C++20 sem gerar executáveis. Para executar os seis laboratórios quando autorizada a compilação dos testes, retirar `-Sintaxe`. O núcleo é compilado uma vez e os resultados ficam em `build/qa-p2/pve06/`, separados do relatório de tutoriais. O retorno visual ao Terminal exige verificação na Unreal.

### Resultado e retorno dos laboratórios

Com o módulo do Editor atualizado, `pwsh -NoProfile -File scripts/unreal/Testar-Resultados.ps1` simula a origem na página 2 do Terminal. Executa Pontuação em paisagem e Sobrevivência em retrato, consulta duas vezes o painel de resultado e exige um único recibo da tentativa e retorno à mesma página. Inspecionar `Saved/resultado.png` em cada pasta de `build/qa-p2/pve06/`. Os comandos são simulados. A verificação não cobre toque físico nem a navegação de ida.

### Movimentos compartilhados

Para reproduzir a investigação da P2-08C após a triagem, executar na raiz `blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python scripts/unreal/investigar-contatos.py`. Ensaio específico dos quatro alertas originais. Grava contatos.json, polegar.json (projeções de polegar e indicador e variações angulares em graus), ensaio-ombro.json e ombro.png em build/qa-p2/pve08/triagem. Na imagem, original à esquerda e candidata à direita. A cor identifica a região por influência óssea. Não importar os quadros globais diretamente como clipe. Recalibrar após mudanças de malha ou movimento.

**Triagem P2-08C.** Na raiz, com PowerShell 7.3+ e Blender, execute `pwsh -NoProfile -File scripts/Central.ps1 Personagens` (atalho para `scripts/unreal/Triagem-Personagens.ps1`). Trabalha sem janela sobre exportações locais. Retorno 0 significa sem alerta no recorte medido, 2 pede revisão e 1 indica erro. Em caso de falha descarte a rodada, inclusive pranchas parciais. Consulte `build/qa-p2/pve08/triagem/relatorio.md`, `relatorio.json` e os PNGs ao lado. Lê a hierarquia de todo o catálogo. Malha sem perfil não recebe aprovação. Não empacota o jogo.

Para corridas, execute `pwsh -NoProfile -File scripts/Central.ps1 Movimento`. Usa Python do Blender 5.3 com NumPy, sem interface. Para outro ambiente use `scripts/unreal/Movimento.ps1 -Python <caminho>`. Requer os arquivos locais GibV02.json e LoboJovem.json em `build/qa-p1` e JackkySmart.json e ombro/LoboJovem.json em `build/qa-p2/pve08`. Reexporte após alterar malha, rig ou clipe. A data do clipe é conferida para Gib e Jovem, e o Jackky é um ensaio independente. Consulte `movimento.md` e `movimento.json` em `build/qa-p2/pve08`. Retorno 0 sem alertas nas 33 poses comuns, 2 para revisão e 1 invalida a rodada. A triagem assume Z vertical e passada em Y. O apoio estimado não mede o contato real com o piso da arena.

### Transferência de corrida entre esqueletos

Execute `pwsh -NoProfile -File scripts/Central.ps1 Transferir` para o ensaio interno Gib V2 → Jovem Lobo. O atalho usa Blender 5.3 em segundo plano. Para outra instalação use `scripts/unreal/Transferir.ps1 -Blender <caminho>`. Requer rigs.json da P2-08A e as exportações GibV02.json e LoboJovem.json da P1. O perfil confere os hashes dos três ativos de entrada e das duas exportações. Se mudarem, rever a entrada, a hierarquia, as proporções e o perfil antes de trocar a referência.

Grava apenas em `build/qa-p2/pve08`. Consulte `gib-jovem/relatorio.json`, `poses.json` (transformações globais em cm, quaternions XYZW, escala) e `poses.png`. Retorno 0 sem alerta no recorte medido, 2 para revisão, 1 para falha com descarte da rodada. O relatório compara contatos antes e depois da abertura do ombro. A prancha centraliza cada pose. O enquadramento é estimado separadamente. Sem importação no Atlas, autorização de distribuição ou aprovação artística automática.

### Pranchas da marcha do Jackky

Depois de Laboratorio, use `pwsh -NoProfile -File scripts/Central.ps1 Marcha -Lab lab-AAAAMMDD-HHMMSS` com o nome da pasta gerada. Para outra instalação use `scripts/unreal/Marcha.ps1 -Lab <nome> -Engine <pasta da UE 5.8>`. A Unreal usa a GPU em segundo plano. A primeira compilação de materiais pode levar alguns minutos.

Em `marcha/` dentro do laboratório, as pranchas `vista-0.png`, `vista-1.png` e `vista-2.png` comparam frente e dois ângulos laterais. Uma amostra do repouso e nove por movimento, de 0 a 100% do tempo de cada clipe. O retorno 0 confirma arquivos novos e pelo menos três poses distintas de mãos e pés por clipe móvel, com variação da silhueta em cada vista. A rotina habilita e salva o suporte a formas animadas no material apenas da cópia isolada. Diferenças de pixels podem vir da iluminação. Conferir manualmente se a pose muda, se as mãos estão livres e se o tecido acompanha a marcha. Em caso de erro, desconsidere as pranchas anteriores e consulte `marcha.log`. Repetir substitui as imagens do laboratório selecionado.

### Laboratório do Jackky na Unreal

Após `Central.ps1 Clipes`, execute `pwsh -NoProfile -File scripts/Central.ps1 Laboratorio` (ou `scripts/unreal/Laboratorio.ps1 -Engine <pasta da UE 5.8>`). Requer a exportação original em `build/qa-p1/JackkySmart.json`, a prévia J e os clipes K correspondentes. Cria uma pasta nova em `build/qa-p2/pve08/lab-AAAAMMDD-HHMMSS` e copia apenas a malha Smart, esqueleto, material, textura e sequência de referência. Usa duas sessões da Unreal em segundo plano, sem renderizar ou empacotar.

- Saída 0 após importar e reabrir. Consulte `retorno.json` para tempos, erros máximos e tolerâncias. Em caso de erro, descarte o ensaio incompleto e consulte `importar.log` e `conferir.log` na mesma pasta. Cada execução preserva ensaios anteriores.
- Para revisão visual abra o `JackkyLab.uproject` indicado no fim da execução. Em `Content/Ensaio`, abra as sequências `AN_Jackky_*` com a malha `SK_Jackky_Ensaio`. Compare Idle → Start → Run → Stop e Idle → WalkStart → Walk → WalkStop. Confira mãos, pulsos, apoios e barra do casaco. As sequências são independentes. A malha sem animação não aplica a curva constante BarraBase.
- Somente teste interno. A duração efetiva é a duração bruta dividida por Rate Scale. Preservar a taxa nativa do modelo de animação evita problemas de reamostragem. Não migrar a cópia para o jogo nem substituir o esqueleto original.

Para comparar duas rodadas, use `pwsh -NoProfile -File scripts/unreal/Comparar-Marcha.ps1 -Antes lab-AAAAMMDD-HHMMSS -Depois lab-AAAAMMDD-HHMMSS` com os nomes de dois laboratórios aprovados pela conferência L e capturados pela Marcha. A prancha `marcha/comparacao.png` no segundo laboratório mostra repouso, caminhada, corrida e frenagem, nessa ordem. Compare com o mesmo enquadramento.

A P2-08N também gera cor e normais em repouso. A comparação avisa se aumentou a quantidade de pixels claros na área do cotovelo direito (câmera frontal fixa de 640 × 640, X 261–282 e Y 256–276, canais acima de 110). Recalibre se mudar o modelo, a luz ou a câmera. Laboratorio ajusta o brilho dos tons escuros apenas no material da cópia. O identificador do pacote de clipes não inclui o material.

### Clipes locais do Jackky

Após a prévia J passar na Central Postura, use `pwsh -NoProfile -File scripts/Central.ps1 Clipes` ou `scripts/unreal/Clipes.ps1 -Blender <caminho>`. Reabre o Blender em lote sem executar scripts embutidos. Saída 0 para reconstrução conferida, 1 para erro (descartar resultados anteriores). Gera `clipes.json` e `relatorio.json` em `build/qa-p2/pve08/jackky-clipes`. Somente teste interno.

O pacote intermediário depende do JackkySmart.json de jackky-passos identificado pelo hash. Usar os primeiros vértices correspondentes à quantidade de pesos, na mesma ordem do LOD0 exportado. Somar base_offset e as formas ponderadas por cloth nos índices vertices antes da deformação pelos ossos. Transformações locais em cm, quaterniões XYZW e escala preservada. O índice de pai da raiz é -1. Os tempos das amostras são uniformes entre zero e seconds, inclusive. Não importar diretamente no jogo. Conferir índices, escala, curvas e interpolação em cópia no Editor antes de integrar.

### Postura e casaco do Jackky

Desde a P2-08N, Postura inclui o perfil local de manga e dedos em `manga.py`. A chave `sleeve` do relatório compara o pico e a soma de sinais de inversão da superfície antes e depois da redistribuição de pesos na mesma postura. É uma triagem local. Um sinal isolado exige inspeção visual e não prova que exista um furo. As verificações de volume, punhos, contatos e emendas seguem independentes. O ensaio bloqueia flexão adicional para fora da palma. O perfil usa índices específicos da malha Smart verificada por hash.

Execute `pwsh -NoProfile -File scripts/Central.ps1 Postura` com as entradas de Repouso. Para outro Blender use `scripts/unreal/Transferir.ps1 -Postura -Blender <caminho>`. A P2-08J grava em `build/qa-p2/pve08/jackky-passos` e preserva a prévia anterior. A rotina gera poses, relatório e prancha. Com retorno 0 gera também `Jackky-Postura.blend`, prévia geométrica para tocar com Espaço. A Central reabre a prévia em lote e mede os retornos. Para repetir só essa etapa use `pwsh -NoProfile -File scripts/unreal/Conferir-Postura.ps1` (0 sucesso, 1 erro, logs ao lado da prévia). Salve edições em outra pasta antes de repetir. Retorno 2 exige revisão. Em caso de erro ou revisão descarte prévias antigas. Nenhum arquivo do jogo é substituído.

- `postura_corpo.py` mede os eixos do corpo a partir dos ombros, cabeça e quadril. Usa direção do polegar e indicador, normal da palma, ângulos de punho, cotovelo e joelho, comprimentos e variação entre poses. Repouso neutro aceita abertura para o figurino. Caminhada e corrida exigem oscilação e oposição entre braços e pernas. Transições admitem redução da amplitude. Não aplicar o perfil de repouso a gestos, armas ou poses de combate.
- São limites experimentais para triagem. O giro do indicador acima de 720°/s e o desvio do punho acima de 38° pedem inspeção. Não inferir lesão ou inversão apenas por uma projeção. O perfil exige os marcos dos dedos e ossos das famílias de 65 e 80 ossos. A Central também roda a verificação em Movimento nas 33 poses comuns. A seção `wrists` separa velocidade angular da mão na arena e giro relativo ao antebraço, normalizando as rotações para retirar o efeito da escala. Só há correção calibrada para o Jackky do ensaio.
- O tecido acompanha uma curva de abertura antes da deformação pelos ossos. A prévia usa a geometria avaliada. A marcha usa pernas resolvidas por cinemática inversa. O relatório mede o ciclo a velocidade constante e o avanço durante contato nas transições. A verificação intermediária cobre o ponto médio linear de cada intervalo para o tecido e as mãos, além da altura da sola na marcha. Não simula a interpolação esquelética da Unreal. Os arquivos de pose sozinhos não reproduzem a barra dinâmica. Ao integrar, reproduzir a curva e repetir verificações de contato e fluidez no destino.

### Parada do Jackky

Execute `pwsh -NoProfile -File scripts/Central.ps1 Repouso` com Blender 5.3, as exportações JackkySmart.json da P1 e do ensaio P2-08D e o rigs.json da P2-08A. O perfil verifica as duas exportações por hash. Para outra instalação, use `scripts/unreal/Transferir.ps1 -Repouso -Blender <caminho>`. A rotina grava em `build/qa-p2/pve08/jackky-repouso` a cópia JackkySmart.json, poses.json, poses.png e relatorio.json. Retornos 0 sem alerta nas medidas, 2 revisão e 1 falha. Não importa ativos. A prancha centralizada não mede deslocamento. Avaliar o tecido em repouso separadamente.

### Proteção antes de reimportar personagens

1. Salve as edições e interrompa gravações na Unreal. Execute `pwsh -NoProfile -File scripts/Central.ps1 Reimportacao -Gravar`. Guarde o ID retornado. A cópia local de `Content/Characters` e seu manifesto SHA-256 ficam em `build/qa-p2/pve08/protecao/<ID>`. Conteúdo idêntico reutiliza a cópia verificada. Preserve à parte os editáveis e uma cópia durável antes de limpar build.
2. Trabalhe em uma duplicata isolada. Compare com `pwsh -NoProfile -File scripts/Central.ps1 Reimportacao -Referencia ID -Candidato "caminho/Content/Characters"`, substituindo ID e caminho. Sem `-Candidato`, confere a pasta do projeto. Use a pasta inteira. O relatório JSON fica ao lado da cópia.
3. Retorno 0 indica igualdade binária, 1 interrompe por erro e 2 exige revisar inclusões, alterações e ausências. Em caso de divergência, mantenha os originais até reexportar as poses e conferir materiais, contatos, gestos e corrida pelos procedimentos aplicáveis. Para recuperação, com o Editor fechado, recupere o conjunto afetado da cópia verificada em uma duplicata e confira novamente antes de substituir qualquer arquivo.

O comando não intercepta a Unreal, não promove nem restaura ativos automaticamente. Dependências externas a Characters e fontes Blender ficam fora do recorte. Igualdade binária não concede aceite visual ou liberação para distribuição.


- Na primeira execução ou após mudar ativos, atualizar `Mapear-Rigs.ps1`, `Conferir-Atlas-P1.ps1` (exporta as poses de Gib, Jackky e Jovem Lobo) e `Exportar-Contatos.ps1` (IgorLivre e Kouryshuu), todos em `scripts/unreal/`. Não rodar exportações ao mesmo tempo que a triagem. Regerar o ensaio opcional do Jackky se presente e desatualizado. Datas locais são uma triagem, renovar após restaurações ou cópias.
- As pranchas centralizam poses de frente, perfil e costas. Usar a lista de quadros desde zero para interpretar as colunas. A seleção limita a quatro amostras por clipe. O relatório completo preserva todos os alertas.
- Em cada corrida mapeada, testar cotovelo, indicador, polegar, oposição de braço e perna e alternância de altura dos pés. Convenção +Y à frente, Z vertical. Sinal lateral é indício, especialmente com mãos giradas. Controles artificiais de inversão, passada e interseção são executados antes dos modelos.
- Para mãos e cauda, comparar triângulos da região com os do restante da malha, excluindo o próprio braço ou a cadeia da cauda. Registrar interseções na referência e nas poses, faces que ligam diretamente as duas regiões e vértices com influência de ambas acima de 20%. Conferir no editável se há bolso, manga, pele ou acessório preso antes de separar ilhas ou redistribuir pesos. Preservar costuras e encaixes intencionais.
- A raiz da cauda fica fora da região testada. A análise por ossos não distingue todo tecido nem detecta uma peça inteiramente fundida com os mesmos pesos. Exige regiões próprias para esses casos. Sem correção automática, aceite artístico ou liberação para distribuição.

Ensaio P2-08B após Mapear-Rigs e exportação atual de JackkySmart.json e LoboJovem.json em build/qa-p1 pelo exportar-malhas-atlas.py. A partir da raiz, execute `blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python scripts/unreal/ensaiar-corrida.py`. Regenera JackkySmart.json, resultado.json, Jackky-Barra.blend e barra.png em build/qa-p2/pve08. Salve edições separadamente. O Blend reproduz a pele por poses amostradas, sem material ou rig de produção. A triagem depende da topologia atual. O ensaio também testa barra contra pernas, botas e cauda.

P2-08D · Executar corrida-jovem.py no Editor com os mesmos plugins da exportação de contatos. Cria uma cópia se ausente, sem substituir uma existente. Repetir em nova sessão e executar conferir-ombro.py no Blender em segundo plano para medir a cópia salva em 257 poses. O nome do clipe é normalizado apenas no JSON isolado de build/qa-p2/pve08/ombro. Consultar ANATOMY para alertas de orientação mesmo quando contato e margem passam.

`pwsh -NoProfile -File scripts/unreal/Mapear-Rigs.ps1` lê no Editor sem janela as malhas SK e animações AN de Content/Characters. Grava hierarquias e vínculos em `build/qa-p2/pve08/rigs.json`. Reexecutar após reimportação. A lista direct exige identidade de esqueleto. Nomes ausentes e pais divergentes são relativos à corrida do Jovem Lobo e não medem qualidade de movimento.

### Equipes e frentes

`pwsh -NoProfile -File scripts/unreal/Testar-Frentes.ps1` executa a P2-07C com o módulo atualizado do Editor do Windows, em pastas isoladas de `build/qa-p2/pve07/`. Compara a rotação local em paisagem e o especial global em retrato, a soma das ações, vitória e retorno à página 3. O roteiro usa a primeira habilidade e espera três frentes sobreviventes. As capturas exigem leitura visual e não substituem o aceite em aparelho.

`pwsh -NoProfile -File scripts/unreal/Testar-Equipes.ps1` usa o módulo atualizado do Editor no Windows. Inicia diretamente a arena em pastas isoladas, sem janela, em paisagem com fases e retrato com kit fixo. Executa a primeira habilidade, compara os PV e as ações nas duas trocas e na vitória, abre o resultado e verifica o retorno à segunda página do Monotrilho. Imagens e logs ficam em `build/qa-p2/pve07/`. Ler as capturas para avaliar a apresentação. O ensaio não cobre a entrada manual nem o Android.

`pwsh -NoProfile -File scripts/conferir-equipes.ps1` consulta o relatório da P2-06 na ordem SEQ e PAR. Compara datas locais das fontes, testes, binários e relatório e confere os totais declarados. A triagem por data não garante identidade após cópia ou restauração. Em caso de dúvida, renovar a regressão com autorização. Não compila nem executa testes.

## Hub e Terminal

- `pwsh -NoProfile -File scripts/testar-apresentacao-inicial.ps1 -Terminal` executa só os 13 grupos nativos de apresentação, incluindo aproximação e retorno a 15, 30, 60 e 120 quadros/s simulados, contingência 2D, laboratório e limites dos botões. Registra em `build/qa-p2/terminal/resultado.log` e preserva os relatórios históricos.
- `pwsh -NoProfile -File scripts/unreal/Testar-Terminal.ps1` usa o módulo atualizado do editor (opção `-Engine`) em duas sessões sem janela com perfis separados em `build/qa-p2/terminal/`. Inicia no destino Terminal, testa bloqueio de toque antecipado, avança a câmera ao fim e simula Monotrilho → laboratório → bilhetes → Hub e reentrada com Movimento Reduzido. Não mede fluidez nem valida a seleção inicial do prédio. Ambos os comandos retornam 0 em sucesso e código diferente de zero em falha. Não geram pacote.

## Simulação de combate

Execute na raiz `pwsh -NoProfile -File scripts/testar-inspecao-arena.ps1 -Balanceamento` com Visual Studio C++ instalado. Roda testes nativos de inventário, save, Clássico e [balanceamento](../docs/projeto/PRIORIDADE-2.md#p2-04d--simulação-de-combate) sem abrir o editor ou empacotar o jogo. Consulte `build/qa-p2/balanceamento/resultado.log` para os limites BEST. Use `cenarios.csv` da mesma pasta somente após sucesso. Cada linha indica modo, tamanho da equipe, equipamento, PV e ataque do adversário, cura habilitada, vitória, ações naturais e extras por equipe, curas e ações por aliado. Flags usam 1 para sim e 0 para não.

A opção de balanceamento exige 202 registros em `cenarios.csv`, 18 em `fases.csv` e 47 em `progressao.csv`. O relatório de fases mostra limite de curas por aliado, ações do grupo e golpes inimigos por fase, curas usadas, PV restantes do chefe e SP consumidos. Vitória 0 com chefe vivo pode indicar derrota ou fim do orçamento de 15 ações. Retorno 0 indica sucesso. Em falha, consulte o log e desconsidere os CSV anteriores.

Em `progressao.csv`, campos `_bp` usam pontos-base (10.000 equivalem a 100%) e ficam vazios no Clássico. `completion_pct` indica a fração do bônus testada. Compare golpes necessários (`hits_needed`), ações realizadas (`actions`) e vitória (`win`). `primary` e `secondary` medem um golpe independente contra dois alvos. `tier` identifica uma peça alternativa de bônus fixo. Veja as [hipóteses de progressão](../docs/projeto/PRIORIDADE-2.md#p2-04e--orçamento-por-evolução).

## Inventários por modo

- `pwsh -NoProfile -File scripts/testar-inspecao-arena.ps1 -Inventario` usa o Visual Studio para verificar o armazenamento em memória, saves e Clássico. Registro em `build/qa-p2/inventario/resultado.log`.
- `pwsh -NoProfile -File scripts/unreal/Testar-Inventario.ps1` usa o módulo atualizado do editor UE 5.8. Aceita `-Engine` e abre duas sessões sem janela em um perfil exclusivo em `build/qa-p2/inventario/<id>`. Antes de abrir o editor, compara os catálogos com as cópias locais e verifica IDs, velocidade e cobertura dos atributos clássicos. Confere os vínculos de cinco personagens nos dois modos do Atlas, a ausência de ficha padrão de Jackky, os registros de equipar e reabrir, o bônus, a ausência de gravação cruzada e a apresentação de um conjunto e uma arma com dados de teste em memória. Não gera pacote. Ambos retornam 0 em sucesso e código diferente de zero em falha.
