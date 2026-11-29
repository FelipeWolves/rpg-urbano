# Games — minijogos do LOBO

O art. 8º da Lei nº 9.610/1998 exclui ideias, métodos e regras de jogos da proteção autoral. Código, textos, arte e áudio têm tratamento próprio. Um repositório público precisa de licença para conceder permissão de reutilização. O repositório original do 2048, por exemplo, concede licença MIT para o software coberto, com obrigação de manter os avisos em cópias ou porções substanciais. A implementação inicial do LOBO usa código próprio, sem dependências ou arquivos desses projetos.

[Lei nº 9.610/1998, arts. 7º e 8º](https://www.planalto.gov.br/ccivil_03/leis/l9610.htm) · [Documentação do GitHub sobre licenças](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository) · [Licença MIT do 2048](https://github.com/gabrielecirulli/2048/blob/master/LICENSE.txt)

| Minijogo | Mecânica para o LOBO | Estado |
| --- | --- | --- |
| Conexão de Trilhos | Girar trechos de via para ligar duas estações. Tabuleiro ferroviário próprio. | Piloto em código com uma fase, reinício e retorno a Games. |
| Cobrinha | Guiar uma sequência que cresce ao coletar itens, evitando colisões. Arte e regras de pontuação próprias. | Piloto local com setas, controles de toque, pausa e reinício. Aprovado na prévia. |
| Fusão | Combinar peças iguais em qualquer posição ou mover para casas vizinhas vazias. | Piloto 4×4 com meta de criar a peça 32. Regra de fusão aprovada na prévia. |
| Quebra-cabeça | Recompor uma ilustração do LOBO a partir de peças embaralhadas. | Piloto 3×3 com o panorama da Biblioteca, troca de duas peças e reinício. Aprovado na prévia. |
| Ritmo | Acertar entradas no tempo da música, com interface e mapas de notas próprios. | Piloto visual de quatro faixas, 12 notas e contagem de acertos. Compilado no Windows e com reteste de quatro faixas pendente. A versão musical depende de faixa autorizada, mapa de notas e calibração. |

O destino Games é independente do Pub e usa a mesma rota nos Hubs 2D e 3D. O piloto é local e reinicia ao abrir a fase. A prévia Win64 compilou e o código entrou na preparação do pacote. Pontuação persistente, recompensas e conexão com a evolução musical ficam para definições posteriores.

## Ritmo com quatro entradas

A versão musical terá quatro entradas de nota, distribuídas em quatro faixas. Cada evento do mapa de notas terá um instante na faixa musical e a faixa de entrada correspondente, numerada de 1 a 4. Uma música pode repetir essas quatro entradas ao longo da sequência. A escolha das teclas, a disposição dos alvos de toque e a calibração ficam para o teste com a faixa musical.

O piloto original de duas faixas foi testado. A revisão compilada usa as teclas D, F, J e K e quatro alvos de toque. A sequência de 12 eventos usa as quatro faixas. O piloto lê o mapa ao abrir Ritmo. O arquivo canônico é data/presentation/rhythm-pilot.json. Cada nota usa timeMs inteiro, em ordem crescente, e lane de 1 a 4. Para experimentar a edição na prévia, copie o mapa para Content/Presentation/data/presentation/rhythm-pilot.json dentro do projeto Unreal e reabra Ritmo. A preparação do pacote inclui automaticamente a versão canônica.

### Sincronização de áudio

O campo opcional **audioFile** aponta para um arquivo local MP3 ou MP4 com áudio, usando apenas o nome do arquivo com extensão. Guarde a faixa em assets/runtime/games na raiz do repositório. A preparação do pacote a copia para Content/Presentation/assets/runtime/games. Para a prévia, copie o áudio para o mesmo caminho dentro do projeto Unreal e atualize também a cópia do JSON.

Os tempos das notas são relativos ao início da faixa. A partida musical usa a posição real do player para posicionar as notas e julgar os acertos. A rodada espera a reprodução e encerra a faixa ao concluir, reiniciar, sair ou perder foco. Sem audioFile, o piloto visual usa o relógio do jogo. A faixa autorizada, o mapa correspondente e a validação de latência no Windows e Android estão pendentes.

## Aceite da prévia e reteste

O usuário aprovou o piloto de Conexão de Trilhos na prévia. O roteiro abaixo fica para a regressão dos próximos pacotes.

Abrir Games pelos dois Hubs, selecionar Conexão de Trilhos, girar por clique e toque, completar a rota, reiniciar e voltar por botão ou Esc. Conferir leitura em janela estreita e em Movimento Reduzido.