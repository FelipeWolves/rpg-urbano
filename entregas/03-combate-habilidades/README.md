## Quadro vigente — 29/11/2026

- **Blocos** — COM / TIME / RES / SIS / ESC / REG / HAB / AUT-13.
- **Desenvolvimento independente** — Refinar o feedback de ação e efeitos usando os eventos do combate. Organizar fichas de kits e inspeção com o contrato atual.
- **Validação pendente** — Legibilidade do ator e alvo, efeitos, escudos, Movimento Reduzido e fidelidade à resolução do combate.
- **Sua contribuição ou decisão** — Novos kits, duração de efeitos, limites de chefes ou regras inéditas precisam de fichas aprovadas.

[Fila por bloco](../../docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md#sis--esc--reg--hab) · [Central de recebíveis](../NECESSIDADES-ATUAIS.md)

## Orientações anteriores e histórico

## Estado e dependências — 23/11/2026

- **O que posso fazer.** Consumir os eventos AUT-13 na apresentação, com sinais provisórios e regras atuais.
- **O que você pode entregar.** Enviar novos kits, efeitos ou descrições apenas se houver mudança.
- **Aceite ou condição para avançar.** Aceitar leitura de ator, alvo, habilidade e impacto. Regras inéditas precisam de contrato.

[Central de entregas](../NECESSIDADES-ATUAIS.md). As notas abaixo preservam o histórico.

> **Integração23/11:** recursos ligados à HUD; tutorial padrão no Terminal; busca clássica no Lab - Exp; conclusão local própria, PRAÇA/letreiros corrigidos. Código/testes/build e stage92 aprovados; aceites gráficos/I-O real/mobile separados. Demo~28% mantida. Fonte: docs/projeto/INTEGRACAO-VIS-TUTORIAIS-2026-11-23.md. Próximo: aceite da versão integrada, sem depender da arte futura do Terminal.

# Combate e habilidades — guia vigente

**07/12/2026 · Atualização vigente.** O combate padrão usa ação imediata ao combinar alvo válido e habilidade. O teste Windows cobriu retrato e paisagem. Próximo corte visual: preparação, aproximação, contato e retorno da A1 do Felipe. [Direção e critérios](../../docs/projeto/DIRECAO-PRIMEIRA-SESSAO.md).

Atualizado em **22/11/2026**. Demo **~28%**. Sua preparação e o desenvolvimento são frentes paralelas: entregar amostras é suficiente; nada aqui pede para refazer material já definido.

## Sua próxima contribuição

Deltas de fichas, descrições/níveis/ícones por ID; efeitos inéditos com exemplos. Felipe e fórmulas fechadas não precisam reenvio.

## O que posso desenvolver sem sua próxima entrega

Reutilizar base Team para Terminal/Felipe, catálogo e executores; manter kits individuais.

## O que depende de aceite ou recurso final

Só regras novas indefinidas dependem de resposta; catálogo inteiro não bloqueia a UI.

## Como entregar

Coloque em recebidos/ desta pasta. Nome: AAAA-MM-DD_assunto_v02.md, com ID, versão, substituição/delta, decisão ou hipótese e origem. Pode enviar uma parte pronta por vez. Não apagar versões anteriores. Markdown pode ir ao Git; imagens, vídeos e recursos grandes continuam locais. Não incluir credenciais/dados pessoais.

Cliques únicos, vídeo/skip, esferas e seletor já foram aceitos no recorte Windows testado. Novos HUDs, save real e mobile têm aceites separados. [Central](../NECESSIDADES-ATUAIS.md) · [Progresso](../../docs/projeto/PROGRESSO-GERAL.md) · [Minha fila](../../docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

<details>
<summary>Guia anterior e histórico — não repetir pedidos já atendidos</summary>

# Combate, habilidades e efeitos — guia vigente

Atualizado em22/11/2026. **P1/P2 — dados e apresentação.** Fonte vigente: [mapa das famílias](../../docs/projeto/MAPA-FAMILIAS-E-PRIORIDADES.md). Conteúdo deste guia distingue preparação independente de implementação/aceite. Atualizações de arquivos recebidos ficam preservadas.

## Já recebido — não reenviar

- A1/A2/A3 do Felipe, Bleed/Poison, Standard/Silver, ponto fixo, RNG, controles e operações por categoria têm implementação testada.
- Silver também tem mínimo1 confirmado; não reenviar fórmulas, destino/desempate do escudo ou quotas já fechadas.

## Você pode preparar em paralelo

- Revisar nome/descrição/nível/ícone do kit recebido, indicando só diferenças.
- Para efeito novo: fonte, alvo, gatilho, borda, duração/relógio, recarga/custo, exceções e exemplo; não exigir o elenco completo.

## Trabalho do desenvolvimento — não precisa virar pesquisa sua

- Organizar catálogo, dados/validações e apresentação das habilidades sobre o executor pronto.
- Ajustar VIS/ENG/HUB antes de expandir profundamente o combate; sem inventar fórmula universal de cura/equipamento.

## Dependências e aceites

- Regras inéditas e atributos mutáveis precisam contrato; as bases encerradas não precisam nova pesquisa.
- Aceites visuais e provas em outras plataformas continuam separados dos testes nativos.

## Como entregar

Use recebidos/ deste grupo. Nome sugerido: AAAA-MM-DD_assunto_v02.md; identifique ID/versão, o que substitui, decisão/proposta/referência e origem. Entrega parcial é válida. Não apagar versões anteriores; Markdown pode ser versionado, imagens/vídeos e fontes grandes ficam locais fora do Git. Não reenviar material já recebido apenas para preencher uma lista.

[Central de necessidades](../NECESSIDADES-ATUAIS.md) · [Retestes](../../docs/projeto/RETESTES-ENTRADA-E-VIDEO.md) · [Escopo técnico entregue](../../docs/projeto/ESC-SIS-PVE-CONSOLIDACAO.md) · [Modelo](../MODELO-ENTREGA.md)

<details>
<summary>Guia anterior — histórico; não preencher novamente o que já foi respondido</summary>

> **Revisão 21/11/2026:** materiais recebidos desta área reconciliados na [consolidação vigente](../../docs/projeto/CONSOLIDACAO-2026-11-21.md). Não reenviar respostas ENT já fechadas. Novos arquivos finais podem continuar em recebidos; implementação e testes permanecem separados. Prioridade atual: abertura padrão Unreal; depois fila AUT.

# Core, habilidades, efeitos e fórmulas

**Atualização20/11:** material desta área estudado; [matriz e pendências específicas](../../docs/projeto/REVISAO-ENTREGAS-2026-11-20.md). Guia abaixo preservado como roteiro; não precisa responder novamente o que já entregou. Revisão integrada ao planejamento, não ao código.

Prioridade: **P1/P2 — antes de cada família**. Guia de preparação, não autorização de implementação automática.

## Já existente — não reenviar decisões fechadas

ESC-01–07, básica A1 não silenciada e causalidade R04 já definidos. TIME/RES/SEQ/PAR não precisam de revalidação genérica. Referências: PENDENCIAS REG-01/03 e SIS-01/02.

## O que você pode reunir ou responder

- [ ] Produza matriz de silêncio, supressão, congelamento e petrificação: pode agir, ativas bloqueadas, passivas afetadas, relógio e exceções.
- [ ] Para cada efeito novo, informe alvo, momento, duração, quem conta, coexistência, dissipação/roubo/imunidade e limite de ativações.
- [ ] Para fórmula, informe atributos usados, ordem, arredondamento, mínimo/teto e exemplo numérico; se desconhecido, marque hipótese.
- [ ] Para bloqueio automático futuro, defina origem/chance, por hit ou ataque, ataques elegíveis e efeitos ao acertar; não confundir com Defesa clássica.
- [ ] Priorize 3–5 fichas originais pequenas, com básica, segunda posição ativa/passiva e terceira habilidade; indique custo/condição/recarga.
- [ ] Se pesquisar Dislyte, anote fonte, data/patch e teste observável; separar referência externa de regra escolhida para o nosso jogo.

## Trabalho de desenvolvimento restante

Implementar famílias por contrato/testes; cura, atributos mutáveis, fórmulas e supressão ainda exigem trabalho próprio. Converter ficha revisada em dados executáveis depois.

## Dependências e entrega

Fichas e pesquisa independem de cena final. Não ampliar catálogo inteiro antes de validar amostra.

Coloque documentos/imagens/vídeos desta área em **recebidos/**, nesta pasta. Pode entregar parcialmente; use NÃO SEI / PROPOSTA / REFERÊNCIA / DECISÃO DESEJADA. Copie o modelo geral se ajudar. Não sobrescreva versões anteriores. Desde21/11,Markdown recebido é versionado por autorização do usuário; imagens/vídeos ficam locais, fora doGit.

[Instruções gerais](../README.md) · [Modelo](../MODELO-ENTREGA.md) · [Pendências vigentes](../../docs/projeto/PENDENCIAS.md).

</details>


</details>
