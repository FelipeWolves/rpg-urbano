# Hub 3D · Evolução visual em seis frentes

**Atualização de 29/12/2026 · HUB / VIS / ART / AMB · Em curso**

O objetivo é dar à praça profundidade urbana, movimento natural e destinos fáceis de identificar. O panorama diurno do LOBO orienta a composição e a identidade. Dislyte é referência de acabamento e integração da interface.

[Estado oficial do LOBO](../../../docs/projeto/ESTADO.md) · [Pendências e aceites](../../../docs/projeto/PENDENCIAS.md)

A base de execução é a r18. No Android, o Hub abre em retrato. Panorama pede paisagem, inclusive em Opções. Focar uma área ou entrar num destino restaura o retrato. O iOS permanece em retrato.

A referência visual original veio de `0.5.56-alfa-candidata-hub-3d-animado-e-marcadores` (versionCode 17). Trabalhar sobre a revisão atual, preservando os [aceites posteriores e o kit urbano](2026-12-11_diretriz-acabamento-hub-3d.md), inclusive Panorama e horários da r18. O usuário já confirmou o Galaxy S23 Ultra como aparelho físico. O ciclo P2-09A começou no Editor. A validação visual está aberta. A validação física final da r18 permanece separada da futura entrega visual.

## Processo para os recursos 3D

1. **Tripo AI.** Identificar as lacunas do kit existente. Para gerar bases estilizadas de prédios, fachadas, marcos e objetos urbanos, apresentar antes a estimativa de créditos e aguardar autorização do usuário.
2. **Blender.** Antes da integração, limpar a topologia, ajustar escala métrica e pivô na base (Z = 0), organizar UVs sem sobreposição e preparar mapas Base, Normal e ORM por bake. Refinar silhuetas e encaixes sem deslocar âncoras, câmeras ou drenagem.
3. **Unreal.** Integrar no EditableHub / ProbeHub3D, ajustar por perfil de GPU (`LOBO_GPU_PROFILE`) e registrar mudanças e impacto na fluidez móvel. Manter o Terminal 2D como destino.

### Matriz HD e otimização por evidência

