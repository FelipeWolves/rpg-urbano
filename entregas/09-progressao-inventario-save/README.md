## Quadro vigente — 29/11/2026

- **Blocos** — SIS / CIC / AUT-09 / LAB-QA.
- **Desenvolvimento independente** — O Inventário de QA consulta o saldo do item literário. A troca de capa continua aplicando o consumo único. Formações locais já existem.
- **Validação pendente** — Retestar formações, capas, recibos, reabertura e recuperação no save de QA.
- **Sua contribuição ou decisão** — Economia, equipamento, loja e presets de produção dependem das regras finais.

[Fila por bloco](../../docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md#cic--aut-09) · [Central de recebíveis](../NECESSIDADES-ATUAIS.md)

**Recebido em 29/11/2026.** Catálogos de equipamentos Padrão e Clássico. A prévia expõe os IDs e permite experimentar nomes locais por perfil. [Registro e uso da tela](../../docs/projeto/2026-11-29_catalogos-equipamentos_v01.md).

## Orientações anteriores e histórico

> **27/11/2026.** Quando a frente entrar na fila, confirmar tipos de moeda, drops, XP, custos, câmbio e capacidade. O saldo de laboratório continua isolado. [Parecer](../../docs/projeto/2026-11-27_parecer-arquitetura-lobo_v01.md).

## Estado e dependências — 23/11/2026

- **O que posso fazer.** Preparar testes com saves isolados e diagnosticar persistência sem alterar o contrato v1.
- **O que você pode entregar.** Enviar exemplos de itens e valores somente quando a economia entrar na fila.
- **Aceite ou condição para avançar.** Validar reabertura e recuperação. Praça, câmbio, loja, equipamentos e presets aguardam contratos próprios.

[Central de entregas](../NECESSIDADES-ATUAIS.md). As notas abaixo preservam o histórico.

> **Integração23/11:** recursos ligados à HUD; tutorial padrão no Terminal; busca clássica no Lab - Exp; conclusão local própria, PRAÇA/letreiros corrigidos. Código/testes/build e stage92 aprovados; aceites gráficos/I-O real/mobile separados. Demo~28% mantida. Fonte: docs/projeto/INTEGRACAO-VIS-TUTORIAIS-2026-11-23.md. Próximo: aceite da versão integrada, sem depender da arte futura do Terminal.

> **LAB-QA-01C — 22/11:** persistência compartilhada entre HUD Unreal e QA; 16/16 testes isolados, compilação e stage69 aprovados. Formatos/políticas preservados; saves normais intocados. Aceites LQA-09/10 e runtime Unreal isolado de LQA-14 continuam separados. Demo ~28% mantida. Fonte: docs/projeto/LAB-QA-01C-PERSISTENCIA-COMPARTILHADA.md. Próxima frente independente proposta: revisar contratos de áudio/animação sobre eventos existentes, sem repetir AUT-13.

> **LAB-QA-01B — 22/11:** testes de disco em pasta nova de QA, com codecs reais e backend Windows próprio; saves normais intocados. Não equivale a executar IFileManager/interface Unreal. LQA-14 de integração continua adiado. Próximo independente LAB-QA-01C: contrato compartilhado de persistência; aceites visuais em paralelo. Demo ~28% mantida. Detalhes: docs/projeto/LAB-QA-01B-IO-ISOLADO.md.

> **LAB-QA-01 — 22/11:** feedback de ações e recusas integrado; detalhes consultáveis e matriz de 16 aceites preparada. Código/testes não equivalem a aceite visual ou I/O real. Próximo independente: LAB-QA-01B, I/O em diretório isolado; usuário pode preencher a matriz em paralelo. Demo ~28% mantida. Ver docs/projeto/LAB-QA-01-FEEDBACK-E-ACEITES.md.

# Progressão e save — guia vigente

**07/12/2026 · Atualização vigente.** O Selo da Tempestade é um item único de QA desbloqueado pela conclusão padrão de A Bola Perdida. Equipar, desequipar e reabrir foram conferidos em perfil isolado. Bônus de +5% de PV máximo nas próximas tentativas do tutorial. Economia definitiva segue na fila. [Direção e critérios](../../docs/projeto/DIRECAO-PRIMEIRA-SESSAO.md).

Atualizado em **22/11/2026**. Demo **~28%**. Sua preparação e o desenvolvimento são frentes paralelas: entregar amostras é suficiente; nada aqui pede para refazer material já definido.

## Sua próxima contribuição

Somente valores/faixas e regras novas de itens/economia ainda indefinidos; uma ficha exemplificada. Não reenviar decisões de save v1.

## O que posso desenvolver sem sua próxima entrega

Roteiro de gravação/reabertura/backup e integração de recibos de score do laboratório.

## O que depende de aceite ou recurso final

Persistência real precisa teste seu; economia comercial/cross-save não estão implementados.

## Como entregar

Coloque em recebidos/ desta pasta. Nome: AAAA-MM-DD_assunto_v02.md, com ID, versão, substituição/delta, decisão ou hipótese e origem. Pode enviar uma parte pronta por vez. Não apagar versões anteriores. Markdown pode ir ao Git; imagens, vídeos e recursos grandes continuam locais. Não incluir credenciais/dados pessoais.

Cliques únicos, vídeo/skip, esferas e seletor já foram aceitos no recorte Windows testado. Novos HUDs, save real e mobile têm aceites separados. [Central](../NECESSIDADES-ATUAIS.md) · [Progresso](../../docs/projeto/PROGRESSO-GERAL.md) · [Minha fila](../../docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

<details>
<summary>Guia anterior e histórico — não repetir pedidos já atendidos</summary>

# Progressão, inventário e save — guia vigente

Atualizado em22/11/2026. **P1 persistência dos modos; conteúdo paralelo.** Fonte vigente: [mapa das famílias](../../docs/projeto/MAPA-FAMILIAS-E-PRIORIDADES.md). Conteúdo deste guia distingue preparação independente de implementação/aceite. Atualizações de arquivos recebidos ficam preservadas.

## Já recebido — não reenviar

- Savev1 guarda equipe/progresso entre tentativas, não HP/AP/status de batalha. Score tem recibo local idempotente, não persistência em disco.
- Famílias de recompensas por PvE/clássico/PvP já foram separadas nas entregas; não pedir de novo a decisão de moedas distintas.

## Você pode preparar em paralelo

- Revisar tabelas já enviadas e entregar só valores/faixas ainda ausentes, com ID, regra e se são provisórios.
- Para itens novos: função/estoque/consumo/restrições e exemplo; sem exigir catálogo completo.
- Indicar decisões adicionais de reset/retomada somente quando extrapolarem o contrato atual.

## Trabalho do desenvolvimento — não precisa virar pesquisa sua

- Preparar dados/versionamento de encontro/modo, persistência de recibos e proteção contra duplicação.
- Não transformar save entre tentativas em save de combate por inferência; separar migração da economia final.

## Dependências e aceites

- Valores não definidos não serão inventados para fechar a loja ou balanceamento.
- Gravação/reabertura real e futuras contas sincronizadas são verificações distintas.

## Como entregar

Use recebidos/ deste grupo. Nome sugerido: AAAA-MM-DD_assunto_v02.md; identifique ID/versão, o que substitui, decisão/proposta/referência e origem. Entrega parcial é válida. Não apagar versões anteriores; Markdown pode ser versionado, imagens/vídeos e fontes grandes ficam locais fora do Git. Não reenviar material já recebido apenas para preencher uma lista.

[Central de necessidades](../NECESSIDADES-ATUAIS.md) · [Retestes](../../docs/projeto/RETESTES-ENTRADA-E-VIDEO.md) · [Escopo técnico entregue](../../docs/projeto/ESC-SIS-PVE-CONSOLIDACAO.md) · [Modelo](../MODELO-ENTREGA.md)

<details>
<summary>Guia anterior — histórico; não preencher novamente o que já foi respondido</summary>

> **Revisão 21/11/2026:** materiais recebidos desta área reconciliados na [consolidação vigente](../../docs/projeto/CONSOLIDACAO-2026-11-21.md). Não reenviar respostas ENT já fechadas. Novos arquivos finais podem continuar em recebidos; implementação e testes permanecem separados. Prioridade atual: abertura padrão Unreal; depois fila AUT.

# Progressão, economia, equipamentos e saves

**Atualização20/11:** material desta área estudado; [matriz e pendências específicas](../../docs/projeto/REVISAO-ENTREGAS-2026-11-20.md). Guia abaixo preservado como roteiro; não precisa responder novamente o que já entregou. Revisão integrada ao planejamento, não ao código.

Prioridade: **P2/P3**. Guia de preparação, não autorização de implementação automática.

## Já existente — não reenviar decisões fechadas

Save v1 entre batalhas, seleção e recompensa de laboratório existem; não restauram combate. Sem economia/inventário completos.

## O que você pode reunir ou responder

- [ ] Descreva ciclo do jogador: entrar, escolher fase, gastar recurso, lutar, receber recompensa e desbloquear.
- [ ] Liste moedas, itens/estamina, limites, recuperação, fontes/sumidouros; números iniciais podem ser provisórios identificados.
- [ ] Para equipamento, informe atributos, slots, exclusividade, melhoria e efeito; separar atributo de proteção clássica de escudo por habilidade.
- [ ] Defina o que salvar: equipe/progresso/configuração ou também combate; quando salvar e o que fazer ao fechar no meio.
- [ ] Informe comportamento offline, migração de versões e conflito de progresso, sem exigir conta/cloud para o laboratório.

## Trabalho de desenvolvimento restante

Modelos de dados, inventário/economia, codec e migração; save de runtime integrado e eventual snapshot de batalha separado.

## Dependências e entrega

Proposta independente agora; balanceamento depende de conteúdo/regras; conta online é frente posterior.

Coloque documentos/imagens/vídeos desta área em **recebidos/**, nesta pasta. Pode entregar parcialmente; use NÃO SEI / PROPOSTA / REFERÊNCIA / DECISÃO DESEJADA. Copie o modelo geral se ajudar. Não sobrescreva versões anteriores. Desde21/11,Markdown recebido é versionado por autorização do usuário; imagens/vídeos ficam locais, fora doGit.

[Instruções gerais](../README.md) · [Modelo](../MODELO-ENTREGA.md) · [Pendências vigentes](../../docs/projeto/PENDENCIAS.md).

</details>


</details>
