## Quadro vigente — 29/11/2026

- **Blocos** — AMB / ENG / AUT-16.
- **Desenvolvimento independente** — Preparar a matriz por plataforma e reaproveitar a configuração Vulkan validada no AVD.
- **Validação pendente** — Windows, Pixel 7 virtual e aparelho físico têm aceites próprios. Conferir toque, áreas seguras, rotação, som, save e desempenho.
- **Sua contribuição ou decisão** — Modelo, versão do Android e disponibilidade de aparelho físico quando retomarmos os pacotes.

[Fila por bloco](../../docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md#amb--distribuição) · [Central de recebíveis](../NECESSIDADES-ATUAIS.md)

## Orientações anteriores e histórico

> **Terminal no Android.** O toque da versão com catálogo compartilhado, piloto 2D e atalho 3D continua pendente. Ver [Pendências](../../docs/projeto/PENDENCIAS.md).

> **27/11/2026.** Para a próxima rodada, indicar os aparelhos físicos disponíveis. Os limites de RAM, API gráfica e espaço são alvos a validar antes de declarar requisitos. [Parecer](../../docs/projeto/2026-11-27_parecer-arquitetura-lobo_v01.md).

## Estado e dependências — 23/11/2026

- **O que posso fazer.** Reaproveitar o APK e o AVD e preparar roteiro de retorno, áudio, áreas seguras, toque e desempenho.
- **O que você pode entregar.** Disponibilizar um Android físico ou enviar modelo, versão e resultados do APK.
- **Aceite ou condição para avançar.** O AVD já validou instalação, toque, rotação, vídeo e uma ação. Áudio, persistência e desempenho físico seguem abertos.

[Central de entregas](../NECESSIDADES-ATUAIS.md). As notas abaixo preservam o histórico.

# Mobile e plataformas — guia vigente

**07/12/2026 · Atualização vigente.** As alterações da primeira sessão foram conferidas na prévia Windows em retrato. Novo APK e validação no S23 Ultra ficam para a próxima rodada de distribuição. [Direção e critérios](../../docs/projeto/DIRECAO-PRIMEIRA-SESSAO.md).

Atualizado em **22/11/2026**. Demo **~28%**. Sua preparação e o desenvolvimento são frentes paralelas: entregar amostras é suficiente; nada aqui pede para refazer material já definido.

## Sua próxima contribuição

Guardar modelo/Android/GPU/RAM do aparelho-alvo e resultados existentes. Não reinstalar SDK/AVD.

## O que posso desenvolver sem sua próxima entrega

Manter contratos de layout e backend portáveis no código.

## O que depende de aceite ou recurso final

APK/backend de vídeo/toque/desempenho precisam etapa futura autorizada; Android adiado.

## Como entregar

Coloque em recebidos/ desta pasta. Nome: AAAA-MM-DD_assunto_v02.md, com ID, versão, substituição/delta, decisão ou hipótese e origem. Pode enviar uma parte pronta por vez. Não apagar versões anteriores. Markdown pode ir ao Git; imagens, vídeos e recursos grandes continuam locais. Não incluir credenciais/dados pessoais.

Cliques únicos, vídeo/skip, esferas e seletor já foram aceitos no recorte Windows testado. Novos HUDs, save real e mobile têm aceites separados. [Central](../NECESSIDADES-ATUAIS.md) · [Progresso](../../docs/projeto/PROGRESSO-GERAL.md) · [Minha fila](../../docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

<details>
<summary>Guia anterior e histórico — não repetir pedidos já atendidos</summary>

# Mobile e plataformas — guia vigente

Atualizado em22/11/2026. **P2 — etapa adiada.** Fonte vigente: [mapa das famílias](../../docs/projeto/MAPA-FAMILIAS-E-PRIORIDADES.md). Conteúdo deste guia distingue preparação independente de implementação/aceite. Atualizações de arquivos recebidos ficam preservadas.

## Já recebido — não reenviar

- SDK/JDK/AVD e aparelho-alvo têm registros; não reenviar configuração inteira.
- WMF do player atual é Win64; preview retrato no PC não prova APK ou backend Android/iOS.

## Você pode preparar em paralelo

- Guardar modelo/SO reais e versão do build quando houver teste; registrar toque, orientação, safe area e interrupções.
- Pesquisa opcional futura deve ter fonte oficial/data/versão sobre mídias/plataformas; não instalar ou trocar SDK por iniciativa desta lista.

## Trabalho do desenvolvimento — não precisa virar pesquisa sua

- Manter interfaces independentes de plataforma e roteiros de teste reproduzíveis.
- Diagnóstico Android, empacotamento e aparelho apenas na etapa especificamente retomada.

## Dependências e aceites

- Nenhum Android será iniciado nesta rodada.
- iOS, assinatura, lojas, desempenho e determinismo no aparelho são validações próprias.

## Como entregar

Use recebidos/ deste grupo. Nome sugerido: AAAA-MM-DD_assunto_v02.md; identifique ID/versão, o que substitui, decisão/proposta/referência e origem. Entrega parcial é válida. Não apagar versões anteriores; Markdown pode ser versionado, imagens/vídeos e fontes grandes ficam locais fora do Git. Não reenviar material já recebido apenas para preencher uma lista.

[Central de necessidades](../NECESSIDADES-ATUAIS.md) · [Retestes](../../docs/projeto/RETESTES-ENTRADA-E-VIDEO.md) · [Escopo técnico entregue](../../docs/projeto/ESC-SIS-PVE-CONSOLIDACAO.md) · [Modelo](../MODELO-ENTREGA.md)

<details>
<summary>Guia anterior — histórico; não preencher novamente o que já foi respondido</summary>

> **Revisão 21/11/2026:** materiais recebidos desta área reconciliados na [consolidação vigente](../../docs/projeto/CONSOLIDACAO-2026-11-21.md). Não reenviar respostas ENT já fechadas. Novos arquivos finais podem continuar em recebidos; implementação e testes permanecem separados. Prioridade atual: abertura padrão Unreal; depois fila AUT.

# Mobile, dispositivos e desempenho

**Atualização20/11:** material desta área estudado; [matriz e pendências específicas](../../docs/projeto/REVISAO-ENTREGAS-2026-11-20.md). Guia abaixo preservado como roteiro; não precisa responder novamente o que já entregou. Revisão integrada ao planejamento, não ao código.

Prioridade: **P1 — reunir cedo**. Guia de preparação, não autorização de implementação automática.

## Já existente — não reenviar decisões fechadas

Só há validações Windows delimitadas. Janela vertical não muda plataforma; apresentação mobile ausente tem causa aberta.

## O que você pode reunir ou responder

- [ ] Informe modelo do celular, Android/iOS e versão, memória se souber, orientação preferida e aparelho principal de teste.
- [ ] Descreva o que chamou de modo mobile: onde ativou, imagem esperada e imagem que apareceu; uma captura com dados pessoais ocultos ajuda.
- [ ] Defina aparelhos mínimos desejados e prioridade Android/iOS/Windows; pode responder não definido.
- [ ] Informe espaço de instalação aceitável, preferência de qualidade/FPS e necessidade de jogar sem internet.
- [ ] Diga se haverá disponibilidade para instalar uma versão de teste quando o build existir; não envie credenciais, certificados ou chaves.

## Trabalho de desenvolvimento restante

Diagnóstico de toolchain quando necessário, primeiro build em aparelho, toque/áreas seguras, pausa/retomada, orientação, memória/GPU/bateria e desempenho medidos.

## Dependências e entrega

Pesquisa disponível agora; instalação/configuração só com autorização própria. Não comprar hardware por antecipação.

Coloque documentos/imagens/vídeos desta área em **recebidos/**, nesta pasta. Pode entregar parcialmente; use NÃO SEI / PROPOSTA / REFERÊNCIA / DECISÃO DESEJADA. Copie o modelo geral se ajudar. Não sobrescreva versões anteriores. Desde21/11,Markdown recebido é versionado por autorização do usuário; imagens/vídeos ficam locais, fora doGit.

[Instruções gerais](../README.md) · [Modelo](../MODELO-ENTREGA.md) · [Pendências vigentes](../../docs/projeto/PENDENCIAS.md).

[Revisão das sugestões e limites atuais](../../docs/projeto/MOBILE-PLANO-REVISAO.md): não precisa instalar BlueStacks; ferramentas/perfis devem ser verificados antes do uso. Canvas atual não tem Designer UMG; preview Windows não comprova Android/iOS.

</details>


</details>
