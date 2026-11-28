# Capas literárias — acervo recebido e proposta de troca

**Data:** 28/11/2026  
**Estado:** as cinco capas do autor estão integradas à estante de História em QA. A edição física do Livro 1 é a variante do próximo piloto. Desbloqueio, seleção e correlação estão implementados no piloto de QA do Livro 1. Aceite visual em jogo pendente.

| Livro | Capa padrão proposta | Variante recebida |
| --- | --- | --- |
| 1 | [Edição do autor][v1] | [Edição física][v1f] |
| 2 | [Edição do autor][v2] | |
| 3 | [Edição do autor][v3] | |
| 4 | [Edição do autor][v4] | |
| 5 | [Edição do autor][v5] | |

## Seleção e desbloqueio

Na seleção de História, exibir a capa ativa do livro. Ao tocar em **Capas**, mostrar as variantes e o requisito de cada uma. A edição do autor é a opção inicial proposta. O Livro 1 serve de primeiro teste porque tem duas capas. O painel usa a conclusão do volume fictício Último Embarque para o requisito de QA. Saves anteriores com a edição física já liberada preservam o desbloqueio. Se a edição física ainda estiver bloqueada, a conclusão simulada gravada anteriormente não substitui as fases.

A condição proposta para desbloquear a capa da edição física é **livro completo e item de troca literária obtido na loja ou em batalha**. Uma vez desbloqueada, o jogador escolhe livremente entre as capas disponíveis. A preferência é individual por livro. O item é consumido ao desbloquear a capa pela primeira vez. Alternar entre capas já liberadas é gratuito. O desbloqueio e a preferência já têm persistência isolada de QA. A obtenção real do item e o save definitivo continuam em definição.

A conclusão do livro usa a progressão jogável. Cada capítulo exige todas as suas fases definidas. Livros com capítulos ainda sem fases não satisfazem o requisito no protótipo. O estado editorial do livro continua separado do progresso do jogador.

## Correlação no Atlas

Prever vínculos entre **personagem, conto, livro e variante de capa**. Quando a combinação tiver relevância narrativa, seus requisitos podem liberar uma recompensa ou um buff pelas Árvores de Correlação. O requisito de capa do vínculo é o desbloqueio. Qualquer capa liberada pode ficar selecionada. Os efeitos e seu alcance seguem para definição. O primeiro teste deve usar dados de QA e verificar que alternar a imagem não duplica resgates.

## Roteiro do piloto do Livro 1

No Hub, abra **Biblioteca → Capas do Livro 1 (QA)**. O mesmo painel também está em **Terminal → Trem Regional → História (QA) → Volume 1 → Capas (QA)**. As duas entradas compartilham desbloqueio, capa ativa e save. Em cada entrada, Voltar retorna à tela de origem. Em Último Embarque, conclua a chegada (diálogo e um dos três caminhos) e avance até vencer o Guardião da Plataforma. A primeira vitória registrada concede um item literário de QA ao voltar à trilha. Antes do epílogo, confira que o item está disponível e que a capa ainda está bloqueada. Conclua o epílogo e volte ao painel de capas. Com 2/2 capítulos, desbloqueie a edição física. Conferir o consumo de um item e que repetir um caminho não acrescenta capítulos. Escolha a edição física e volte à estante. Retorne ao painel, selecione a edição do autor e confirme que a edição física continua disponível.

Em **Biblioteca → Árvores de Correlação**, confira **Edição da Guardiã (QA)**. O vínculo exige os registros da Guardiã e dos Vigias e a edição física desbloqueada. A capa selecionada pode ser a do autor. O resgate gera um recibo fictício por sessão. O piloto salva o desbloqueio, o saldo do item, a capa escolhida, os registros e os recibos em `Saved/QA/Literary/progress-v1.txt`. A gravação usa um arquivo temporário. Se falhar, a ação fica sem efeito. Um save inválido ou ilegível é preservado e bloqueia novas gravações de QA nesta execução.

Feche e reabra a prévia. Confirme a capa escolhida, a edição física desbloqueada, o item consumido e o recibo já resgatado. Repita o encontro do Guardião antes e depois de consumir o item. O saldo fica em um enquanto o item estiver disponível e em zero após o desbloqueio. A regra também vale ao carregar os saves já existentes. O teste de retomada em jogo fica pendente.

[v1]: ../../entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/livro-01-autor.png
[v1f]: ../../entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/livro-01-edicao-fisica.jpg
[v2]: ../../entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/livro-02-autor.png
[v3]: ../../entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/livro-03-autor.png
[v4]: ../../entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/livro-04-autor.png
[v5]: ../../entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/livro-05-autor.png