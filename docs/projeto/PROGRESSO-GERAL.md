# Progresso geral do projeto

<!-- LOBO:medicao -->
**21/12/2026 · 58,02% da primeira demo integrada** (cerca de 58%). Variação de **2,30 pp** desde os 55,72% da r13. Revisão técnica de referência `cee2a4f`.

| Área | Peso | r13 | Atual | Variação ponderada | Evidência ou limite |
|---|---:|---:|---:|---:|---|
| Código core | 20% | 66% | 66% | 0,00 pp | Sem nova regra de combate consolidada. ATB e resolução preservados. |
| Integração Unreal | 10% | 86% | 88% | 0,20 pp | Clássico acessível pelo Lab-Exp e sessão restaurada no editor. Falta conferir no pacote. |
| Front / interface | 10% | 62% | 66% | 0,40 pp | Atlas com variantes e controles de câmera separados da formação. Falta aceite de leitura e toque. |
| Hub / navegação | 7% | 73% | 75% | 0,14 pp | Panorama horizontal e retorno ao retrato confirmados. Flashes e engasgos em reteste. |
| Arte 2D | 5% | 36% | 36% | 0,00 pp | Movimentos funcionais no aparelho. Acabamento da atuação e expressões adiado. |
| Cenários 3D | 10% | 43% | 48% | 0,50 pp | Chuva global e escoamento verificados, vento mais perceptível nas três alas. Nuvens e materiais ainda em revisão. |
| Personagens / rig / animação | 12% | 51% | 58% | 0,84 pp | A1 e correções específicas de quatro personagens aceitas. Faltam repouso, reaproveitamento dos movimentos e rig do chefe. |
| VFX / cinematics / vídeo | 5% | 32% | 33% | 0,05 pp | Vitrine com enquadramento aprovado. Cadência do holograma ainda requer medição Android. |
| Áudio / música | 5% | 13% | 15% | 0,10 pp | Controle de música e atenuação no impacto implementados. Audição e retomada pendentes no novo pacote. |
| Conteúdo / tutorial | 5% | 46% | 46% | 0,00 pp | Fases 1-1 e 1-2 funcionais. Nós editáveis não equivalem às oito cenas autorais. |
| Progressão / save | 5% | 57% | 57% | 0,00 pp | Persistência e selo único já computados na r13. Sem nova etapa de progressão validada. |
| Mobile / otimização | 4% | 29% | 30% | 0,04 pp | Panorama e horários testados no virtual e no S23 Ultra. Reteste da P1 ainda necessário. |
| QA integrado | 1% | 88% | 90% | 0,02 pp | Automação de poses, projeção e retorno. Comparações visuais dependem de referências aprovadas. |
| Documentação | 1% | 95% | 96% | 0,01 pp | Aceites separados de pendências e fila consolidada. Conferência e atualização dos painéis automatizadas. |
| **Demo** | **100%** | **55,72%** | **58,02%** | **2,30 pp** | Estimativa de maturidade. |

A [P1](PRIORIDADE-1.md) entregou os ajustes locais. A [P2](PRIORIDADE-2.md) tem 0/13 frentes concluídas. O pacote r18 mantém sua identificação original.
<!-- /LOBO:medicao -->

## Critério de medição

As notas são estimativas técnicas de maturidade da **primeira demo integrada**. Preservamos os 14 pesos da r13. O cálculo soma nota × peso por área e divide por 100. O avanço compara essa soma com a da r13 e inclui a evolução intermediária até a prévia local. As contribuições da tabela estão em pontos percentuais. Os avanços parciais não certificam o Android, o acabamento comercial nem a entrada em Alfa.

A [base de notas](medicao.csv) registra os motivos da revisão. As [20 famílias](MAPA-FAMILIAS-E-PRIORIDADES.md) têm escopos sobrepostos. Não se somam aos 14 pesos. A contagem da fila e o total de commits também não dão pontos automáticos. O conteúdo dos volumes seguintes continua sem estimativa comercial fechada.

