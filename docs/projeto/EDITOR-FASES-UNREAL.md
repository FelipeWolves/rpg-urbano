# Autoria de fases e visuais na Unreal

## Dentro do jogo

Na prévia de desenvolvimento, use **Editar jogo** no Hub. O menu tem **Editar fases** e **Editar Kouryshuu**. O mapa de *A Bola Perdida* tem um acesso próprio a **Editar fases**. A vitrine de Kouryshuu tem o botão **Editar vitrine**.

### Criar e publicar uma fase

1. Escolha um nó de 03 a 10 em **Fase e publicação**. Um nó com fase publicada carrega a versão salva. Um nó novo abre com duas ondas de exemplo.
2. Em **Ondas e inimigos**, adicione ou remova ondas, até o máximo de cinco, escolha Eco 1 ou Eco 2 e ajuste PV e ataque. Em **Fase e publicação**, ajuste o limite de ações e a recuperação da equipe.
3. Use **Testar batalha** para jogar o rascunho. O fim da tentativa devolve ao editor com os mesmos valores.
4. Use **Publicar no nó** para salvar a fase local. Em **Abrir mapa do conto**, toque no número escolhido para jogar a fase publicada. Uma nova publicação atualiza a fase local desse nó. As cenas 01 e 02 e o progresso oficial da História usam seu próprio save. Nas fases locais, o resultado serve para conferir a batalha.

### Ajustar Kouryshuu

A vitrine mostra a prévia 3D enquanto você ajusta distância, altura do foco, campo de visão, ângulo inicial e giro automático. A aba **Efeitos** controla o holograma, o brilho, a velocidade da varredura e a opacidade. **Salvar rascunho** guarda a aparência no perfil de teste. Na prévia do Editor, **Publicar no projeto** grava o padrão de Kouryshuu para as próximas versões. Em Development instalado, **Abrir oficial** retorna à configuração que veio no pacote.

As fases publicadas e a aparência local da vitrine compartilham um slot de autoria independente, `lobo-autoria-local-v1`, na pasta de autoria do perfil em uso. No estado atual, cada instalação tem seu próprio perfil. Material, malha e animações autorais seguem sendo editados pela Unreal.

**Diretriz de publicação da vitrine.** O Editor publica o enquadramento, giro e efeitos de Kouryshuu na configuração do projeto. Uma alteração publicada pelo autor deve prevalecer em todas as telas que exibem a vitrine, em todos os aparelhos e nos ambientes futuros de produção. Os rascunhos locais continuam disponíveis para testar ajustes antes de publicar. [Contrato de vitrine](VITRINE_CHEFES.md#publicação-da-configuração-oficial)

## Editor de Fases na Unreal

Abra o projeto pelo atalho Abrir-Editor. No menu **Tools → LOBO → Editor de Fases**:

1. Clique em **Nova fase** para criar uma cópia jogável de BattleArena em **Game → Fases**. Para retomar um mapa salvo, abra-o pela Gaveta de Conteúdo e clique em **Carregar fase aberta**.
2. Edite as ondas, os inimigos, PV, ataque, limite de ações e recuperação. Os pontos de ancoragem da arena podem ser movidos no próprio mapa.
3. Use **Validar e salvar** para gravar o mapa e **Testar batalha** para jogar a fase com as âncoras editadas.
4. Selecione um nó e clique em **Publicar no jogo local** para salvar as alterações do mapa e exportar as regras da batalha para o mapa de *A Bola Perdida*. Reabra a prévia com o mesmo perfil. O nó usa a arena normal. Para conferir o posicionamento específico do mapa, use o teste do Editor.

O catálogo piloto tem dois Ecos. Seleção de equipe, múltiplos inimigos por onda e publicação em outros capítulos seguem na expansão.

## Personagens e Chefes na Unreal

Em **Tools → LOBO → Personagens e Chefes**, escolha um personagem ou Kouryshuu. Para personagens, a aba edita malha esquelética e materiais e oferece acesso às animações disponíveis.

Para Kouryshuu, a aba edita uma cópia dos parâmetros da vitrine. Ajuste holograma, rotação, ângulo, distância, altura e campo de visão e use **Salvar ajustes** e **Prévia 3D**. Para editar cores, linhas e parâmetros completos do holograma, use [o material da vitrine](VITRINE_CHEFES.md).

## Verificação do ciclo de autoria

O teste automatizado da aba **Editor de Fases** criou uma cópia da arena, editou duas ondas e o limite de ações, salvou e reabriu o mapa na Unreal. A publicação salvou uma última edição no mapa e gravou as regras no nó 07. Uma nova execução do jogo leu o mesmo perfil isolado, acionou a área de toque do nó 07, concluiu as duas ondas e retornou ao mapa. O progresso oficial do conto permaneceu em 0 nesse perfil de teste.

A recuperação entre ondas usa a política de reinício de estado da equipe. Quando a opção está desligada, a fase preserva a vida e o estado definidos pela política já usada pela batalha em ondas.
