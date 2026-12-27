# REG-IA-06 · Intervenção criativa por versão

**15/12/2026 · Primeira revisão 3D.** [Governança](GOVERNANCA-IA.md) · [Central](../../scripts/README.md) · [Modelo de ativo](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md)

## Atualização do Atlas · 15/12/2026

A [conferência das origens](ORIGENS-ATLAS.md) acrescentou um FBX recuperado e sete bases de edição. A revisão chegou a 80 versões. Com o editável e o FBX do Igor em 20/12, há 82 versões em revisão e uma ficha histórica da corrida antes da incorporação da textura. Treze fichas receberam dados técnicos sem atribuição de autoria ou decisão de entrada.

## Evidência disponível

Levantamento local REG-IA-06-20261215-160737-954 em entregas/07-cenarios3d-personagens-animacoes. As 72 versões representam arquivos, inclusive etapas intermediárias do mesmo personagem. Todas aguardam revisão.

| Formato | Versões | Com histórico no caminho atual | Verificação humana |
|---|---:|---:|---|
| Blender | 20 | 16 | Identificar o editável, a versão de origem e o trabalho manual. |
| FBX | 38 | 21 | Relacionar cada exportação à fonte e às alterações que preserva. |
| GLB | 14 | 14 | Conferir as 14 tarefas locais com [REG-IA-03](GERACOES.md) e localizar derivados. |

O último commit por caminho indica histórico, sem provar autoria ou igualdade com o conteúdo atual. Os 21 caminhos sem histórico podem incluir arquivos locais ou renomeados. O vínculo GEN compara identificador da tarefa vizinha e pasta com o catálogo. A conferência de integridade das saídas continua em Geracoes.

## Ordem da revisão

1. **Kouryshuu.** [Comparação técnica concluída](#kouryshuu--comparação-das-fontes). Preservar o relato de alinhamento manual da cauda entre espada e pata. Confirmar autoria e evidências da composição das asas e da cauda separadamente.
2. **Lobo e Hub.** Vincular as fontes aos modelos gerados, documentando separadamente direção de arte, operações de scripts, trabalho manual e exportação. O aceite visual, o rig automatizado e a presença de um editável são evidências distintas.
3. **Demais modelos.** Verificar origem, responsáveis e derivados. Classificar ajustes de caminhos e referências de textura como manutenção técnica. Incluir depois os demais formatos e pastas do projeto.

## Como revisar

- Execute `pwsh -NoProfile -File scripts/Central.ps1 Autoria -Gravar`. Consulte autoria.csv na pasta indicada e procure a chave AUT em `entregas/11-distribuicao-servicos-e-direitos/privado/autoria/`. Guarde evidências e identificação pessoal fora do Git.
- Preserve Chave, Arquivo, SHA256 e GeracaoLocal. Informe AnteriorSHA256 quando houver predecessor conhecido. Registre origem, operações automáticas, decisões criativas, mudanças manuais específicas, responsável interno e referência à evidência comparável antes/depois. Informe ausências com clareza e mantenha Revisar quando faltar comprovação.
- O revisor registra seu identificador e as datas de intervenção e revisão em AAAA-MM-DD. Use Documentada somente após conferir as evidências. O verificador valida estrutura, vínculo e cronologia. A avaliação da intervenção substancial, dos direitos e da distribuição permanece humana.
- Uma mudança no caminho ou no SHA-256 exige nova ficha. Verifique fichas sem correspondência no relatório privado, inclusive após renomeações. Preserve as anteriores e relacione-as na evidência. O retorno 2 também sinaliza histórico sem correspondência, mesmo após revisão das fichas atuais.
- Após mudanças, inclua as fichas na próxima [cópia privada](RECUPERACAO.md). A cópia anterior ao REG-IA-06 preserva apenas o escopo anterior.

## Kouryshuu · Comparação das fontes

Em 27/12/2026, a [P2-05A](../projeto/PRIORIDADE-2.md#p2-05a--diagnóstico-do-kouryshuu) conferiu os arquivos de 03/12/2026 em `entregas/07-cenarios3d-personagens-animacoes/recebidos/Kouryshuu-pve/Kouryshuu-Asas-Cauda/`. As datas são do sistema de arquivos local.

| Fonte | SHA-256 |
|---|---|
| Kouryshuu_Asas_Cauda.blend | 9F2DF832CDEE652A6A8BF98EB03D0C760AECD7DA3EE27D3BF3908F5059D8F504 |
| Kouryshuu_Asas_Cauda.blend1 | DAF43D5B8ED7D390979499912FBD09DFD515ED00F71BC37DAAD91443616D998C |
| Kouryshuu_Asas_Cauda.fbx | BC8503CEC102B7A6678C0FFF5DA76EF944064CD755A0E24DFA175282A8BC81BC |

A diferença de posição da cauda é compatível com o relato do autor. Após descontar a translação, o maior desvio entre pontos mais próximos ficou abaixo de 0,000001 unidade. A medição identifica a alteração, sem comprovar por si só quem a executou ou a extensão da contribuição criativa. Os ativos existentes conferem com a referência r18. Uma nova versão de ensaio exige registro próprio na REG-IA-09.

P2-05B · Kouryshuu_Rig_v01.blend · Somente teste interno. Derivado automatizado do editável acima, mantido para acabamento. Entrada, permissão e resultado no registro privado kouryshuu-rig-01. Sem aprovação para distribuição ou alteração do inventário da Unreal.
