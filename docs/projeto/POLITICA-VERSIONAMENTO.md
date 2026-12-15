## Governança de IA, Direitos Autorais e Publicação em Plataformas

1. **Intervenção substancial e registro de autoria:** Todo ativo produzido com auxílio de ferramentas de IA (como malhas base do Tripo AI ou conceitos 2D) deve passar por transformação humana significativa no Blender, editores 2D ou na Unreal Engine antes de integrar a build. Os arquivos-fonte editáveis (`.blend`, texturas retrabalhadas e manifestos) devem ser preservados em `entregas/` para comprovação de autoria.
2. **Proteção contra propriedade intelectual de terceiros:** *Prompts* de geração de arte, áudio ou modelos 3D não devem mencionar nomes de jogos, estúdios, personagens ou franquias comerciais de terceiros.
3. **Licenciamento de código e dependências:** O projeto aceita apenas bibliotecas, *plugins* e trechos de código com licença explícita compatível com distribuição comercial fechada (`MIT`, `Apache-2.0`, `BSD` ou licença oficial da Unreal Engine), com registro do respectivo `LICENSE.txt`. Código sob licenças virais/copyleft (`GPL`, `AGPL`) é estritamente proibido.
4. **Licença comercial das ferramentas e declaração nas lojas:** Antes de qualquer distribuição comercial, monetização (incluindo benefícios vinculados a apoiadores) ou publicação em lojas (`Google Play`, `Apple App Store`, `Steam`), confirmar que os planos das ferramentas de IA utilizadas cobrem uso comercial e preencher as declarações obrigatórias de uso de IA generativa exigidas por cada plataforma.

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

O nome de distribuição local, o número interno do APK e a estimativa ponderada da demo têm registros próprios. O script salva metadados, notas, hashes e logs da geração para apoiar a atualização da documentação após cada entrega.
