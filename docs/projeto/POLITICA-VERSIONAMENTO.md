## Compatibilidade dos saves e retorno de versão

A partir da P2-04B, o retorno direto a uma versão anterior usando o perfil atualizado **não tem suporte**. O leitor antigo pode exibir o Selo equipado após a remoção na versão nova. Risco identificado em revisão de código, sem ocorrência confirmada em aparelho.

- Antes de atualizar, com o jogo fechado, preserve uma cópia completa do perfil da versão anterior, com versão e aparelho identificados. Inclua o progresso da história e a pasta Tutorials inteira. O jogo não cria essa cópia automaticamente.
- No Padrão, `inventory-standard-v1.txt` prevalece. Só na ausência dele a versão nova consulta `equipment-v1.txt`. Um arquivo novo inválido bloqueia a gravação. A conclusão do tutorial determina a posse. A mochila clássica é independente.
- O arquivo antigo permanece intacto e pode estar desatualizado. Não apague o novo para forçar a leitura do antigo. Não misture arquivos de épocas diferentes.
- Se precisar retornar, preserve primeiro o perfil atual em separado. Use a versão antiga com um perfil isolado restaurado integralmente da cópia anterior à atualização. Sem cópia compatível, use um perfil novo isolado ou permaneça na versão atual. Alterações posteriores ao backup não acompanham a restauração. Para retomar a versão nova, use a cópia completa correspondente.

## Governança de IA, Direitos Autorais e Publicação em Plataformas

1. **Autoria e fontes.** Preservar as fontes disponíveis em `entregas/`. Exigir transformação humana substancial documentada dos ativos assistidos por IA antes da inclusão na build, ressalvado o ensaio interno controlado de personagens descrito abaixo. Para distribuição, exigir a aprovação da versão exata.
2. **Proteção contra propriedade intelectual de terceiros:** *Prompts* de geração de arte, áudio ou modelos 3D não devem mencionar nomes de jogos, estúdios, personagens ou franquias comerciais de terceiros.
3. **Licenciamento de código e dependências:** O projeto aceita apenas bibliotecas, *plugins* e trechos de código com licença explícita compatível com distribuição comercial fechada (`MIT`, `Apache-2.0`, `BSD` ou licença oficial da Unreal Engine), com registro do respectivo `LICENSE.txt`. Código sob licenças virais/copyleft (`GPL`, `AGPL`) é estritamente proibido.
4. **Licença comercial das ferramentas e declaração nas lojas:** Antes de qualquer distribuição comercial, monetização (incluindo benefícios vinculados a apoiadores) ou publicação em lojas (`Google Play`, `Apple App Store`, `Steam`), confirmar que os planos das ferramentas de IA utilizadas cobrem uso comercial e preencher as declarações obrigatórias de uso de IA generativa exigidas por cada plataforma.

## REG-IA | Testes internos de personagens e aprovação para distribuição

O LOBO adota as diretrizes do PDF *IA - Game* para registrar a contribuição criativa humana, preservar fontes editáveis, evitar referências indevidas a propriedades de terceiros e conferir os termos das ferramentas. Aplicam-se as seguintes etapas.

### 1. Teste interno controlado

A equipe pode avaliar um personagem assistido por IA no editor ou em compilação interna isolada antes de concluir a intervenção humana substancial. O teste se limita a malha, textura, rig, animação ou integração. Antes de iniciar, registrar ID, versão exata (caminho e SHA-256), origem, ferramenta, evidência dos termos que permitem aquele uso, responsável e objetivo. Marcar a versão como **Somente teste interno** e preservar as fontes disponíveis. Na falta de origem ou permissão verificável, retirar o ativo do ensaio e usar um modelo provisório de origem conhecida e uso permitido. A mesma conferência vale para o provisório.

### 2. Decisão após o teste

Registrar data, resultado observado e uma decisão por versão. As opções são **descartar**, **manter como referência interna** ou **encaminhar para acabamento**. Encerrar o ensaio e retirar a versão experimental do pacote ao finalizar. Uma inspeção, execução de animação ou aprovação funcional não constitui intervenção criativa e não autoriza distribuição. O fluxo pode terminar nesta etapa.

### 3. Liberação para distribuição

Qualquer destinatário externo à equipe, inclusive convidado, apoiador ou participante de um beta, caracteriza distribuição. Exigir registro da intervenção humana substancial nos ativos assistidos por IA, fontes editáveis preservadas, origem e direitos verificados, atribuições e declarações aplicáveis. Para uso comercial, verificar também os termos e o plano da ferramenta aplicáveis à criação e ao uso pretendido. Vincular a aprovação à versão exata. **Excluir do pacote qualquer ativo marcado Somente teste interno**, inclusive em referências indiretas e arquivos residuais.

### Critério de aceite

Cada versão experimental deve ter entrada antes do uso e resultado ao encerrar. Enquanto estiver em teste, o resultado fica pendente. Cada ativo distribuído deve corresponder a uma aprovação específica. Conferir a lista real de ativos do pacote por plataforma antes de distribuir. Enquanto essa conciliação não estiver automatizada, registrar a conferência no [termo de verificação do pacote](../../entregas/11-distribuicao-servicos-e-direitos/CONFERENCIA-PACOTE.md). Bloquear a entrega se faltar evidência, existir diferença de versão ou restar um experimental. Uma nova compilação exige nova conferência.

A [REG-IA-09](../regulatorio/ENTRADAS.md) descreve os registros privados, a conferência incremental e os limites da automação. A exceção é exclusiva dos testes internos de personagens. Permanecem as regras gerais para os demais recursos.

# Política oficial de versionamento, acesso e saves

