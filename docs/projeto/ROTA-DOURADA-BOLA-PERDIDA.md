# Rota Dourada de A Bola Perdida

[Estado oficial do LOBO](ESTADO.md) · [Pendências e aceites](PENDENCIAS.md)

**Escopo aprovado.** O Volume 1 é a fatia vertical inicial. Os Volumes 2 a 4 entram em ondas posteriores, após estabilizar o ciclo principal. A [medição vigente da demo](PROGRESSO-GERAL.md) preserva os 55,72% de 10/12 como base de comparação. O recorte 1-1/1-2 da **Rota Dourada está funcionalmente fechado na r13**, com aceite do jogador no celular. O usuário confirmou o Samsung Galaxy S23 Ultra como aparelho do aceite físico da r13.

## Percurso e evidências

| Etapa | Situação | Critério de aceite |
|---|---|---|
| Abertura | Vídeo, som e chegada ao Hub 3D aprovados pelo jogador no celular na r13. | Pulo, volume e enquadramento de interface seguem no acabamento. |
| Hub → Terminal 2D | Acesso pelo Hub 3D, Terminal e entrada em História aprovados no celular. | Revisar legibilidade, áreas seguras e alvos de toque na rodada de acabamento. Terminal 3D adiado. |
| História → Volume 1 → A Bola Perdida | Mapa com artes próprias em retrato e paisagem e dez pontos provisórios, um por cena do roteiro. Os pontos 01 e 02 correspondem às etapas jogáveis 1-1 e 1-2. A 1-1 salva na última fala e abre a 1-2. A 1-2 leva ao 1×1 do Jovem Lobo contra o Elemental do Vento e salva na vitória. Os pontos 03 a 10 indicam cenas em preparação. | Seleção e conclusão das fases 1-1 e 1-2 confirmadas na r13. |
| Combate | Padrão com alvo e habilidade em dois toques. Clássico mantém ATB e a opção ClassicViewPattern. | Vitória pelo Padrão aprovada no celular. A cobertura do Clássico segue em execução própria quando o encontro estiver ligado. |
| Resultado → inventário → selo | Vitória, equipamento e selo único após repetir a fase aprovados na r13. | Aceite funcional concluído. |
| Fechar → reabrir | Reabertura da r13 restaurou as duas fases, o item e o selo equipado. Nova tentativa começou com 31 PV máximos. | Aceite funcional concluído no Samsung Galaxy S23 Ultra, conforme confirmação do usuário. |

## Dados e combate

O mapa de dez cenas está em ProbeStoryShelf.cpp. Os pontos 01 e 02 usam os dados de abertura e futebol. O catálogo genérico story-phase-plan.json não determina esses dez pontos. No encontro 1-2, bola-perdida-wind.json define 30 PV para o Jovem Lobo. O selo equipado acrescenta 5% com truncamento inteiro, totalizando 31 PV. O tutorial de laboratório em duas ondas é separado do duelo contra o Elemental do Vento.

## Histórico de validação

O protocolo inicial exigia **novo APK identificado pelo commit**, perfil de teste sem progresso prévio, execução sem atalhos de debug e registro do resultado de cada etapa. [Validações da r12](VALIDACAO-PRE-ALFA-R12-2026-12-10.md). A rodada interna r12 contém o recorte atual em EXE e APK, a partir do commit-base 6609d72 com as mudanças locais identificadas no manifesto SHA-256. A abertura até o hub passou no Windows nas duas orientações e no emulador com a GPU do computador. A r12 antecede a correção do save e o aceite funcional da r13. Na prévia Windows em 450 × 800, um perfil isolado confirmou Sonhando, Começar história, Trem Regional, as seis falas da cena 1-1, a passagem para o jogo de futebol, as quatro telas de 1-2 e a abertura do tutorial, sem atalhos de debug. Na prévia Windows em 1024 × 576, foram conferidos o narrador de corpo inteiro, a entrada no campo e o retorno à estante. O aceite posterior no celular está registrado abaixo.