A [Biblioteca BIB-HD-01](../../../docs/projeto/PRIORIDADE-2.md#bib-hd-01--biblioteca) será o primeiro ensaio extremo. Preservar a matriz original do autor e aplicar a preparação no Blender somente em derivados. Priorizar o modelo inteiro com mapas originais. A versão modular é opcional e deve conservar transformação, UVs e materiais para comparação. Separar por grupos que possam ser ocultados de forma independente, como cobertura, fachada, ornamentos e interior. Evitar fragmentar cada detalhe. Só adotar redução de textura, simplificação ou Smart Mesh após demonstrar a necessidade ou a vantagem técnica. Validar no Windows e Android físicos antes de trocar o edifício vigente.

## Sequência e evidências

As seis frentes abaixo detalham o próximo ciclo visual. Usar o EditableHub, Felipe 3D e as oito peças do kit urbano como ponto de partida. Antes de detalhar as fachadas, conferir as linhas de visão das três alas com a câmera baixa atual e uma prévia da altura do ombro de Felipe. Preservar as âncoras dos destinos, os volumes de passagem, os desníveis e a drenagem.

Registrar a mesma ala e condição de luz antes e depois em retrato focado e Panorama horizontal. Para movimento, guardar uma sequência que mostre a transição. Adicionar os links de evidência à tabela. As novas câmeras têm verificações próprias abaixo.

| Frente | Trabalho e critério de conclusão | Retrato | Horizontal |
|---|---|---|---|
| 1 · Arquitetura e identidade | Compor um diorama urbano nas três alas com fachadas neoclássicas, estruturas industriais e fantasia contemporânea. Destacar a Biblioteca com brasão do lobo alado e estandartes roxos, o Terminal com ferro e vidro, a praça com fonte reflexiva e o viaduto com arcos de pedra. Refinar marquises, bordas e degraus. Conferir se cada marco é reconhecível com a sinalização oculta. | [Prévia PC](#prévia-p2-09a) | [Prévia PC](#prévia-p2-09a) |
| 2 · Profundidade da cidade | Separar praça e elementos próximos no primeiro plano, Terminal e viaduto no plano médio e arranha-céus ao fundo. Graduar contraste, atmosfera e névoa com a distância. Manter o céu visível nas aberturas e o primeiro plano nítido. Ao cruzar as alas, a cidade deve continuar sem cortes, obstruções ou véu sobre os acessos. | [Prévia PC](#prévia-p2-09a) | [Prévia PC](#prévia-p2-09a) |
| 3 · Materiais | Diferenciar pedra, vidro e ferragens por textura, rugosidade e resposta à luz. Pintar desgaste nas áreas de contato. Conferir bordas, sombras e oclusão nas bases. Comparar piso seco e molhado, água e metal sob a mesma luz para evitar brilho plástico uniforme. | [Prévia PC](#prévia-p2-09a) | [Prévia PC](#prévia-p2-09a) |
| 4 · Iluminação e cor | Aplicar âmbar e ouro (#F59E0B, #FACC15) nas fachadas e áreas de sol, azul-ardósia (#0F172A, #1E293B) nas sombras, ciano e turquesa nos neons, hologramas e refletores da Arena. Ajustar exposição e bloom para preservar detalhes claros. Conferir céu, duas camadas de nuvens, lua e estrelas no ciclo diário, noite clara, chuva e tempestade. | [Prévia PC](#prévia-p2-09a) | [Prévia PC](#prévia-p2-09a) |
| 5 · Vida urbana | Refinar o trem existente ao fundo e a água animada da fonte. Ligar bandeiras, folhas e partículas ao mesmo vento. Adicionar pequenas rotinas aos NPCs da praça, como caminhar, parar e observar, sem bloquear acessos. Preservar chuva, escoamento, totens e a respiração, olhar e postura do Jovem Lobo. Em Movimento Reduzido, manter poses naturais. | [Prévia PC](#prévia-p2-09a) | [Prévia PC](#prévia-p2-09a) |
| 6 · Interface integrada | Identificar História e Eventos com sinalização holográfica ligada às rotas disponíveis. Prever HUD de RPG no PC e interface de celular no mobile. Ajustar ícones, títulos, espaçamento e linhas de ligação. Verificar áreas seguras, texto ampliado e marcadores em movimento, sem cortes ou sobreposições. Manter alvos de pelo menos 48 × 48 dp no celular. | [Prévia PC](#prévia-p2-09a) | [Prévia PC](#prévia-p2-09a) |

## Prévia P2-09A

[Resultados e pendências por frente](../../../docs/projeto/PRIORIDADE-2.md#p2-09a--identidade-das-alas) · [Como repetir](../../../scripts/README.md#comparação-do-hub). As imagens locais documentam o primeiro passe no Editor Windows em 450 × 800 e 1024 × 576. O comparativo cobre a mesma ala e período. Os instantes do trem e do vento podem variar. As prévias ainda exigem aceite e testes nos aparelhos. O acabamento das superfícies e as [rotinas provisórias dos NPCs](../../../docs/projeto/PRIORIDADE-2.md#p2-09e--vida-urbana) avançaram nas etapas C a E. A [sinalização da etapa F](../../../docs/projeto/PRIORIDADE-2.md#p2-09f--sinalização-de-história-e-eventos) identifica a busca local no Lab-Exp. Conferir os acessos e concluir a apresentação por plataforma.

## Câmera e exploração por plataforma

As propostas abaixo são tarefas planejadas. A configuração da r18 continua sendo a referência até a implementação e o aceite de cada mudança. O Terminal de ferro e vidro é a fachada externa. Ao entrar, abrir o Terminal 2D.

### Android e Galaxy S23 Ultra

**P2-10 · [Controles de exploração](../../../docs/projeto/PRIORIDADE-2.md#p2-10--controles-de-exploração)** · Preservar Navegação e prever Exploração com Felipe. Caminhar por toque ou clique, correr por comando duplo ou distância, ajustar zoom por pinça ou roda nas vistas compatíveis e interagir por proximidade. Menus e gestos de câmera têm prioridade sobre o deslocamento.

- [ ] **HUB-MOB-01 · Próxima melhoria de navegação.** Manter entrada em retrato e Panorama manual em paisagem. Ao tocar em um marco como Biblioteca ou Terminal, interpolar posição, orientação e enquadramento até ele, com aceleração e desaceleração suaves. Distinguir toque de arrasto e preservar o acesso ao destino e a volta ao foco. Testar as duas direções, toques repetidos e Movimento Reduzido.
- [ ] **HUB-MOB-02 · Futuro.** Experimentar como abertura alternativa o panorama isométrico elevado com as três alas visíveis ao mesmo tempo e deslize lateral suave. Comparar a leitura dos marcos com a visão atual antes de decidir sobre a troca da abertura.
- [ ] **HUB-MOB-03 · Futuro.** Oferecer primeira pessoa opcional no parapeito do mirante, com o celular na mão de Felipe. Permitir contemplar o céu e a cidade e sair para a vista anterior. A interface móvel da frente 6 pode avançar independentemente desta cena.

### Windows

- [ ] **HUB-PC-01 · Entrada em terceira pessoa.** Preparar a locomoção de Felipe com WASD, câmera livre sobre o ombro controlada pelo mouse e acompanhamento suave. Validar colisão de câmera, degraus, limites da praça, animações de caminhada e repouso e acesso às três alas. Ao abrir menus, liberar o cursor e suspender o controle de movimento.
- [ ] **HUB-PC-02 · Troca manual.** Alternar entre a terceira pessoa, primeira pessoa para contemplação e panorama elevado para localizar e selecionar destinos com o mouse. Preservar a posição de Felipe e a orientação de retorno. Verificar transições junto às fachadas e o retorno de cada destino.
- [ ] **HUB-PC-03 · Orientação.** Integrar minimapa rotativo ao HUD de RPG e sincronizar os marcadores no cenário com o rumo da câmera e os destinos selecionáveis. Conferir a leitura nas três vistas e em janelas de proporções diferentes.

Os dois modos móveis futuros ficam fora do fechamento atual. As mudanças de câmera devem ser avaliadas por plataforma, preservando a navegação já aceita durante o desenvolvimento. Para o Android, comparar o perfil do S23 Ultra e o perfil do emulador conforme a autorização de testes. O iOS continua em retrato.

## Regressões a acompanhar

- **Frente 4.** Investigar o avanço irregular das nuvens no S23 Ultra com a câmera parada e em movimento. Usar o Windows como referência de fluidez.
- **Frente 5.** Tornar o vento perceptível no celular. Eliminar engasgos e flashes brancos em deslizes normais e rápidos junto às bordas, nas duas direções. Comparar com gestos lentos e botões. Preservar a volta ao retrato ao focar uma ala ou abrir um destino.

## Fechamento do ciclo

Somente após reunir os seis pares de evidências, gerar EXE e APK em uma única rodada pelo script local, sem pacotes intermediários. Instalar no Android virtual sem abrir o jogo nem executar testes automáticos ou de sessão. Esta regra substitui o reteste imediato no virtual previsto na diretriz anterior para este ciclo. Entregar o resumo com as evidências e aguardar a validação física do usuário no S23 Ultra. Qualquer rodada adicional no virtual depende da avaliação prévia do usuário sobre o limite disponível.
