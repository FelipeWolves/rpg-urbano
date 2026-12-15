# REG-IA-07 · Música, efeitos, vozes e vídeos

**15/12/2026** · [Governança](GOVERNANCA-IA.md) · [Central](../../scripts/README.md) · [Referência por SHA-256](../../scripts/regulatorio/midia-referencia.csv)

## Resultado da conferência local

26 arquivos em 18 referências binárias, além de uma prévia externa. As 16 referências pendentes incluem versões e importações da mesma obra. A comparação inicial encontrou zero divergências técnicas. O controle não concede autorização de uso.

| Uso | Evidência | Próxima ação |
|---|---|---|
| Batalha de Kouryshuu | OGG original do anexo preservado em entregas/08-audio-musica-e-dj/recebidos, fora do Git. Nome e MD5 coincidem com os metadados de spookloopable.uasset carregado por ProbeMedia.cpp. O anexo foi fornecido para teste. | Obter página original, autor, termos aplicáveis à versão recebida e crédito exigido, ou substituir antes de distribuir. O nome do arquivo não identifica a licença. |
| Chute de A Bola Perdida | [1skyland, Freesound 543167](https://freesound.org/people/1skyland/sounds/543167/) indica [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), reconferido em 15/12. WAV da pasta 07 e S_BolaChute coincidem pelos metadados de importação. ProbeStoryShelf.cpp usa o efeito. ProbeCredits.cpp identifica fonte, autor e licença. | Preservar registro e conferir de novo se a fonte mudar. Não estender a identificação a outros sons de bola. |
| Sonhando | Os dois startup.json selecionam paisagem e retrato. SHA-256 idêntico entre recebidos de 06, assets/runtime/video e Content/Presentation por orientação. Ambos têm pista de áudio. O manifesto registra criação ou geração própria declarada e os créditos citam a abertura. | Documentar imagem, música, voz se houver e autorizações de distribuição de cada componente. Vincular intervenções humanas quando aplicável. |
| Intro antiga | intro-desk.mp4 e intro-mobile.mp4 têm áudio e três cópias cada, incluindo Content. Não estão selecionados para a abertura atual. | Conferir inclusão no pacote e origem, ou planejar exclusão do pacote preservando as fontes. |
| Dez WAV adicionais | Recebidos em 07, Livro 1/A bola Perdida. Nomes e resumos na referência. Nenhuma importação individual identificada na triagem. | Solicitar origem por faixa antes de integrar. Preservar arquivos na localização atual. |
| Voz e prévia | Nenhuma voz avulsa identificada pela triagem. story-previews.json aponta ultimo-embarque-qa ao vídeo 44lawFCu0PA. | Verificar voz, música, autorização e modalidade de exibição da prévia. Conferir o conteúdo sonoro dos vídeos com o responsável. |

## Limites e revisão

A rotina percorre assets, data, entregas e Content da Unreal, exceto o arquivo privado de direitos. Compara extensões de mídia, marcadores de classes sonoras em uasset, nomes de importação, manifestos, uso em código e textos de crédito. MD5 serve apenas para comparar metadados legados de importação. A identificação da versão usa SHA-256. A triagem pode deixar passar sons sintetizados, bancos proprietários e vozes embutidas. Não examina o pacote compilado nem mede volume, mixagem ou desempenho.

Registrar evidências privadas com o [modelo de ativo](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md). Após mudança, revisar divergências antes de atualizar a referência manualmente. O crédito do chute não resolve as pendências de música. A percepção de impactos e o volume do dragão continuam na fila de áudio.