**13/12/2026.** O [Estado oficial do LOBO](ESTADO.md) identifica a candidata à Alfa. A passagem à Alfa exige a validação física final da r18 pelo usuário no Samsung Galaxy S23 Ultra. O percentual da demo não promove a versão automaticamente.

| Fase | Versão | Critério de entrada | Acesso e save |
|---|---|---|---|
| Pré-Alfa | 0.x-pre-alpha | Desenvolvimento da Rota Dourada e do recorte inicial do Volume 1 | Teste interno. Save local em validação. |
| Alfa | 0.5.0-alpha | Validação física final pelo usuário.  Rota Dourada de ponta a ponta em aparelho físico Galaxy S23 Ultra, persistência ao fechar e reabrir e recorte inicial do Volume 1 funcional | Equipe e convidados. Persistência funcional, com esquema em validação. |
| Beta Fechado | 0.8.x | Rodadas controladas, cobertura de regressão, coleta de defeitos e balanceamento | Grupo controlado. Persistência entre atualizações de Beta. |
| Beta Aberto | 0.9.x | Estabilidade em escala e condições de acesso e distribuição verificadas | Público definido para a rodada. Persistência entre atualizações de Beta. |
| Produção Oficial | 1.0.0 | Ciclo inicial estável e validado em produção | Lançamento e persistência de produção. Volumes 2 a 4 entram em expansões posteriores a partir de 1.1.0. |

As regras de elegibilidade, autenticação e vínculo de apoiadores seguem na frente de distribuição. Quando o acesso Patreon for usado, o ID da conta poderá vincular a marca permanente **BETA_SUPPORTER**, preservada se houver reset de balanceamento na transição para produção. Recompensas e critérios de resgate serão definidos no contrato daquele lançamento.

O aceite funcional da [Rota Dourada](ROTA-DOURADA-BOLA-PERDIDA.md) na r13 foi confirmado no S23 Ultra. Preservar os identificadores dos pacotes anteriores. Acompanhar a [medição da demo](PROGRESSO-GERAL.md) separadamente do código de versão Android.

## Nomes dos novos pacotes locais

Os [scripts de geração de versões](../../scripts/builds/README.md) usam `principal.base.progresso-maturidade-resumo`. `1.0.89-producao-ajuste-de-batalha` representa o ciclo principal 1, a base estável 0 e 89% do trabalho até a base 1.1.0. A maturidade segue os portões acima. O percentual é informado no planejamento, e a troca de base registra uma decisão do projeto.

A [REG-IA-09](../regulatorio/ENTRADAS.md) controla entradas no gerador interno. A [REG-IA-10](../regulatorio/DISTRIBUICAO.md) exige conferência e aprovação por pacote, público, território e canal antes de qualquer envio externo, inclusive gratuito. A revisão das regras foi concluída. A distribuição continua bloqueada.

O nome de distribuição local, o número interno do APK e a estimativa ponderada da demo têm registros próprios. O script salva metadados, notas, hashes e logs da geração para apoiar a atualização da documentação após cada entrega.

## Fontes sem camadas e conteúdo provisório

- Se o fluxo não produziu camadas, conservar os originais disponíveis, as referências efetivamente enviadas, o resultado, as ferramentas e a descrição das escolhas humanas. Registrar a ausência de editável nessa etapa. Encerrar a coleta da etapa quando o autor confirmar a versão final. Não pedir reconstruções fictícias nem classificar recortes como edição substancial. A aprovação da composição completa continua sujeita aos critérios de intervenção e editável aplicáveis.
- Quando dados provisórios nascerem no projeto, registrar o arquivo de trabalho versionado, a revisão Git, o hash integrado, a origem dos textos e a finalidade. Não exigir notas externas que não participaram da criação. A identidade entre fonte e pacote comprova a versão, sem comprovar autoria. Se faltarem evidências de contribuição humana, manter em revisão.
- Em materiais alterados por automação, distinguir a origem da base, a alteração técnica e a participação humana. Preservar o script e conferir o resultado por versão. A aprovação visual do efeito não comprova autoria.
- Essas regras tratam da documentação. Não ampliam a exceção de personagens nem autorizam distribuição. Ver [conferência de fontes](../regulatorio/ENTRADAS.md#fontes-complementares-da-migração-59).

## Validação incremental por impacto

O responsável escolhe quando validar durante o desenvolvimento. É possível testar pelo Editor antes de fechar uma versão. A referência para comparar mudanças é o estado atual, mas a evidência pertence ao que foi efetivamente executado. Um commit identifica código, sem provar que ele foi compilado ou testado.

Registrar funcionalidade, tipo de teste, data, responsável, ambiente, revisão carregada, identificador da build quando houver, resultado e evidência. Para alterações locais, incluir o commit base e uma identificação das diferenças, inclusive assets e configurações. Sem identificação suficiente, registrar observação sem herdar aceite. Em pacote, incluir versão, hash e versionCode quando aplicável.

Preservar o registro original. No mesmo ambiente e tipo de teste, registrar separadamente se o aceite anterior continua aplicável, com justificativa. Examinar dependências diretas e indiretas, engine, plugins, configurações e recursos. Mudança relevante exige reteste do escopo afetado. Impacto incerto exige revisão. Nunca marcar como executado um teste apenas herdado.

Editor, Windows empacotado, emulador e aparelho físico mantêm evidências distintas. Permanecem os requisitos de passagem de estágio, aprovação humana por ativo e conferência do pacote exato antes de distribuir. A [revisão semanal](../regulatorio/REVISAO-SEMANAL.md) é consultiva. A [triagem incremental da Central](../../scripts/README.md#impacto-incremental) recomenda o escopo de reteste. O histórico local recebe resultados informados explicitamente e não comprova sozinho o que estava carregado.
