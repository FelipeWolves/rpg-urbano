# Política oficial de versionamento, acesso e saves

Contos de um Lobo na Cidade / Mundus Lupis Disco. Revisão de **10/12/2026**. O estágio oficial permanece **Pré-Alfa**, com **v0.28-pre-alpha** como identificador local vigente. Os **55,72%** após o aceite da r13 em 10/12 medem a maturidade da demo. A promoção ocorre pelos critérios de entrada e pelas evidências registradas em cada portão.

| Fase | Versão | Critério de entrada | Acesso e save |
|---|---|---|---|
| Pré-Alfa | 0.x-pre-alpha | Desenvolvimento da Rota Dourada e do recorte inicial do Volume 1 | Teste interno. Save local em validação. |
| Alfa | 0.5.0-alpha | Rota Dourada de ponta a ponta em aparelho físico Galaxy S23 Ultra, persistência ao fechar e reabrir e recorte inicial do Volume 1 funcional | Equipe e convidados. Persistência funcional, com esquema em validação. |
| Beta Fechado | 0.8.x | Rodadas controladas, cobertura de regressão, coleta de defeitos e balanceamento | Grupo controlado. Persistência entre atualizações de Beta. |
| Beta Aberto | 0.9.x | Estabilidade em escala e condições de acesso e distribuição verificadas | Público definido para a rodada. Persistência entre atualizações de Beta. |
| Produção Oficial | 1.0.0 | Ciclo inicial estável e validado em produção | Lançamento e persistência de produção. Volumes 2 a 4 entram em expansões posteriores a partir de 1.1.0. |

As regras de elegibilidade, autenticação e vínculo de apoiadores seguem na frente de distribuição. Quando o acesso Patreon for usado, o ID da conta poderá vincular a marca permanente **BETA_SUPPORTER**, preservada se houver reset de balanceamento na transição para produção. Recompensas e critérios de resgate serão definidos no contrato daquele lançamento.

A r13 é a compilação Android com aceite funcional no celular. O EXE empacotado segue na r12. Ela usa o commit-base identificado no manifesto com as alterações locais. [Evidências e artefatos](VALIDACAO-PRE-ALFA-R12-2026-12-10.md). Os identificadores históricos dos atalhos e pacotes de teste permanecem associados às respectivas compilações. O novo portão de Alfa depende do [aceite registrado da Rota Dourada](ROTA-DOURADA-BOLA-PERDIDA.md). Os percentuais por área continuam no [painel da demo](PROGRESSO-GERAL.md).

## Nomes dos novos pacotes locais

Os [scripts de geração de versões](../../scripts/builds/README.md) usam `principal.base.progresso-maturidade-resumo`. `1.0.89-producao-ajuste-de-batalha` representa o ciclo principal 1, a base estável 0 e 89% do trabalho até a base 1.1.0. A maturidade segue os portões acima. O percentual é informado no planejamento, e a troca de base registra uma decisão do projeto.

O nome de distribuição local, o número interno do APK e a estimativa ponderada da demo têm registros próprios. O script salva metadados, notas, hashes e logs da geração para apoiar a atualização da documentação após cada entrega.
