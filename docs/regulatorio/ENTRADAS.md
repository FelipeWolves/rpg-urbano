# REG-IA-09 · Entrada de ativos e destino das versões

**15/12/2026 · Controle integrado ao [gerador](../../scripts/builds/README.md).** [Governança](GOVERNANCA-IA.md) · [Política](../projeto/POLITICA-VERSIONAMENTO.md) · [Central](../../scripts/README.md)

**29/12/2026 · P2-09D · Revisão pendente.** O [gerador da poça](../../scripts/unreal/poca-praca.py) cria o grafo editável `M_HubPoca` por código assistido pelo Codex sobre o plano básico da Unreal, sem textura externa. A versão inicial `20DDE9E556FD` ficou clara demais junto ao Pub. A revisão `41AE6AC2C531` suaviza cor, contorno e transparência. Os prefixos SHA-256 identificam duas fichas privadas para um único caminho ativo. A Central registra 320 entradas, sete revisões (duas de classificação e cinco de intervenção e editável) e 39 experimentais aguardando decisão. Falta revisão humana. Distribuição bloqueada.

**29/12/2026 · P2-09C · Revisão pendente.** O [script editável](../../scripts/unreal/materiais-praca.py) alterou os grafos de pedra e água existentes em `3327f4a` por código assistido pelo Codex. Texturas e malhas originais preservadas. Prefixos SHA-256 dos materiais `M_HubPedraPraca` e `M_HubFountain_Water` após a operação, respectivamente `A3C30C3AC5AD` e `11C18291673C`. As fichas privadas registram as versões exatas e a origem automatizada. Sem intervenção substancial humana declarada ou liberação. A Central aponta 319 entradas, seis pendências de revisão (duas de classificação e quatro de intervenção e editável) e 39 experimentais aguardando decisão. Distribuição bloqueada.