**Mapa e save · 10/12/2026.** Em um perfil isolado, a prévia Windows em retrato abriu o mapa com 0/3, bloqueou a 1-2, manteve 0/3 ao sair do diálogo antes da conclusão e gravou 1/3 ao concluir a 1-1. A 1-2 abriu pelo próprio ponto e voltou ao mapa com 1/3 ao abandonar o tutorial. Após fechar o jogo, o mesmo perfil mostrou 1/3 em paisagem com a 1-2 disponível. Em teste automatizado posterior, a prévia Windows venceu o 1×1 duas vezes, voltou ao mapa, registrou um único selo, equipou e restaurou o avanço e o bônus na reabertura. O aceite posterior da retomada no Android está registrado na r13.

**Retorno da etapa 1-2 · 10/12/2026.** A prévia em retrato foi testada com um perfil novo e duas vitórias. A verificação releu o arquivo de progresso depois de voltar ao mapa, confirmou 2/10 cenas na captura da Unreal e reencontrou o selo equipado e seu bônus após encerrar e reabrir. Os efeitos breves do Elemental distinguem impacto, defesa e cura, acionados pelos respectivos eventos de combate.

**Falha de save na r12 · 10/12/2026.** O jogador confirmou abertura, Hub 3D, Terminal, História, Volume 1 e as falas de 1-1. Ao tocar em **Concluir etapa**, o mapa relatou falha de gravação. A r12 reproduziu o erro no Android virtual, com **0/10** após a conclusão. A correção move a gravação de História, conclusão do tutorial e selo para a pasta do próprio aplicativo Android e consulta o save anterior quando o arquivo novo está ausente.

**Aceite do jogador na r13 · 10/12/2026.** O jogador confirmou a conclusão das fases 1-1 e 1-2, a recompensa salva e o selo equipado. Ao sair das telas e voltar, o avanço das duas fases permaneceu. Após fechar completamente e reabrir o aplicativo, o progresso, a recompensa e o equipamento continuaram disponíveis. Na nova tentativa da 1-2, o Jovem Lobo começou com **31 PV máximos**. Após repetir a vitória, o inventário continuou com **um único Selo da Tempestade**. O aceite de progressão da r13 no celular está concluído. O jogador aprovou a audição e a adequação do som, além do desempenho percebido no percurso testado. A legibilidade em tela pequena precisa de ajustes e foi adiada a pedido do jogador.

## Materiais disponíveis e próximos recebíveis

O pacote foi encontrado em [07 → Livro 1 → A Bola Perdida](<../../entregas/07-cenarios3d-personagens-animacoes/recebidos/Livro 1/A bola Perdida>). Os arquivos originais permanecem nessa pasta.

