# Prévia do YouTube no Modo História

O piloto **Último Embarque (QA)** tem um botão **Assistir prévia**. O ID fornecido para o teste é **44lawFCu0PA**. O jogo abre uma tela interna com o player oficial e inicia a reprodução pelo controle do próprio YouTube. **Voltar ao capítulo** fecha o player e mantém a seleção da trilha. A prévia é opcional e o fluxo de história continua disponível sem ela.

A implementação usa o navegador da Unreal e o WebView do Android. A página local fornece a identificação do cliente necessária ao referido player. A versão de teste usa o identificador do projeto atual. Para distribuição final, verificar o identificador da plataforma e atualizar a origem se necessário. O piloto bloqueia janelas extras e mantém o botão do jogo fora da área do player.

[Vídeo fornecido](https://youtu.be/44lawFCu0PA) · [Requisitos de incorporação do YouTube](https://developers.google.com/youtube/terms/required-minimum-functionality)

## Catálogo de prévias

O arquivo data/presentation/story-previews.json associa IDs de vídeo a IDs estáveis dos contos em chapters e das fases de Último Embarque em pilotPhases. O piloto usa o ID ultimo-embarque-qa. Os contos oficiais mostram o botão quando houver uma associação no catálogo. As fases oficiais serão associadas quando entrarem no jogo.

A cópia usada na prévia fica em Content/Presentation/data/presentation/story-previews.json no projeto Unreal. Para experimentar uma edição, atualize essa cópia e reabra a prévia. A preparação do pacote inclui o arquivo canônico. O botão fica oculto quando o destino não possui uma entrada válida.

## Reteste

Abrir Terminal → Trem Regional → História → Último Embarque (QA) → Assistir prévia. Testar reprodução, áudio, retorno à trilha e retomada do capítulo. Conferir Windows e Android, incluindo janela estreita e ausência de conexão. A permissão de incorporação do vídeo precisa ser confirmada no player em execução.