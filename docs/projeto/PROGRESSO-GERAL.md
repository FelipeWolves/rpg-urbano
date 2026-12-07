# Progresso geral do projeto

Atualizado em **07/12/2026**. A **primeira demo integrada está em aproximadamente 51%**, com soma ponderada de **50,94%** e faixa de avaliação de **48% a 54%**. A revisão de 04/12 registrava 48,06%. O avanço estimado foi de **2,88 pontos percentuais**.

A estimativa mede a maturidade da primeira demo com Felipe, uma arena, apresentação e validação no celular-alvo. Os pesos e o escopo da avaliação anterior foram preservados. A versão oficial segue a [política de versionamento](POLITICA-VERSIONAMENTO.md). O acabamento percebido na primeira sessão é avaliado pelo percurso inteiro, da abertura à recompensa.

| Área | Anterior | Atual | Peso | Evidência e trabalho restante |
|---|---:|---:|---:|---|
| Código core | 65% | 65% | 20% | Regras de combate preservadas. A seleção imediata reaproveita os validadores e o envio de ações. |
| Integração Unreal | 78% | 80% | 10% | Abertura, rota do conto, inventário e galeria integrados na prévia. Empacotamento e regressão no Editor pendentes. |
| Front / interface | 53% | 59% | 10% | Grade retirada dos hubs, ação imediata e Atlas responsivo. Fichas do elenco e toque físico pendentes. |
| Hub / navegação | 62% | 67% | 7% | Hub inicial em retrato, enquadramento central e rota Terminal 2D → Trem Regional → A Bola Perdida. Laterais e legibilidade dos destinos a conferir. |
| Arte 2D | 32% | 32% | 5% | Arte e capas existentes reaproveitadas. Camadas finais de história e cenário seguem pendentes. |
| Cenários 3D | 42% | 43% | 10% | Novo enquadramento do hub reaproveita o cenário. Acabamento dos materiais, luz e desempenho mobile seguem na fila. |
| Personagens / rig / animação | 45% | 47% | 12% | Felipe de corpo inteiro, luz no Atlas e acabamento pontual da jaqueta, nariz e olho. Malha final, clipes próprios e rig do Kouryshuu pendentes. |
| VFX / cinematics / vídeo | 15% | 26% | 5% | Sonhando integrado em paisagem e retrato e retorno ao hub confirmado no Windows. Conteúdo audiovisual definitivo e Android pendentes. |
| Áudio / música | 5% | 8% | 5% | Abertura com controle de volume e trilha piloto do Kouryshuu no recorte anterior. Faixas autorais de combate, ambientação e aceite auditivo em jogo pendentes. |
| Conteúdo / tutorial | 27% | 34% | 5% | Entrada pelo Trem Regional, introdução, tutorial e painel de resultado integrados. Diálogos finais, cenas adicionais e validação da vitória pela rota normal pendentes. |
| Progressão / save | 37% | 42% | 5% | Selo único liberado por conclusão. Equipar, desequipar e restauração verificados num perfil isolado. Economia definitiva e recuperação em execução pendentes. |
| Mobile / otimização | 15% | 16% | 4% | Teste físico do APK anterior informou o diagnóstico. As alterações novas foram verificadas na janela retrato do Windows. Novo APK e desempenho no S23 Ultra pendentes. |
| QA integrado | 72% | 75% | 1% | Abertura Windows aprovada, rota até o tutorial e A1 imediata verificadas. 20 testes do tutorial passaram. Primeira sessão limpa até a recompensa ainda precisa de execução manual. |
| Documentação | 90% | 92% | 1% | Direção, prioridades, arquivos locais e critérios de avaliação reunidos nesta revisão. |

Pesos somados em 100%. Maiores contribuições para a revisão em pontos percentuais da demo: interface +0,60, vídeo +0,55, navegação +0,35, tutorial +0,35, progressão +0,25 e personagens +0,24. As notas das áreas são estimativas de maturidade, com histórico no Git.

## Onde testar

- Os atalhos `version_pre_alfa_0.0.0.48.06-previa-windows.cmd` e `version_pre_alfa_0.0.0.48.06-previa-windows-retrato.cmd` continuam apontando para a prévia local recompilada. Os nomes dos atalhos são identificadores históricos.
- O EXE distribuível e o APK r11 correspondem a cortes anteriores. A compilação em retrato no Windows verifica a apresentação nesse formato. A validação do novo pacote físico fica em [Pendências](PENDENCIAS.md#prioridades-de-07-de-dezembro).

[Direção de apresentação e referências](DIRECAO-PRIMEIRA-SESSAO.md) · [Fila técnica por blocos](2026-11-29_fila-tecnica-por-blocos_v01.md) · [Recebíveis](../../entregas/NECESSIDADES-ATUAIS.md)
