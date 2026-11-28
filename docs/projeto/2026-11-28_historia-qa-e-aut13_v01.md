# Piloto do Modo História e apresentação AUT-13

**Data:** 28/11/2026

## Modo História em QA

No RpgEngineProbe, abra **Terminal → Trem Regional → História (QA)** para acessar a estante e selecione **Último Embarque (QA)**. A saída da estante volta aos bilhetes do Terminal. Para diagnóstico, `-StoryQA` e **F3** continuam disponíveis. O mapa provisório tem sete nós no catálogo, cinco visíveis por linha, duas partes e três linhas narrativas. Mostra conexões e estados do nó. Nas janelas estreitas, organiza a trilha de cima para baixo.

1. Conclua o diálogo de chegada e entre no combate da linha escolhida.
2. Volte à trilha após perder, abandonar ou vencer. Uma vitória local concede três estrelas ao nó de combate. Os diálogos concedem uma estrela. A melhor nota de cada nó é preservada.
3. Abra o nó híbrido e o chefe. Ambos reutilizam sessões PvE existentes em instâncias exclusivas do piloto.
4. Troque de linha e confirme a visibilidade dos nós específicos. As estrelas dos nós comuns são compartilhadas.
5. Reabra a prévia e confira a retomada. O save do piloto fica em `Saved/QA/Story/station-v1.txt`. O formato versionado detecta valores inválidos e progresso incompatível com a sequência.

O Trem Regional oferece acesso ao piloto identificado como História (QA). A aba Trilhas permanece em breve. Arte de fundo, conteúdo canônico, dificuldade, marcos resgatáveis e mapas extensos ficam para as próximas etapas de História.

## AUT-13

A arena usa os eventos visuais existentes para mostrar início, impacto e resolução. A placa **VEZ** identifica o ator do turno. O impacto real do evento aparece em âmbar com o alvo, enquanto a seleção continua indicada pelo marcador no chão. A superfície limita o destaque ao último alvo de impacto da ação. **Movimento Reduzido** mantém o feedback estático. O som provisório do primeiro impacto é habilitado com `-CombatCueAudio`.

No reteste, conferir uma ação simples, uma ação em área e uma reação. Comparar texto, alvo selecionado, áudio e Movimento Reduzido. Animações de rig, efeitos e áudio autorais serão conectados posteriormente.

## Verificação e aceites

As 12 suítes nativas de apresentação passaram, incluindo desbloqueio, troca de linha, preservação de estrelas e leitura do formato de save. O RpgEngineProbe compilou em Win64 sem abrir o Editor.

A apresentação é consumidora dos eventos. O avanço das ações e o resultado continuam a cargo do combate existente. O aceite visual, o áudio em execução e a retomada por disco na Unreal seguem para reteste.