- **Roteiro.** `Historia inicial - Tutorial.txt` já inclui o narrador, o chute, a proibição, a descida, a recuperação da bola e o epílogo. O jogo de futebol e a queda da bola entraram como cena de diálogo. O mapa segue as dez cenas na ordem do roteiro durante a validação. A divisão final em etapas e o conteúdo jogável a partir do ponto 03 continuam em elaboração. A fase 1-2 usa os parâmetros do roteiro: Elemental de Ar de nível 1 com 20 PV, defesa ao cruzar metade da vida e recarga de quatro turnos, cura de 10 PV com recarga de quatro turnos e ataque básico do Jovem Lobo de 15 antes da defesa. PV e velocidade do Lobo, além de ataque e velocidade do Elemental, são valores provisórios. Estão no [arquivo de encontro](../../data/presentation/bola-perdida-wind.json), separado do [roteiro do futebol](../../data/presentation/bola-perdida-football.json).
- **Arte.** Foram encontrados fundos nas duas orientações, mapas, o narrador base e variantes, jovem Lobo, menino, mães e elemental. O primeiro recorte usa `ceu-inicial.png`, `Cena inicial-desk.png` e `narrador-a-bola-perdida.png`. Na fase 1-1, o [roteiro](../../data/presentation/bola-perdida-opening.json) mantém o narrador de corpo inteiro. As expressões sorrindo, neutra e sem graça são encaixadas no rosto com bordas suaves. As mechas, a respiração e o gesto leve usam deformação local do retrato. Movimento reduzido mantém o movimento do corpo em repouso e troca as expressões diretamente. As três artes de rosto vêm da mesma pasta autoral e entram no preparo do pacote. Na cena 1-2, o Jovem Lobo aparece com um recorte transparente derivado da arte recebida, salvo como `jovem-lobo-recorte.png` junto ao original na pasta 07. O retrato tem entrada suave, respiração e movimentos independentes nas pontas das asas, na cauda e nas mechas. Movimento reduzido usa a mesma silhueta em repouso. O Garoto usa a arte 2D recebida. O Jovem Lobo usa a malha, o esqueleto e o material importados do material autoral. A corrida de aproximação usa uma variante de 1,25 s sem deslocamento horizontal acumulado. O Elemental usa a ilustração recebida durante este recorte. Nós, conexões e caixas de fala são desenhados pela interface sobre a arte limpa. O mapa exibe apenas avanço e disponibilidade das etapas.
- **Áudio.** O efeito de chute contra a parede (ID 543167, 1skyland) está publicado em [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), com origem verificada em 10/12/2026 na [página do efeito no Freesound](https://freesound.org/people/1skyland/sounds/543167/). Toca no momento do chute da cena 1-2 e segue o volume de efeitos. Foram encontrados `goodbye.wav`, `Lo-Fi Beats To Ride Dragons With.wav` e outras trilhas. Confirmar a origem e a licença das músicas e a disponibilidade de um clipe de quique utilizável. Registrar autoria e atribuição quando exigida. A escuta do efeito no jogo e a inclusão das trilhas ainda aguardam validação.
- **Próximas entradas.** Textos e fases em `10-universo-conteudo-textos/recebidos`, fundos 2D em `05-hub-identidade-e-arte2d/recebidos` e trilhas, efeitos e créditos em `08-audio-musica-e-dj/recebidos`. Origens podem continuar no Drive. A integração usa arquivos locais acessíveis.

## Controle Lean Six Sigma

Priorizar um recorte da rota por vez. Registrar no quadro existente o início, quando ficou testável, o motivo da espera e quais falhas reabriram o trabalho. Na rodada física, anotar **commit, APK, aparelho, etapa, resultado, evidência e causa da falha se conhecida**. Usar DMAIC sobre problemas repetidos em builds, áudio, persistência ou retestes. A faixa indicativa de 1,5σ a 2,5σ fica como hipótese do alinhamento. O projeto ainda precisa definir oportunidades de defeito e coletar ocorrências comparáveis antes de publicar um nível Sigma medido.

[Política de versionamento](POLITICA-VERSIONAMENTO.md) · [Fila técnica](2026-11-29_fila-tecnica-por-blocos_v01.md) · [Progresso](PROGRESSO-GERAL.md)

## Cadastro reutilizável de retratos 2D

Cada personagem tem um cadastro no [catálogo de retratos](../../data/presentation/retratos-historia.json). O roteiro indica o identificador no campo `actor`. O campo `speaker` continua sendo o nome exibido na caixa de diálogo. Cenas anteriores também conseguem encontrar o retrato pelos nomes listados em `speakers`. Trechos de ação como “O jogo” podem seguir apenas com texto.

Para cadastrar um personagem novo, coloque o PNG em `entregas/07-cenarios3d-personagens-animacoes/recebidos/retratos-historia` e inclua o identificador e o nome do PNG em `image`. Use `source` se o arquivo recebido tiver um nome diferente de `image`. Execute [sincronizar-retratos-historia.ps1](../../scripts/sincronizar-retratos-historia.ps1) para levar as artes e os roteiros à prévia local. O preparo do pacote usa a mesma lista. O Garoto usa o perfil padrão com a arte `menino1.png`.

```json
{
  "id": "garoto",
  "image": "garoto.png",
  "source": "menino1.png"
}
```

A animação padrão tem entrada suave ao trocar de personagem, respiração e um gesto curto a cada fala. Cada personagem pode acrescentar `regions`, com `center` e `radius` em coordenadas de 0 a 1 no retrato, `amplitude` em frações da largura e da altura, `frequency` em ciclos por segundo e `phase` em radianos. Para expressões recortadas, `faceRect` define o retângulo normalizado `[x, y, largura, altura]` sobre o corpo e `expressions` associa cada valor do roteiro ao PNG correspondente. Os perfis `narrador` e `asas` reaproveitam os ajustes específicos já feitos nesses retratos. Em Movimento reduzido, a pose fica em repouso e as trocas de expressão são imediatas.

O cadastro reutiliza PNGs prontos para uso. O recorte e a preparação de artes novas continuam sendo feitos na entrada do material.