**29/12/2026 · P2-08O · Somente teste interno.** A [Marcha do Jackky](../projeto/PRIORIDADE-2.md#p2-08o--marcha-no-jogo) acrescenta dez versões privadas em JackkyP208 (malha, esqueleto, material e sete sequências). Cada derivado tem registro por arquivo e SHA-256. A Central contou 319 entradas, quatro em revisão e 39 experimentais aguardando decisão. As dez adições ficam fora do empacotamento. A conferência contra a referência de 106 originais encontrou somente os dez acréscimos. O aceite de movimento e a decisão de destino seguem pendentes.

**29/12/2026 · Triagem das cinco entradas da migração.** O registro privado contém uma ficha em TesteInterno e quatro em Revisar, com versões e pareceres conferidos por SHA-256. A Central apresenta motivos resumidos, sem publicar o conteúdo privado. Resultado de 309 entradas, quatro pendências e 29 experimentais internos aguardando decisão.

- Casca e folhas. O arquivo Blender da árvore confere com a ficha de autoria. Os dois materiais conferem individualmente com cee2a4f e contêm PlazaWind. O responsável confirmou que apenas orientou e observou, sem edição manual dos materiais. Falta identificar o processo técnico e o uso de IA em cada um.
- Abertura. A alteração em startup.json aponta para o novo PNG e ajusta formato e origem. Conferidos os três campos de Identidade.ps1 (sourcePath, format e origin) e o PNG de 132 × 132. Classificação técnica sem geração de conteúdo por IA nesta alteração. O ícone tem ficha própria. Em 29/12/2026 o responsável aprovou somente os metadados da versão 6BFA556B para teste interno. A aprovação não abrange o ícone ou a distribuição.
- Ícone. O desenho manual original em PNG foi preservado em registro privado e vinculado por SHA-256 ao ícone e à abertura. O autor confirmou o uso interno e informou estilização posterior com Gemini e ChatGPT. O autor identificou falhas e selecionou os símbolos de Serpentário e Cão Maior, integrados no ChatGPT. O autor confirmou o uso de [Ophiuchus.svg](https://commons.wikimedia.org/wiki/File:Ophiuchus.svg), classificado como domínio público pelo Commons. Os dois recortes finais revisados pelo autor e a prancha de origem do glifo mitológico de Cão Maior foram preservados com SHA-256. O autor enviou os recortes diretamente ao ChatGPT, sem retoque ou arquivo em camadas nessa etapa. A revisão dos recortes está encerrada. A composição completa permanece em revisão conforme a REG-IA-09.
- Catálogo. Os 25 conjuntos provisórios foram elaborados no projeto a partir dos textos do autor. Já constavam em 2fd5d94. O JSON de trabalho em data/presentation/catalogo_equipamentos_padrao.json corresponde a e373bf2. Uso interno informado. Revisar a contribuição humana e a evidência de edição antes da decisão. A ausência de IDs no [Obsidian](../../scripts/README.md#itens-do-obsidian) é uma questão editorial, sem obrigação de recriar notas para esta versão.

O teste de regressão confirmou que uma ficha em Revisar com prova íntegra continua bloqueada. Nenhuma autorização de distribuição.

**28/12/2026 · Base Unreal 5.9 · Revisão incremental.** A corrida de ombro do Jovem Lobo está vinculada à fonte e à autorização interna já verificadas, como ensaio específico da migração. A versão de origem coincide com a referência r18. Manter separada a decisão de acabamento da P2-08D.

Os cinco pareceres técnicos privados `ue59-*` identificam por hash o ícone, seus metadados de abertura, o catálogo padrão e os materiais da casca e folhas. O autor confirmou uso interno do ícone (arte própria, Gemini e ChatGPT) e dos textos do catálogo (Obsidian com Codex). Vincular o original da arte, as notas editáveis e a revisão manual. O controle de editáveis visuais não contempla notas de texto. Verificar uma regra documental própria antes de aceitar esse tipo de fonte. Os materiais correspondem ao ajuste de vento em `cee2a4f`, com predecessores idênticos à r18. Confirmar autoria e processo de edição. Pendências mantidas antes do empacotamento. Sem autorização para distribuição.

**P2-08K · Somente teste interno.** Conversão local do ensaio P2-08J por Codex para o responsável do projeto. Mesmas fontes, sem envio. [Reconstrução verificada](../projeto/PRIORIDADE-2.md#p2-08k--conversão-local-do-jackky). Preservar o intermediário para teste no Editor, fora da distribuição.

**P2-08L · Somente teste interno.** Codex para o responsável do projeto, mesmas fontes da P2-08K. [Ensaio de importação na Unreal](../projeto/PRIORIDADE-2.md#p2-08l--jackky-em-projeto-isolado) em cópia local do Jackky Smart, identificada pelo hash do pacote de clipes no relatório. Preservar para revisão, sem envio, integração no Atlas ou liberação para distribuição.

**P2-08M · Somente teste interno.** Capturas locais por Codex para o responsável do projeto, a partir da cópia P2-08L. [Resultado da triagem](../projeto/PRIORIDADE-2.md#p2-08m--revisão-visual-do-jackky). Manter a cópia com material compatível para revisão, sem envio ou liberação.

**P2-08N · Somente teste interno.** Codex para o responsável do projeto, fontes da P2-08M. Cópia Smart com ajuste automatizado de manga, material e dedos para estudar postura, contatos e reflexos. Clipes SHA-256 `300443fe64fb2fac8cfcb01d436735780dcd2e77fa601d49d0cbcf3991b7a847`, laboratório local `lab-20261228-144821`. [Resultados e ressalvas](../projeto/PRIORIDADE-2.md#p2-08n--manga-e-dedos-do-jackky). Preservar para revisão sem envio nem distribuição.

## Situação atual

**P2-08J · Somente teste interno.** Mesmas fontes da P2-08I para a marcha do Jackky. Diagnóstico do Jovem Lobo nas cópias da P2-08E. Ensaio geométrico local por Codex para o responsável do projeto. [Medições e decisão](../projeto/PRIORIDADE-2.md#p2-08j--apoio-e-poses-intermediárias). Preservar para revisão interna sem envio ou distribuição.

**P2-08I · Somente teste interno.** Continuação do ensaio P2-08H de Jackky Smart com as mesmas fontes verificadas por hash. Codex para o responsável do projeto. Avaliar orientação de braços e mãos, marcha e caimento da barra no Blender. [Registro de postura](../projeto/PRIORIDADE-2.md#p2-08i--postura-e-caimento-do-jackky). Manter para revisão interna. Sem envio externo ou autorização de distribuição.

**P2-08H · Somente teste interno.** Codex para o responsável do projeto. Derivação local do ensaio Jackky Smart da P2-08D e pose inicial da concordância do fluxo Tripo registrado. Exportações verificadas por hash em `repouso.py`. [Resultado da frenagem](../projeto/PRIORIDADE-2.md#p2-08h--apoio-e-frenagem-do-jackky) sem alerta nas poses medidas. Manter para acabamento da barra. Sem envio externo ou distribuição.

**P2-08G · Somente teste interno.** Ensaio local Gib V2 → Jovem Lobo por Codex para o responsável do projeto. Conferir a transferência entre 65 e 80 ossos, sem envio externo. Fontes do fluxo Tripo registrado para testes internos, IDs `AN_GibV02_Run-Passada-20091ACA`, `SK_GibV02-P1-D48D14C0` e `SK_LoboJovem-P1-DEC7F37B`. Usar somente a referência da malha de destino. Saída experimental em build, excluída de distribuição. [Resultado P2-08G](../projeto/PRIORIDADE-2.md#p2-08g--corrida-entre-hierarquias-diferentes) sem alerta após ajuste local. Manter como referência interna para revisão em movimento.

**28/12/2026 · P2-08D · Somente teste interno.** A Central apontou 309 entradas, 4 revisões pendentes e 28 experimentais aguardando resultado. Às três pendências da P2-05E soma-se `Content/Characters/Lobo/Jovem/AN_LoboJovem_Run_Ombro.uasset` (SHA-256 `7411588AD81F2E66EC8C3D3B8401BC38413BBB3E7DC99ED6630D68C8A5CAC356`). Derivação automática local de AN_LoboJovem_Run do Tripo já registrado, sem novo envio. Ensaio de afastamento da mão realizado por Codex para o responsável do projeto. [Resultado e limites](../projeto/PRIORIDADE-2.md#p2-08d--corrida-e-casaco). Manter para acabamento interno e revisão de entrada. Sem aprovação de distribuição. A variante do Jackky permanece em build local.

**27/12/2026 · P2-05E.** A Central conferiu 14 avisos e 308 entradas. Há 28 versões experimentais aguardando resultado, incluindo o aceite visual das seis versões de Kouryshuu após o ensaio técnico em `Content/Characters/Ensaios/Kouryshuu/` (malha, esqueleto, repouso, garra e dois materiais). Somente teste interno. Três revisões separadas continuam pendentes antes do empacotamento, os dois materiais de árvore abaixo e `Content/Presentation/data/presentation/catalogo_equipamentos_padrao.json`. Distribuição externa bloqueada.

### Histórico da prévia anterior

**21/12/2026 · Prévia local em `cee2a4f`.** A Central conferiu 14 referências de avisos e 302 entradas. Há 22 versões experimentais aguardando registro de resultado e decisão individual e duas entradas com revisão pendente. Verificar a origem e a alteração dos materiais `Content/Hub/SceneArt/M_HubArvoreCasca.uasset` e `Content/Hub/SceneArt/M_HubArvoreFolhas.uasset` por caminho e SHA-256 antes da próxima compilação. O aceite visual do vento não resolve a revisão. Após registrar a decisão, repetir `pwsh -NoProfile -File scripts/Central.ps1 Entradas`. Distribuição externa bloqueada.

## Referência de 15/12/2026

[Conferência do Atlas](ORIGENS-ATLAS.md) · 12 importações e cinco referências internas na rodada original. Em 20/12, 14 importações e seis referências conferidas. Bases de edição disponíveis. O autor confirmou inspeção sem edição manual salva. A revisão posterior registrou o ensaio interno das 17 versões. A revisão criativa permanece aberta para distribuição.

A simulação conferiu 299 arquivos em Content e 14 avisos. O controle REG-IA-09-20261215-165158-626 encontrou zero impedimentos de entrada e 17 versões em teste interno aguardando resultado. A nova rodada não reaproveita aceites funcionais anteriores. A r18 já gerada continua disponível para testes. A verificação não altera a estimativa de progresso nem concede aceite de publicação.

| Grupo | Entradas | Conferir |
|---|---:|---|
| Jackky | 8 | Malha, esqueleto, material, textura, duas animações e dois retratos do Atlas. Separar as origens Smart e HD. |
| Gib V2 | 4 | Corrida, material, malha e textura. |
| Igor Mestiço | 4 | Material, esqueleto, malha e textura. |
| Jovem Lobo | 1 | Animação de corrida. |

O aceite da orientação frontal no Atlas continua restrito à orientação. Não comprova titularidade, intervenção manual ou qualidade das texturas e movimentos.

## Verificar sem compilar

1. Abra a opção **E** de Central.cmd ou rode `pwsh -NoProfile -File scripts/Central.ps1 Entradas`. A leitura considera também os retratos e dados sincronizados pelo gerador. Saída 0 indica ausência de pendência incremental para teste interno, 2 indica revisão e 1 indica falha.
2. Acrescente `-Gravar` para obter controle.json e, quando houver pendências, entradas.csv em uma nova pasta local de build/regulatorio. Cada linha identifica exatamente um caminho e SHA-256.
3. O gerador com `-Simular` mostra a situação sem compilar. Com `-Preparar`, cria uma cópia de trabalho e o relatório REG-IA-09.json mesmo com entradas pendentes. Esses modos não reservam versionCode. Para automação com retorno de pendência, use a Central.

## Personagens em teste interno

A [política](../projeto/POLITICA-VERSIONAMENTO.md) permite testar antes do acabamento somente com origem e uso verificados. Os mesmos requisitos valem no editor. O gerador verifica o snapshot. A abertura direta do editor exige conferência manual prévia.

1. Copiar o [cabeçalho](../../entregas/11-distribuicao-servicos-e-direitos/modelo-testes-personagens.csv) para `entregas/11-distribuicao-servicos-e-direitos/privado/testes-personagens.csv` apenas se a tabela ainda não existir. Usar UTF-8, separador vírgula e uma linha por caminho e SHA-256. A rodada original incluiu 17 versões. A P1 chegou a 19. Em 20/12, a malha, o esqueleto e o gesto do Igor elevaram o total a 22 versões em teste interno. A Central calcula o total vigente por caminho e hash. Não anexar dados pessoais ao Git.
2. Registrar ID, Arquivo, SHA256, Origem, Ferramenta, Responsavel, Objetivo e Data (AAAA-MM-DD). Fonte aponta para o original preservado em entregas/ e FonteSHA256 identifica seus bytes. Prova aponta para o parecer local em privado/evidencias/ e ProvaSHA256 protege a evidência. Usar caminhos relativos à raiz com barras normais. Documentar termos aplicáveis e autorização das entradas, incluindo imagens de terceiros. Perfil público por si só não comprova autorização.
3. Somente após verificar, preencher Permissao com Verificada, Uso com Somente teste interno e Estado com EmTeste. Resultado e DataResultado ficam em branco até o encerramento. A Central E mostra quantas versões ativas estão no conjunto previsto. A versão muda se o hash mudar. Uma prova ou fonte alterada exige revisão. O controle abrange personagens em Content/Characters e retratos T_Atlas_ em Content/UI. Não usar para cenários, sons ou outros fins.
4. Depois do teste, descrever Resultado, informar DataResultado e substituir EmTeste por Descartar, ReferenciaInterna ou Acabamento. Nenhuma decisão autoriza distribuir. O gerador recusa o arquivo encerrado se continuar no pacote. Retirar o experimental do conjunto de build e preservar o registro. Para novo ciclo na mesma versão, arquivar a ficha encerrada no histórico privado antes de abrir a nova. Não sobrescrever evidências.
5. Antes de entregar a convidados, apoiadores ou outras pessoas externas, conferir o [pacote final](../../entregas/11-distribuicao-servicos-e-direitos/CONFERENCIA-PACOTE.md) por plataforma. O gerador interno nunca libera distribuição. Nenhuma versão experimental pode permanecer na lista final.

A revisão de 15/12/2026 considerou as declarações do responsável sobre o uso das referências, as [condições do Tripo](https://www.tripo3d.ai/terms) e os [termos da OpenAI](https://openai.com/pt-BR/policies/terms-of-use/). O escopo da conferência foi o ensaio interno. A verificação das autorizações para distribuir, das versões contratuais na criação, dos planos comerciais, dos prompts e das atribuições segue separada. O registro privado descreve a natureza das evidências. O script confere dados, datas e hashes. A avaliação do conteúdo dos documentos é humana.

## Fontes complementares da migração 5.9

A Central confere oito vínculos privados para quatro versões. Em privado/fontes-ue59.csv registrar Arquivo e SHA256 da entrada, Fonte relativa ao projeto e FonteSHA256. Cada par de versão e fonte deve ser único. Preservar registros anteriores ao criar nova versão. Uma cópia ausente, alterada ou duplicada bloqueia a revisão automática. Conferir com pwsh -NoProfile -File scripts/Central.ps1 Entradas. A saída 2 indica pendências.

- Casca e folhas. O script trees.py de Saved/WindQA foi preservado como texto privado. Ele acrescenta TreePhase por instância e substitui o cálculo do vento no deslocamento dos vértices. A fórmula coincide com ambos os materiais em cee2a4f. A verificação lê os bytes sem executar o script. Isso identifica a alteração técnica, sem estabelecer autoria do material anterior ou do script.
- Ícone. Conferir desenho manual, dois recortes, prancha e PNG composto. O conjunto documenta a produção sem camadas. A revisão dos recortes permanece encerrada.
- Catálogo. Comparar o JSON de trabalho com o integrado. O histórico Git documenta a evolução dos conjuntos. Para futuras versões realmente derivadas das notas, o comando pwsh -NoProfile -File scripts/conteudo/Itens-Obsidian.ps1 -FontePadrao preserva as notas vinculadas em Markdown privado. Não executar para reconstruir retroativamente a autoria da versão atual.

Aplicar a [política de fontes](../projeto/POLITICA-VERSIONAMENTO.md#fontes-sem-camadas-e-conteúdo-provisório). Nenhum vínculo substitui a decisão humana.

## Registrar uma análise humana fora da exceção

Mantenha o registro em `entregas/11-distribuicao-servicos-e-direitos/privado/entradas.csv`, em UTF-8 separado por vírgulas. Use o cabeçalho gerado pela Central. Incorpore as linhas revisadas preservando versões anteriores. Evite duplicar o mesmo par Arquivo e SHA256. As fichas e provas ficam fora do Git e precisam de cópia privada própria.

- Preserve Arquivo e SHA256. Informe Origem, IA (Sim ou Nao), Revisor interno e Data em AAAA-MM-DD.
- Registre o parecer, a permissão para teste e a relação com os derivados conforme o [modelo](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md). Prova aponta para um arquivo em `entregas/11-distribuicao-servicos-e-direitos/privado/evidencias/`. ProvaSHA256 identifica o conteúdo. Use caminhos relativos à raiz com barras normais. Para consultar o hash, use `Get-FileHash -LiteralPath 'caminho'`.
- Para IA, informe a Intervencao humana realizada, Editavel em entregas/ e EditavelSHA256. Marque Substancial como Sim somente após revisão das alterações. Consulte a [REG-IA-06](AUTORIA.md). Um mesmo parecer pode cobrir vários derivados se identificar cada um.
- Registre Decisao como TesteInterno somente após a revisão. Revisar, ausência de prova, hash alterado ou falta do editável obrigatório impedem a entrada. O script verifica estrutura e integridade. A veracidade e a suficiência das evidências continuam sob responsabilidade humana.

## Alcance e limites

O controle é incremental. A [referência r18](../../scripts/regulatorio/referencia-r18/entradas.csv) contém 270 pares de caminho e hash do snapshot original. Arquivos idênticos sem ficha aparecem como legado. Essa comparação não prova autoria e mantém abertas as pendências anteriores. Uma ficha experimental tem precedência sobre a revisão comum. Caminhos já registrados para teste deixam de usar a exceção de legado, inclusive após troca do hash. Avisos têm conferência própria com ProbeCredits.cpp. Os dados de apresentação e demais arquivos em Content entram no controle quando novos ou alterados.

A verificação acontece antes da cópia e novamente sobre o snapshot antes da reserva do número Android e da chamada à Unreal. A geração conserva as verificações de integridade posteriores. O relatório da versão, build.json e as notas registram a restrição de uso.

Os atalhos locais geram somente Development interno. Destino ausente significa Interno por compatibilidade. Outro valor, beta-aberto ou producao bloqueia o gerador. Uma versão de beta-fechado aqui é somente para ensaio interno. Não existe liberação para lojas, convidados externos, monetização ou apoiadores neste fluxo. Mesmo com todas as fichas preenchidas, a distribuição continua bloqueada. Na [REG-IA-10](DISTRIBUICAO.md), a revisão foi concluída e a liberação para distribuição continua pendente.

O controle alcança os atalhos e Gerar-Versao.ps1. Uma cópia manual, um envio por fora ou uma compilação direta na Unreal ficam fora do alcance desses scripts. Código, dependências, termos comerciais e conteúdo dos pacotes continuam nas verificações específicas. Não substituir uma auditoria por um retorno 0 da Central.

### BIB-HD-01 · Somente teste interno

Felipe confirmou nesta sessão a conta Tripo 3.5, referências próprias ou autorizadas, permissão do plano para teste interno e extensão excepcional do regime de teste à Biblioteca. [Matriz e mapas](bib-hd.csv) em Edificios/BIB. Responsável Felipe, execução técnica Codex. Avaliar escala, materiais, enquadramento e custo no Editor isolado. Preservar matriz e fachada anterior. Sem aprovação de acabamento humano, publicação ou uso comercial.

Resultado BIB-HD-01 · Importação completa e prévia diurna em Foco e Panorama confirmadas no Editor Windows. Manter para [comparação interna](../projeto/PRIORIDADE-2.md#bib-hd-01--biblioteca), sem liberação externa. A primeira importação parcial foi isolada fora de Content.

### TER-MOD-01 · Somente teste interno

Felipe confirmou conta Tripo, referências próprias ou autorizadas e autorização para teste interno dos nove módulos. Responsável Felipe, inspeção técnica Codex. [Versões por módulo e SHA256](ter-partes.csv) relativas a Edificios/TER_PARTES. Em 31/12/2026, triagem de escala, materiais e malhas no Blender 5.3.1. Nove importações concluídas. Manter para [estudo de encaixe](../projeto/TERMINAL-MODULAR.md) em ambiente interno. Sem aprovação de distribuição ou uso comercial.

**Estudo interno TER-MOD-01.** Fachada, átrio e rodoviária derivados por transformação e recorte automatizado em [terminal_terreo.py](../../scripts/unreal/terminal_terreo.py). Verificação independente no Blender e importação no Editor por [roteiro](../../scripts/README.md#térreo-modular). Manter para testes de circulação. O trabalho automatizado não comprova acabamento manual. Fontes, prévias e assets locais em TerHD/Mod01 fora da distribuição.

### TER-HD-01 · Somente teste interno

Felipe confirmou a conta Tripo, referências próprias ou autorizadas, permissão do plano e aplicação do mesmo regime interno da Biblioteca ao Terminal inteiro. [Matriz exata e mapas](ter-hd.csv) preservados em Edificios/TER. Responsável Felipe, execução técnica Codex. Inspecionar cópia no Blender e ensaiar exterior, escala, acessos e conexão dos dois transportes no Editor isolado. Sem aprovação para distribuição, uso comercial ou extensão automática às futuras peças modulares.

**Resultado TER-HD-01 · 30/12/2026.** Seis arquivos conferidos. Blender identificou uma peça de 2.068.484 triângulos. A [prévia no Hub](../projeto/PRIORIDADE-2.md#ter-hd-01--terminal-e-praça) usa a geometria integral e os mapas de cor, normal, rugosidade e metal. O mapa RM ficou preservado em separado. O ensaio confirmou a importação, os dois veículos externos e o acesso ao painel de bilhetes no Editor Windows. Manter como referência interna para o [projeto modular](../projeto/TERMINAL-MODULAR.md). Matriz e cópia local fora do Git, com `/Game/Hub/TerHD` excluído do empacotamento. O memorial e as pranchas são referências de planejamento. A montagem e a inspeção técnica não contam como acabamento autoral do modelo.