[Estado e versão](ESTADO.md) · [Política](POLITICA-VERSIONAMENTO.md) · [Reprodução do cálculo](../../scripts/README.md#painéis-e-evidências)

## Histórico da medição

A identificação 0.5.56 da r18 mantém o arredondamento da r13. As notas abaixo retratam o estágio de cada entrega.

**Medição de 10/12/2026 · r13.** A primeira demo integrada está em **55,72%**, aproximadamente **56%**, com faixa indicativa de **53% a 59%**. São **1,52 pontos percentuais** acima dos **54,20%** da r12 e **4,78 pontos percentuais** acima dos **50,94%** de 07/12. Em 04/12, a estimativa era de 48,06%.

Os 14 pesos anteriores foram preservados. As notas estimam a maturidade da primeira demo. O escopo comercial completo ainda precisa ser fechado para receber uma porcentagem defensável. [Política de versionamento](POLITICA-VERSIONAMENTO.md) · [Rota Dourada](ROTA-DOURADA-BOLA-PERDIDA.md)

| Área | r12 | r13 | Peso | Avanço ponderado | Evidência e trabalho restante |
|---|---:|---:|---:|---:|---|
| Código core | 66% | 66% | 20% | 0,00 pp | Encontro do Elemental e regressões nativas de combate, tutorial e save. |
| Integração Unreal | 85% | 86% | 10% | +0,10 pp | Correção do armazenamento de História no Android. Abas de autoria já abertas em automação, com edição completa pendente. |
| Front / interface | 62% | 62% | 10% | 0,00 pp | Mapa e controles usados com sucesso no percurso. Legibilidade em tela pequena adiada para acabamento. |
| Hub / navegação | 69% | 73% | 7% | +0,28 pp | Hub 3D, Terminal 2D, Trem Regional, Volume 1 e seleção do conto aprovados no celular. Outros destinos em fila própria. |
| Arte 2D | 36% | 36% | 5% | 0,00 pp | Fundos e mapa da fatia atual integrados. Arte restante e expressões seguem em produção. |
| Cenários 3D | 43% | 43% | 10% | 0,00 pp | O acesso no Hub 3D foi validado. Materiais, luz e cenários adicionais seguem em acabamento. |
| Personagens / rig / animação | 51% | 51% | 12% | 0,00 pp | Jovem Lobo integrado. Retarget no elenco e rig do Kouryshuu pendentes. |
| VFX / cinematics / vídeo | 30% | 32% | 5% | +0,10 pp | Abertura reproduzida no celular e chegada ao hub confirmada. Cinemáticas futuras seguem na fila. |
| Áudio / música | 10% | 13% | 5% | +0,15 pp | Som audível e adequado no percurso testado. Trilhas, vozes e mixagem final seguem na fila. |
| Conteúdo / tutorial | 43% | 46% | 5% | +0,15 pp | O jogador concluiu pela interface as duas fases e repetiu a vitória em 1-2. Cenas 03–10 em elaboração. |
| Progressão / save | 49% | 57% | 5% | +0,40 pp | Save corrigido. Após reabrir, as duas fases, o item e o equipamento persistiram. Confirmados 31 PV e um único selo após nova vitória. |
| Mobile / otimização | 22% | 29% | 4% | +0,28 pp | Percurso funcional, som e desempenho percebido aprovados no celular. Samsung Galaxy S23 Ultra confirmado. Legibilidade adiada. |
| QA integrado | 83% | 88% | 1% | +0,05 pp | Defeito da r12 reproduzido. Correção r13 e percurso completo validados pelo jogador. Autoria ainda precisa de teste pela interface. |
| Documentação | 94% | 95% | 1% | +0,01 pp | Aceites, evidências e filas atualizados para a r13. |
| **Demo ponderada** | **54,20%** | **55,72%** | **100%** | **+1,52 pp** | Pré-Alfa na data da medição. |

O cálculo soma as notas multiplicadas pelos pesos e divide o resultado por 100. A faixa é qualitativa. As [estimativas por família](MAPA-FAMILIAS-E-PRIORIDADES.md) acompanham blocos com escopos sobrepostos.

**Rota Dourada.** Fases 1-1 e 1-2 aprovadas no Samsung Galaxy S23 Ultra. A validação física final da candidata continua aberta.

## Onde testar a versão empacotada

Use o EXE e o APK identificados no [Estado oficial do LOBO](ESTADO.md). A prévia atualizada da P1 é a do editor. A r18 continua sendo o pacote de referência.

## Pacotes anteriores e atalhos de desenvolvimento

- **Candidata r15.** APK e EXE com chuva global, escoamento entre níveis e vento nas seis árvores. A abertura Windows passou. A verificação física permanece na fila. Consulte o [registro da r15](VALIDACAO-ALFA-R15-2026-12-11.md).

- A candidata interna **0.5.0-alpha r14** tem EXE e APK completos. O Hub recebeu chuva em 3D, vento e folhas. A confirmação física continua na fila. Consulte o [registro da r14](VALIDACAO-ALFA-R14-2026-12-11.md).

- O Android usa a r13 com a correção de save. O EXE empacotado continua na r12. [Aceite da r13](ROTA-DOURADA-BOLA-PERDIDA.md) · [Arquivos da r12](VALIDACAO-PRE-ALFA-R12-2026-12-10.md)
- Os atalhos históricos `version_pre_alfa_0.0.0.48.06-previa-windows.cmd` e `version_pre_alfa_0.0.0.48.06-previa-windows-retrato.cmd` abrem a prévia do projeto editável. As ferramentas de autoria estão em **Tools → LOBO**. [Guia da Unreal](EDITOR-FASES-UNREAL.md)

[Direção da primeira sessão](DIRECAO-PRIMEIRA-SESSAO.md) · [Fila técnica](2026-11-29_fila-tecnica-por-blocos_v01.md) · [Pendências](PENDENCIAS.md) · [Recebíveis](../../entregas/NECESSIDADES-ATUAIS.md)
