# Validações do jogador · P1 e P2

**Cobertura atual até a P2-10F e o estudo TER-MOD-01.** A prévia do editor no Windows já permite começar. A r18 (`versionCode 18`) é anterior aos ajustes. Para testar as mudanças em EXE ou APK, aguarde um pacote interno autorizado que inclua a revisão correspondente. Registre a versão de cada teste, sem transferir o aceite entre aparelhos ou entre editor e pacote.

**Por onde começar.** No Editor Windows, confira primeiro as duas fachadas, o zoom, a caminhada e as rotas do Terminal. No S23, a decisão da r18 é independente. No Pixel e no S23, confira o conteúdo do pacote antes de testar. As fachadas HD estão excluídas do empacotamento atual. Os testes condicionais entram no total para planejamento, sem exigir uma nova compilação agora.

## Consulta por tópico

Escolha um assunto na tabela ou vá direto ao [Windows](#windows), ao [Android virtual](#android-virtual--pixel-7) ou ao [S23 Ultra](#samsung-galaxy-s23-ultra). Cada número indica quantas caixas continuam abertas. Uma mesma entrega pode exigir conferência nos três ambientes. O traço indica que não há uma caixa específica para aquele aparelho.

<!-- LOBO:validacoes -->
| Tópico | Windows | Android virtual | S23 Ultra |
|---|---:|---:|---:|
| Combate | [8](#pc--combate) | [4](#pixel--combate) | [4](#s23--combate) |
| Atlas e fichas | [4](#pc--atlas-e-fichas) | [2](#pixel--atlas-e-fichas) | [2](#s23--atlas-e-fichas) |
| Inventário e equipamentos | [2](#pc--inventário-e-equipamentos) | [2](#pixel--inventário-e-equipamentos) | [2](#s23--inventário-e-equipamentos) |
| Hub e Terminal | [11](#pc--hub-e-terminal) | [9](#pixel--hub-e-terminal) | [9](#s23--hub-e-terminal) |
| Vitrine e áudio | [2](#pc--vitrine-e-áudio) | [2](#pixel--vitrine-e-áudio) | [2](#s23--vitrine-e-áudio) |
| Pacote Windows | [1](#pc--pacote-windows) | — | — |
| Decisão da r18 | — | — | [1](#s23--decisão-da-r18) |
| **Total em aberto** | **28** | **19** | **20** |

**67 verificações pendentes** nos três ambientes.
<!-- /LOBO:validacoes -->

[Critérios de teste](#como-conferir-cada-ponto) · [Registrar resultado](#registro-do-retorno) · [Fila por esforço](PLANO-PRIORIDADES.md#plano-de-execução)

P2-04D e P2-04E são ensaios automatizados de laboratório. Não exigem um novo teste no celular. Antes de trocar de versão, confira a [política de preservação do perfil](POLITICA-VERSIONAMENTO.md).

## Windows

**Agora, na prévia do editor.** Use mouse em paisagem e repita a leitura dos controles no modo focado em retrato.

#### PC · Combate

- [ ] **P2-07C · Três frentes** — Terminal → Monotrilho → terceira página. Nas duas variantes, conferir frente do atacante, PV únicos, último pulso e próximo alvo local. O especial deve atingir as frentes vivas sem avançar a rotação. Somar as ações de cada frente e do chefe, comparar com o resultado e voltar à terceira página.

- [ ] **P2-07B · Equipes sequenciais** — Terminal → Monotrilho → segunda página. Jogar com fases e com kit fixo. Conferir equipe e integrante, aviso das duas trocas e continuidade dos PV do chefe. A contagem da equipe reinicia e o total segue. Abrir o resultado, comparar com a arena e voltar à segunda página.

- [ ] **P2-06 · Laboratórios** — No Terminal, embarcar no Monotrilho. Conferir a troca de onda e os contadores. Em Pontuação e Sobrevivência, abrir o resultado duas vezes, comparar o recibo e voltar à página de origem. Verificar também a nova tentativa. As faixas são experimentais, sem entrega de itens.

- [ ] **P2-05E · Windows, somente no Editor** — Terminal → Ônibus → Kouryshuu → Desafiar. Com Movimento Reduzido desligado, conferir cores, repouso, preparação do braço, três rastros até o alvo e retorno. Conferir também a vitrine original e a versão estática com Movimento Reduzido. Não procurar o movimento no EXE ou no APK atual.

- [ ] **P1-01 · Clássico** — Conferir as quatro câmeras com o elenco atualizado, a seleção e a volta ao ponto de origem. Testar pausa, término, nova tentativa, abandono e retorno ao Lab-Exp.
- [ ] **P2-01 · Escudos** — Conferir as camadas e o painel nos dois formatos com [Abrir-Inspecao.cmd](../../Abrir-Inspecao.cmd). Verificar também a equipe no Clássico e a barra superior do chefe em combate jogável quando houver proteção.
- [ ] **P2-02 · Habilidades** — Usar [Abrir-Piloto-Felipe.cmd](../../Abrir-Piloto-Felipe.cmd) para conferir a Vigília, os alvos e a ação direta. Usar o laboratório para habilidades condicionais e outros estados disponíveis.
- [ ] **P2-03 · Formações** — Conferir os seis primeiros casos da inspeção, trocar o tamanho da janela e testar o Clássico pelo Lab-Exp. Alternar contraste e Movimento Reduzido.

#### PC · Atlas e fichas

- [ ] **P2-08O · Jogo no Editor Windows** — Biblioteca → Atlas → Jackky → Marcha. Girar de frente, perfil e costas. Tocar uma vez para correr até parar e outra para andar até parar. Conferir os dois pulsos, dedos, dobra da manga, casaco, botas e retorno ao mesmo ponto. Em Smart, conferir concordância e reverência. Trocar de personagem no meio do passo e voltar. Com movimento reduzido, conferir repouso e giro. No Lab-Exp → Clássico, conferir o passo curto do Jackky, a volta após o ataque e a formação. Esta variante fica fora do pacote.
  - **Comparação opcional · P2-08N · Jackky na Unreal** — Abrir `build/qa-p2/pve08/lab-20261229-143208/JackkyLab.uproject` e reproduzir Idle, Start, Run, Stop, WalkStart, Walk e WalkStop em `Content/Ensaio`. Girar para frente e perfis. Conferir dobra da manga direita, dedos, pulsos, casaco, passada, apoio e retorno contínuo. Para inspecionar as poses em três ângulos, abrir marcha-completa/previa.html no laboratório novo (168 poses) ou marcha/previa.html para a amostra rápida. Ver marcha/comparacao.png no laboratório novo para comparar 5.8 e 5.9. A prancha histórica da UE 5.8 está em `build/qa-p2/pve08/lab-20261228-144821/marcha/comparacao.png`. Comparação opcional com o laboratório de origem da variante Marcha. O aceite visual será feito no jogo.
  - **Comparação opcional · P2-08J · Blender** — Abrir `build/qa-p2/pve08/jackky-passos/Jackky-Postura.blend` e pressionar Espaço. Conferir de frente e perfil as palmas, pulsos, cotovelos, apoios e caimento do casaco na saída e na volta dos dois movimentos. Usar apenas para diagnóstico. A prévia D serve para comparação. Sem teste no Android nesta etapa.
  - **Comparação opcional · P2-08D · Blender** — Rever a barra do casaco do Jackky em relação às botas, à cauda e às mãos em `build/qa-p2/pve08/Jackky-Barra.blend`. Referência anterior à Marcha.
- [ ] **P2-08D · Editor Windows** — Conferir a mão direita do Jovem Lobo ao iniciar a corrida, na emenda e perto de um quarto da passada. Girar o modelo e observar o polegar. Conferir também o retorno ao repouso. A cópia corrigida está restrita ao Editor.

- [ ] **P1-02 a 05 · Atlas** — Observar principalmente a mão esquerda de Jackky e Gib em repouso e na transição. Conferir os quatro modelos na mesma sessão e indicar as referências de cor aprovadas para comparação no Android.
- [ ] **P2-04F · Fichas por modo** — Alternar Padrão e Clássico no Atlas e conferir os dois inventários.

#### PC · Inventário e equipamentos

- [ ] **P2-04B · Inventários** — Testar na prévia do editor. Conferir o Selo e a mochila conforme o roteiro abaixo.
- [ ] **P2-04C · Equipamentos** — Conferir modo, leitura dos atributos e prévia do Selo conforme o roteiro abaixo.

#### PC · Hub e Terminal

**Aceite parcial do autor · 31/12/2026.** Com o mouse no Windows, aprovados Seguir Felipe, Navegar, Ir até, terceira e primeira pessoa, giro e aproximação. Os itens abaixo mantêm os casos complementares. Nenhum aceite transferido para a nova montagem ou outros aparelhos.

- [ ] **TER-MOD-01 · térreo** — Executar Testar-Terminal.cmd. Em Seguir Felipe, usar Rodoviária. Observar soleira, passagem sob a cobertura, pisos, iluminação e saída de ônibus. Parar e girar a câmera perto das bordas. Usar Praça frontal, depois Entrar junto ao Terminal para verificar os bilhetes 2D. Conferir o Hub habitual separado.

- [ ] **P2-10F · Vistas** — Em Foco e Panorama, alternar com V, andar com W, verificar o minimapa e a ausência do corpo na lente. Na elevada, ler os sete destinos e escolher o Terminal. Voltar ao ombro durante o percurso, conferir ângulo e rota, entrar com E e retornar. Repetir com Movimento Reduzido e conferir Navegar.

- [ ] **P2-10D · Teclado** — Em Seguir Felipe, testar WASD e Shift, girar com o botão direito enquanto avança e caminhar na diagonal junto à fonte. Interromper uma rota por clique, soltar e escolher outro ponto. Verificar parada ao perder foco e ausência de deslocamento por teclado em Navegar e Opções.

- [ ] **[TER-HD-01](#ter-hd-01--exterior-do-terminal) · Editor Windows** — Conferir as sete placas, inclusive Arena e Pub na direita, fachadas de dia e à noite, continuidade do piso e iluminação sob chuva. Acompanhar ida e volta dos dois veículos, com o monotrilho sobre a viga à esquerda e as rodas do regional sobre a via à direita. Repetir com Movimento Reduzido.

- [ ] **[BIB-HD-01](PRIORIDADE-2.md#bib-hd-01--biblioteca) · Editor Windows** — Comparar prédio vigente, HD e derivados disponíveis com o mesmo trajeto. Registrar qualidade, fluidez, memória e acesso. Aceites separados no PC físico e S23 Ultra. Emulador apenas complementar.
- [ ] **P2-10C · Seguir Felipe** — No Foco e Panorama, alternar entre seguir e navegar. Girar com botão direito no Windows ou um dedo no celular. Tocar no piso para caminhar e testar zoom sem iniciar outra caminhada. Circular a fonte e o quiosque, observar se a câmera atravessa objetos, corta o corpo ou treme. Repetir com Movimento Reduzido. Voltar às placas sem perder a posição.
- [ ] **P2-10B · Praça** — Clicar ou tocar no piso perto e longe, mudar o destino durante a passada e contornar a fonte em Panorama. Verificar pés, braços, giro, parada, bancos, árvores e postes. Conferir que pinça, arrasto, placas e menus não ordenam deslocamento. Testar retorno de um destino. Para a escada e o piso inferior, seguir a P2-10E.
- [ ] **P2-10E · Destinos** — Seguir Felipe → Ir até → Pub. Testar descida e subida, pés nos degraus, passagem pelo guarda-corpo e ângulo da câmera junto ao quiosque. Confirmar Entrar por clique ou toque, voltar e comparar posição, giro e zoom. Repetir para Terminal, Biblioteca, Arena, Games, Lab-Exp e Praça de acordo com os modelos do ambiente. Redirecionar no meio do caminho e conferir se nada abre sozinho. No PC testar também E.
- [ ] **P2-10A · Zoom** — No Windows usar a roda sobre a cidade. No Android usar dois dedos. Testar os dois limites, soltar um dedo sobre placa sem abrir destino, deslizar depois, tentar zoom sobre menus, trocar ala e alternar Foco e Panorama. Verificar o retorno a 1×, Movimento Reduzido e acesso aos destinos após aproximar.
- [ ] **P2-09A–H · Cidade** — Conferir os cinco comandos inferiores e destaque da ala em 100%, 125% e 150%, inclusive ao alternar 3D e 2D. Testar cada atalho superior antes e depois do tutorial, sem acionamento duplo ou perda de área de toque. No Foco e Panorama, conferir placas sem sobreposição aos botões, inclusive com texto ampliado. Entrar por Lab-Exp → Eventos → A Bola Perdida, voltar ao Lab e conferir Combate Clássico. Testar Terminal → História e retorno. Comparar dia e noite nas três alas e no Panorama. Observar brasão e bandeiras, ferro e vidro do Terminal, arcos, trem, Arena, piso e janelas junto à escada do Pub. Alternar seco, chuva, tempestade e secagem. Observar as poças em movimento, inclusive as bordas junto aos degraus, a leitura da porta sob o toldo e a luz das janelas laterais. Conferir se o brilho acompanha o olhar e se a água da fonte reage à chuva sem animar a escultura. Conferir se a distância separa as torres sem velar a praça, o céu ou as telas após sair do Hub. Conferir passada, giro, pausa e retorno dos dois mensageiros. Ativar Movimento Reduzido, sair e voltar. Testar toque nas placas, Entrada da História, retorno, chuva e Movimento Reduzido.

- [ ] **P2-04G · Terminal** — Conferir aproximação, embarque e retorno conforme o roteiro abaixo.

#### PC · Vitrine e áudio

- [ ] **P1 · Vitrine** — Reabrir o rascunho no mesmo perfil e conferir a configuração oficial em perfil existente e novo, na prévia e na vitrine comum. Usar um perfil de teste separado, sem apagar o save.
- [ ] **P1 · Áudio** — Comparar o efeito de teste com o impacto em combate e conferir os controles de música e efeitos.

#### PC · Pacote Windows

- [ ] **Depois, no EXE atualizado.** Registrar à parte os resultados dos fluxos acima acessíveis no pacote, com atenção ao elenco, aos comandos e à persistência. Os atalhos do editor não validam o EXE.

## Android virtual · Pixel 7

**Próximo APK interno com os ajustes.** Usar o emulador como referência de fluidez e comparar com a mesma versão no S23.

#### Pixel · Combate

- [ ] **P1-01 · Clássico** — Verificar entrada, câmeras, alvo, comandos por toque, pausa e saída em retrato.
- [ ] **P2-01 · Escudos** — Observar faixa, ícones e abertura do painel por toque, inclusive em barras curtas, no Clássico e em chefe quando disponíveis.
- [ ] **P2-02 · Habilidades** — Ensaiar toque curto, pressão longa, troca e recusa de alvo, consulta e retomada. Conferir a leitura e paginação com a tela em retrato.
- [ ] **P2-03 · Formações** — Conferir se o toque acerta os alvos vizinhos e os botões da borda após mudar o formato. Verificar as margens do recorte e da barra de gestos.

#### Pixel · Atlas e fichas

- [ ] **P1-02 a 05 · Atlas** — Conferir os quatro modelos ao toque, no giro e em repouso. Observar sumiços, cor e travadas ao alternar versões, especialmente Jackky Smart.
- [ ] **P2-04F · Fichas por modo** — Alternar Padrão e Clássico no Atlas e conferir os dois inventários.

#### Pixel · Inventário e equipamentos

- [ ] **P2-04B · Inventários** — Testar no próximo APK autorizado. Conferir o Selo e a mochila conforme o roteiro abaixo.
- [ ] **P2-04C · Equipamentos** — Conferir modo, leitura dos atributos e prévia do Selo conforme o roteiro abaixo.

#### Pixel · Hub e Terminal

- [ ] **TER-HD-01 · Condicional** — Somente em teste interno autorizado com os dois exteriores. Medir fluidez, carregamento e memória nas transições. Conferir leitura das placas e circulação dos trens. Registrar o perfil de detalhe.

- [ ] **[BIB-HD-01](PRIORIDADE-2.md#bib-hd-01--biblioteca) · Somente com HD autorizada e incluída no teste** — Comparar prédio vigente, HD e derivados disponíveis com o mesmo trajeto. Registrar qualidade, fluidez, memória e acesso. Aceites separados no PC físico e S23 Ultra. Emulador apenas complementar.
- [ ] **P2-10C · Seguir Felipe** — No Foco e Panorama, alternar entre seguir e navegar. Girar com botão direito no Windows ou um dedo no celular. Tocar no piso para caminhar e testar zoom sem iniciar outra caminhada. Circular a fonte e o quiosque, observar se a câmera atravessa objetos, corta o corpo ou treme. Repetir com Movimento Reduzido. Voltar às placas sem perder a posição.
- [ ] **P2-10B · Praça** — Clicar ou tocar no piso perto e longe, mudar o destino durante a passada e contornar a fonte em Panorama. Verificar pés, braços, giro, parada, bancos, árvores e postes. Conferir que pinça, arrasto, placas e menus não ordenam deslocamento. Testar retorno de um destino. Para a escada e o piso inferior, seguir a P2-10E.
- [ ] **P2-10E · Destinos** — Seguir Felipe → Ir até → Pub. Testar descida e subida, pés nos degraus, passagem pelo guarda-corpo e ângulo da câmera junto ao quiosque. Confirmar Entrar por clique ou toque, voltar e comparar posição, giro e zoom. Repetir para Terminal, Biblioteca, Arena, Games, Lab-Exp e Praça de acordo com os modelos do ambiente. Redirecionar no meio do caminho e conferir se nada abre sozinho. No PC testar também E.
- [ ] **P2-10A · Zoom** — No Windows usar a roda sobre a cidade. No Android usar dois dedos. Testar os dois limites, soltar um dedo sobre placa sem abrir destino, deslizar depois, tentar zoom sobre menus, trocar ala e alternar Foco e Panorama. Verificar o retorno a 1×, Movimento Reduzido e acesso aos destinos após aproximar.
- [ ] **P2-09A–H · Cidade** — Conferir os cinco comandos inferiores e destaque da ala em 100%, 125% e 150%, inclusive ao alternar 3D e 2D. Testar cada atalho superior antes e depois do tutorial, sem acionamento duplo ou perda de área de toque. No Foco e Panorama, conferir placas sem sobreposição aos botões, inclusive com texto ampliado. Entrar por Lab-Exp → Eventos → A Bola Perdida, voltar ao Lab e conferir Combate Clássico. Testar Terminal → História e retorno. Quando houver pacote autorizado com P2-09, conferir contraste das torres ao fundo e da lateral do Pub à noite, silhuetas, um mensageiro no perfil leve, pose parada em Movimento Reduzido, legibilidade dos degraus escuros no perfil leve, poças sem discos opacos ou cortes na escada, piso sem material padrão, fonte em Movimento Reduzido, vento, fluidez de transição e leitura das placas no perfil detectado.

- [ ] **P1-06 · Hub** — Comparar transições pelos botões e pelo arrasto nas bordas. Observar vento, folhas, nuvens e Movimento Reduzido nas três alas, em Foco e Panorama.
- [ ] **P2-04G · Terminal** — Conferir aproximação, embarque e retorno conforme o roteiro abaixo.

#### Pixel · Vitrine e áudio

- [ ] **P1 · Vitrine** — Conferir a revisão oficial após atualização e a velocidade da luz que sobe pelo dragão, antes muito lenta no virtual.
- [ ] **P1 · Áudio** — Ouvir o impacto com a música ligada, testar cada canal e a retomada após interrupção.

## Samsung Galaxy S23 Ultra

### Aceite da r18

#### S23 · Decisão da r18

- [ ] **Decisão final sobre a candidata instalada** — Registrar se aprova a r18 ou se algum problema ainda impede o aceite. Abertura, navegação, horários, chuva, escoamento e A1 já foram confirmados. A Rota Dourada 1-1 e 1-2, o save após reabrir e o selo equipado já estão aprovados. Não é preciso refazer esses percursos para dar essa decisão.

### Próximo APK interno com P1 e P2

#### S23 · Combate

- [ ] **P1-01 · Clássico** — Conferir as quatro perspectivas no aparelho, leitura de aliados e inimigos, alvo, área útil, toque e retorno ao Lab-Exp.
- [ ] **P2-01 · Escudos** — Confirmar legibilidade real das camadas, valores e duração, e a remoção do ícone ao zerar. Observar também escudos na equipe do Clássico e no chefe quando disponíveis.
- [ ] **P2-02 · Habilidades** — Conferir com personagens reais se tocar, segurar, soltar e trocar de alvo funcionam sem disparo indevido. Verificar passiva, recarga, silêncio, condição e paginação quando houver mais de uma página.
- [ ] **P2-03 · Formações** — No próximo APK, conferir as mãos, asas e pés junto ao HUD e o tamanho e precisão dos toques. Comparar contraste e Movimento Reduzido com a configuração normal.

#### S23 · Atlas e fichas

- [ ] **P1-02 a 05 · Atlas** — Comparar cores e estabilidade com o Windows. Conferir as mãos de Jackky e Gib, toque e textura do Igor, giro e enquadramento do Jovem Lobo. Verificar se Jackky e Gib permanecem visíveis.
- [ ] **P2-04F · Fichas por modo** — Alternar Padrão e Clássico no Atlas e conferir os dois inventários.

#### S23 · Inventário e equipamentos

- [ ] **P2-04B · Inventários** — Testar após atualizar o APK autorizado preservando os dados. Conferir o Selo e a mochila conforme o roteiro abaixo.
- [ ] **P2-04C · Equipamentos** — Conferir modo, leitura dos atributos e prévia do Selo conforme o roteiro abaixo.

#### S23 · Hub e Terminal

- [ ] **TER-HD-01 · Condicional** — Somente em teste interno autorizado com os dois exteriores. Comparar as duas linhas e as sete placas em Foco e Panorama. Observar calor, memória e estabilidade após alternar alas e clima.

- [ ] **[BIB-HD-01](PRIORIDADE-2.md#bib-hd-01--biblioteca) · Somente com HD autorizada e incluída no teste** — Comparar prédio vigente, HD e derivados disponíveis com o mesmo trajeto. Registrar qualidade, fluidez, memória e acesso. Aceites separados no PC físico e S23 Ultra. Emulador apenas complementar.
- [ ] **P2-10C · Seguir Felipe** — No Foco e Panorama, alternar entre seguir e navegar. Girar com botão direito no Windows ou um dedo no celular. Tocar no piso para caminhar e testar zoom sem iniciar outra caminhada. Circular a fonte e o quiosque, observar se a câmera atravessa objetos, corta o corpo ou treme. Repetir com Movimento Reduzido. Voltar às placas sem perder a posição.
- [ ] **P2-10B · Praça** — Clicar ou tocar no piso perto e longe, mudar o destino durante a passada e contornar a fonte em Panorama. Verificar pés, braços, giro, parada, bancos, árvores e postes. Conferir que pinça, arrasto, placas e menus não ordenam deslocamento. Testar retorno de um destino. Para a escada e o piso inferior, seguir a P2-10E.
- [ ] **P2-10E · Destinos** — Seguir Felipe → Ir até → Pub. Testar descida e subida, pés nos degraus, passagem pelo guarda-corpo e ângulo da câmera junto ao quiosque. Confirmar Entrar por clique ou toque, voltar e comparar posição, giro e zoom. Repetir para Terminal, Biblioteca, Arena, Games, Lab-Exp e Praça de acordo com os modelos do ambiente. Redirecionar no meio do caminho e conferir se nada abre sozinho. No PC testar também E.
- [ ] **P2-10A · Zoom** — No Windows usar a roda sobre a cidade. No Android usar dois dedos. Testar os dois limites, soltar um dedo sobre placa sem abrir destino, deslizar depois, tentar zoom sobre menus, trocar ala e alternar Foco e Panorama. Verificar o retorno a 1×, Movimento Reduzido e acesso aos destinos após aproximar.
- [ ] **P2-09A–H · Cidade** — Conferir os cinco comandos inferiores e destaque da ala em 100%, 125% e 150%, inclusive ao alternar 3D e 2D. Testar cada atalho superior antes e depois do tutorial, sem acionamento duplo ou perda de área de toque. No Foco e Panorama, conferir placas sem sobreposição aos botões, inclusive com texto ampliado. Entrar por Lab-Exp → Eventos → A Bola Perdida, voltar ao Lab e conferir Combate Clássico. Testar Terminal → História e retorno. Quando houver pacote autorizado com P2-09, comparar profundidade da cidade, janelas do Pub à noite, materiais secos e molhados, reflexos dos postes e da fonte, poças e escoamento perto do Pub, secagem junto à grelha e céu em Foco e Panorama. Verificar as rotas dos mensageiros junto à Biblioteca e ao Pub, toques e retorno ao Hub. Registrar flashes, cortes e tempo de quadro no perfil detectado.

- [ ] **P1-06 · Hub** — Priorizar os flashes brancos e engasgos no deslize normal e rápido perto das bordas, as nuvens irregulares e o vento fraco. Conferir Foco, Panorama e Movimento Reduzido.
- [ ] **P2-04G · Terminal** — Conferir aproximação, embarque e retorno conforme o roteiro abaixo.

#### S23 · Vitrine e áudio

- [ ] **P1 · Vitrine** — Conferir o perfil atualizado e a fluidez da passagem vertical do holograma em comparação com o virtual. Preservar o enquadramento já aceito.
- [ ] **P1 · Áudio** — Verificar se os impactos antes inaudíveis se destacam e se a redução da música é perceptível. Conferir silêncio e retomada.

## Como conferir cada ponto

### P1

- **Clássico** · Hub → Lab-Exp → Combate Clássico. Use o botão de câmera ou a tecla C no Windows. Percorra Lateral, Noroeste, Frente e Nordeste. Na Lateral e em Noroeste, aliados à direita com V ciano, inimigos à esquerda com losango vermelho. Conferir silhuetas, marcador de alvo, ATB e retorno dos pés após atacar. Testar abandono e término em tentativas distintas.
- **Atlas** · Biblioteca → Atlas. Girar para os dois lados e tocar até voltar ao repouso. Jackky Smart alterna concordância e reverência. Observar dedos, pulsos, mangas e casaco. Gib V2 deve correr sem puxar o tecido. Igor Mestiço v02 deve saudar com as mãos livres. Conferir também a resposta ao toque com Movimento Reduzido. Jovem Lobo deve correr no lugar sem sair do quadro. Em Igor e Jovem, procurar manchas ou cintilação durante o giro.
- **Hub** · Comparar o mesmo horário e enquadramento. Ver as nuvens com a câmera parada e em movimento. Cruzar as alas nos dois sentidos por botão e gestos lentos, normais e rápidos. Observar as seis árvores. No Android, Foco em retrato e Panorama em paisagem.
- **Vitrine** · Terminal → Ônibus → Ver chefes. Comparar com [a configuração oficial](VITRINE_CHEFES.md) de Kouryshuu, foco 0,70 e campo de visão 19°. No editor, usar Tools → LOBO → Personagens e Chefes. O rascunho é local. A revisão oficial chega aos demais aparelhos com a atualização do pacote. Se não houver perfil separado, deixar esse caso pendente.
- **Áudio** · Na batalha com Kouryshuu, testar Música e Efeitos em 0%, 50% e 100%, um canal por vez com o outro fixo. Comparar **Testar efeito** com um ataque que acerte. Pausar e retomar. Restaurar os níveis preferidos.

### P2

- **P2-01** · Na [inspeção do Windows](AUT-05-INSPECAO.md#casos-disponíveis), quatro toques em **Anterior** a partir de 1/17 levam a 14/17. Abrir **Detalhes**. Nos casos 14 a 17, esperar 10 + 150 pontos, depois 142 prateados, renovação para 160 e, por fim, 10 do padrão por um turno. A faixa respeita os 100/200 PV preenchidos. Nos casos 11 e 12, nenhum ícone após esgotamento ou expiração. No jogo, comparar a faixa com os pontos e turnos reais do painel, sem exigir os números da inspeção.
- **P2-02** · No Padrão, marcar um inimigo, trocar para outro e tocar numa habilidade pronta. Só o último alvo deve receber o golpe individual, sem confirmação. Tentar também habilidade primeiro com vários alvos possíveis. Escolher um aliado para um ataque deve preservar o turno. A proteção pessoal só se aplica ao lançador. Segurar por meio segundo e soltar, ou tocar em uma passiva ou habilidade indisponível, deve abrir a consulta sem agir. Conferir a descrição da Vigília, a condição de PV, o contador de recarga e a A1 disponível sob silêncio. Ao fechar, a ação automática pode retomar após a breve pausa normal.

- **P2-03** · Na inspeção do Windows, os seis primeiros casos usam marcadores sem ações. Verifique se as barras ficam identificáveis. Em combate jogável, toque no corpo e na barra de inimigos próximos. Confira o alvo e o espaço acima dos comandos. No Clássico, confira as quatro câmeras, selecione o alvo, ataque e observe o retorno. Abra **Itens** e os detalhes de cada aliado. Com Movimento Reduzido, confira a troca direta de câmera e a indicação do golpe sem avanço. Registre qual vista, formação e formato apresentou falha.

- **P2-04B** · Equipar o Selo no Padrão e reabrir. Conferir 31 PV e só um Selo após repetir 1-2. Em Lab-Exp → Clássico → Itens, confirmar que o Selo não aparece. Voltar ao Padrão, remover o Selo e reabrir para conferir o retorno a 30 PV e a posse preservada.

- **P2-04C** · Em Equipe / Save → Inventário, conferir a previsão de 30 PV sem Selo e 31 com ele. No Atlas, conferir a indicação do Padrão e o Selo de Felipe. Em desenvolvimento, alternar os catálogos e comparar Passo da Garoa (4 peças, Velocidade +25 pontos) com Garras do Asfalto Noturno (Ataque +28, Magia +10, Velocidade +2 e Chance crítica +5%). Conferir quebra de linhas e nomes locais. A consulta não deve conceder itens.

- **P2-04F** · No Atlas, girar Felipe e alternar os modos mantendo modelo e orientação. Conferir Tutorial e Piloto no Padrão, PV, ATQ, velocidade e SP do Lab-Exp no Clássico. Trocar de versão e de personagem sem perder o modo. Conferir Gib, Igor, Michel e Jackky, cuja ficha padrão ainda está em preparação. A seleção é só para consulta. Conferir a identificação no inventário, na mochila de batalha e nos catálogos, sem cortes ou sobreposição em retrato e paisagem. Verificar que o Selo do Padrão permanece inalterado após a consulta.

- **P2-04G** · No Hub 3D, testar Terminal em panorama e foco. Conferir aproximação sem cortes, bilhetes 2D e ausência de toque involuntário. Abrir Monotrilho → laboratórios e voltar aos bilhetes e ao Hub. Conferir também Trem Regional → História e Ônibus → chefes. Repetir com Movimento Reduzido e pelo Hub 2D, ambos sem aproximação. Em celular verificar recortes, tamanho físico dos toques (48 × 48 dp), fluidez entre alas e retorno ao enquadramento original.

## Registro do retorno

Marque apenas o que foi observado naquele ambiente. Se uma situação não puder ser provocada no pacote, registre **não disponível** e deixe a caixa aberta. Os cenários de inspeção e as entradas simuladas do editor não são atalhos do APK. Para cada falha, inclua o personagem, o gesto e o que aconteceu.

| Data | Ambiente e versão | Tela ou modo | ID e caso | Resultado ou ressalva |
|---|---|---|---|---|
| — | — | — | — | — |

[Entregas e aceites da P1](PRIORIDADE-1.md#fechamento-da-implementação) · [Acabamentos adiados](PRIORIDADE-1.md#acabamento-posterior) · [Ensaios da P2](PRIORIDADE-2.md#p2-01--escudos-e-efeitos) · [Pendências gerais](PENDENCIAS.md)

## Registro durante o desenvolvimento

Aplique a [validação incremental](POLITICA-VERSIONAMENTO.md#validação-incremental-por-impacto) também na prévia. Modelo para cada resultado:

- Funcionalidade e tipo de teste | data e responsável | ambiente e aparelho | commit e diferenças locais | build ou pacote, se houver | resultado e evidência.
- Revisão atual comparada | último teste efetivo | dependências examinadas | aplicável, revisar ou retestar | justificativa.

Não marcar caixas de outros ambientes com base nessa comparação.

Use a [Central de impacto](../../scripts/README.md#impacto-incremental) para capturar uma referência no momento do ensaio. Confirme a versão carregada e guarde o ID com o resultado. Consulte o último registro de cada caso com `pwsh -NoProfile -File scripts/Central.ps1 Impacto -Historico -Ambiente Editor`. Se o histórico estiver vazio, os aceites anteriores continuam nos registros originais. Não vincule retroativamente uma execução a uma captura posterior.

### TER-HD-01 · Exterior do Terminal

- [x] [Comparação original × HD no Editor](PRIORIDADE-2.md#comparação-da-praça-no-editor) em 31/12, oito pares e retorno dos bilhetes sob chuva com Movimento Reduzido.
- [ ] No Panorama verificar se a árvore prejudica a identificação da Biblioteca. No Centro conferir se a placa do Terminal deixa a entrada clara. Repetir aproximando a câmera. Avaliar especialmente a fluidez à noite.

- [x] Automação no Editor Windows · [Módulo e evidências](PRIORIDADE-2.md#ter-hd-01--terminal-e-praça) das oito vistas, placas, eixos dos dois veículos, chuva com movimento reduzido, bilhetes 2D, retorno e percurso de Felipe. A automação seleciona o destino a partir da placa interativa. O clique físico e cada destino permanecem para o jogador.


Os aceites humanos ficam nas seções [PC](#pc--hub-e-terminal), [Pixel](#pixel--hub-e-terminal) e [S23](#s23--hub-e-terminal). Use P2-04G para registrar as rotas dos bilhetes uma vez por ambiente. O [interior modular](TERMINAL-MODULAR.md) e a escolha automática entre 2D e 3D terão testes próprios quando implementados.
