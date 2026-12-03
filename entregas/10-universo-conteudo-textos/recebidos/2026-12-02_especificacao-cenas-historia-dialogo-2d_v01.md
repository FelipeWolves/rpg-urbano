# **Especificação Técnica — Sistema de Cenas de História e Diálogos 2D (Padrão Visual Novel / Dislyte)**

Projeto: Contos de um Lobo na Cidade (LOBO / Mundus Lupis Disco)  
Versão de Referência: v0.28-pre-alpha  
Data: 2026-12-02  
Destinatário: Agente de Desenvolvimento (Unreal Engine / UMG / C++20 / Dados Narrativos)  
Status: Proposta Arquitetural para Análise e Preparação de Código

---

# **1\. Objetivo e Diretrizes para o Agente**

Este documento especifica a arquitetura e a implementação do **Sistema de Cenas de História e Diálogos 2D** para o projeto *Contos de um Lobo na Cidade*. Inspirado na apresentação narrativa visual novel de jogos como *Dislyte*, o sistema utiliza ilustrações 2D de fundo, retratos (portraits) dos personagens em camadas no palco e uma caixa de diálogo responsiva na parte inferior da tela.

O objetivo principal é prover um fluxo narrativo leve, orientado a dados (*data-driven*), que sirva de ponte entre a navegação no Hub 3D (Biblioteca/Cidade) e os confrontos na *BattleArena*.

## **Instruções Principais para o Agente:**

1. **Análise de Código e Estrutura Existente:** Mapear a base de código C++20 atual, a hierarquia de Widgets UMG e o pipeline de carregamento de dados narrativos do projeto para garantir integração sem atrito.  
2. **Compatibilidade Multiplataforma e Acessibilidade:** Garantir suporte nativo a layouts responsivos em proporções 9:16 (Mobile) e 16:9 (Desktop), conformidade estrita com *Safe Zones* de dispositivos móveis e suporte ao modo de **Movimento Reduzido** (*Reduced Motion*).  
3. **Preparação Modular:** Estruturar as classes C++20, os blueprints de interface (`WBP_StoryDialogue`) e os schemas JSON/DataTable de maneira desacoplada, permitindo a criação e iteração de conteúdos narrativos sem necessidade de recompilação do executável.

---

# **2\. Arquitetura Visual em 4 Camadas (Padrão UMG)**

A interface da cena narrativa é dividida em 4 camadas principais organizadas hierarquicamente no UMG (Z-Order 0 a 3), garantindo clareza visual, facilidade de manutenção e suporte a animações independentes.

| Camada | Nome | Responsabilidade Principal | Comportamento e Restrições Visual |
| :---- | :---- | :---- | :---- |
| **Layer 1** | Background (Cenário de Fundo) | Exibição da ilustração do ambiente em tela cheia. | Suporte a variantes 9:16 e 16:9 (ou recorte inteligente). Suporta transições suaves de fade. **Regra:** Animações de pan/zoom/shake devem ser desativadas se o perfil de *Movimento Reduzido* estiver ativo. |
| **Layer 2** | Character Stage (Palco de Personagens) | Exibição de até 3 retratos simultâneos (Esquerda, Centro, Direita). | Utiliza assets 2D transparentes (padrão 1254x1254px). Destaca o falante ativo (100% brilho, escala \~1.03x, Z-Order superior) e atenua ouvintes (60% brilho, escala 1.0x). Suporta troca de expressões/variantes via código. |
| **Layer 3** | Dialogue HUD (Caixa de Diálogo) | Apresentação do texto, emissor e controles do jogador. | Ancorado no rodapé respeitando *Safe Zones*. Texto com efeito *typewriter* (velocidade configurável \+ conclusão instantânea ao tocar). Controles superiores: Avançar, Auto-Play, Log/Histórico e Pular Cena. |
| **Layer 4** | Flow Triggers (Gatilhos de Fluxo) | Gerenciamento de transições de entrada/saída e trocas de cena. | Manipulação de overlays de transição (*fade to black*) e execução dos gatilhos de encerramento de cena (ex.: transição suave para a *BattleArena* ou retorno ao Hub). |

## **2.1 Detalhamento das Regras de Apresentação da Layer 2 (Character Stage)**

* **Slotting System:** Três posições fixas de ancoragem horizontal no UMG: `Left` (20% W), `Center` (50% W) e `Right` (80% W).  
* **State Highlights:**  
  * **Active Speaker:** `RenderOpacity = 1.0`, `Scale = (1.03, 1.03)`, `Z-Order = 2`.  
  * **Inactive Speaker:** `RenderOpacity = 0.6`, `Scale = (1.00, 1.00)`, `Z-Order = 1`.  
  * **Hidden/Empty Slot:** `Visibility = Collapsed` ou `RenderOpacity = 0.0` com animação de fade.

## **2.2 Detalhamento do Layout da Layer 3 (Dialogue HUD)**

* **Desktop (16:9):** Restrição de largura máxima da caixa de texto (ex.: max 1200px centralizados) para evitar linhas excessivamente longas que dificultem a leitura.  
* **Mobile (9:16):** Expansão da largura para 92% do viewport, ajustando a caixa de distintivo do nome do personagem (*Speaker Badge*) acima do painel principal para maximizar a área útil do texto.

---

# **3\. Contrato de Dados Narrativos (Schema JSON / DataTable)**

O sistema consome dados estruturados em JSON (exportáveis para `UDataTable` na Unreal Engine). O schema abaixo garante o desacoplamento total entre o conteúdo escrito e os sistemas de renderização.

## **3.1 Exemplo de Payload JSON (`scene_conto_01_intro.json`)**

```
{
  "scene_id": "scene_conto_01_intro",
  "chapter_id": "conto_01_a_bola_perdida",
  "title": "A Bola Perdida - Encontro no Bairro",
  "default_bg_desktop": "TEX_BG_RuaSuburbana_16x9",
  "default_bg_mobile": "TEX_BG_RuaSuburbana_9x16",
  "bgm_id": "MUS_Bairro_DayTheme",
  "steps": [
    {
      "step_index": 0,
      "speaker_id": "felipe",
      "speaker_name": "Felipe",
      "speaker_side": "LEFT",
      "left_character": {
        "portrait_id": "TEX_Portrait_Felipe",
        "expression": "neutral"
      },
      "right_character": {
        "portrait_id": "TEX_Portrait_Filhote",
        "expression": "curious"
      },
      "text": "Você viu para onde aquela bola foi? Ela passou correndo perto do beco...",
      "sfx_id": "SFX_Footsteps_Concrete",
      "bg_override": ""
    },
    {
      "step_index": 1,
      "speaker_id": "filhote",
      "speaker_name": "O Filhote",
      "speaker_side": "RIGHT",
      "left_character": {
        "portrait_id": "TEX_Portrait_Felipe",
        "expression": "worried"
      },
      "right_character": {
        "portrait_id": "TEX_Portrait_Filhote",
        "expression": "alert"
      },
      "text": "Eu vi! Mas tem algo esquisito se movendo naquelas sombras. Cuidado, Felipe!",
      "sfx_id": "SFX_Growl_Low",
      "bg_override": ""
    }
  ],
  "on_complete": {
    "action": "START_BATTLE",
    "target_id": "enc_battle_01_shadows",
    "arena_id": "ARENA_Beco_01",
    "party_preset_id": "PARTY_Felipe_Filhote"
  }
}
```

---

# **4\. Requisitos Técnicos e Restrições do Projeto**

1. **Desacoplamento de Dados e UI:** A classe C++ responsável pelo gerenciamento narrativo (`UStoryDialogueController`) deve ser completamente agnóstica em relação aos assets de UI finais. Ela consome a estrutura de dados e emite delegados/eventos (`OnStepChanged`, `OnSceneCompleted`) para a UMG.  
2. **Responsividade Multiplataforma:**  
   * Suporte às proporções **9:16 (Mobile)** e **16:9 (Desktop/Console)** via UMG Anchors e Size Boxes dinâmicos.  
   * Uso obrigatório de *Safe Area Widgets* ao redor da Layer 3 e dos botões de ação superior para prevenir sobreposição com entalhes (*notches*) e barras de navegação de sistemas operacionais móveis.  
3. **Acessibilidade:**  
   * **Movimento Reduzido (Reduced Motion):** Quando a flag do sistema para movimento reduzido for `true`, transições de entrada de personagens, tremores de tela (*camera shake*) e efeitos de zoom devem ser substituídos por fades simples ou cortes diretos sem interpolação de movimento.  
   * **Tipografia e Contraste:** Uso de fundos semitransparentes escuros (mínimo de 80% de opacidade) atrás do texto de diálogo para garantir alta legibilidade sobre fundos claros.  
4. **Desempenho e Gerenciamento de Memória:**  
   * Reutilização da biblioteca existente de retratos 2D (1254x1254px).  
   * Implementação de carregamento assíncrono de soft references (`TSoftObjectPtr<UTexture2D>`) para fundos e portraits, evitando picos de consumo de memória RAM/VRAM ao transicionar entre cenas longas.

---

# **5\. Checklist de Análise e Preparação de Código para o Agente**

O agente de desenvolvimento deve seguir os passos estruturados abaixo para a implementação completa do sistema:

- [ ] **Passo 1: Mapeamento do Repositório**  
  * Mapear a localização atual dos arquivos de script e estados no repositório (`src/` e `data/`).  
  * Identificar os subsistemas existentes de gerenciamento de estado do jogo (*GameState* / *GameInstance*).  
- [ ] **Passo 2: Definição de Data Structs e Parser C++20**  
  * Criar as estruturas de dados C++ (`FStorySceneStep`, `FStorySceneConfig`, `FStoryCompletionAction`).  
  * Implementar o parser JSON e/ou integração com `UDataTable` para carregar a cena por `scene_id`.  
  * Expor funções de consulta e eventos via `BlueprintCallable` e `BlueprintAssignable`.  
- [ ] **Passo 3: Construção da Base do Widget UMG (`WBP_StoryDialogue`)**  
  * Montar a hierarquia visual respeitando as 4 camadas (Background, Character Stage, Dialogue HUD, Flow Triggers).  
  * Configurar as ancoragens responsivas para 9:16 (Mobile) e 16:9 (Desktop) utilizando *Safe Zones*.  
  * Implementar a lógica visual do falante ativo (destaque de opacidade/escala).  
  * Criar os componentes de interface dos botões superior/lateral: `Auto-Play`, `Log/Histórico` e `Pular Cena`.  
- [ ] **Passo 4: Implementação do Controlador de Fluxo (`StoryDirector` / `DialogueManager`)**  
  * Conectar o fluxo da aplicação: `Biblioteca / Hub -> Cena de História -> BattleArena -> Pós-Batalha`.  
  * Garantir o tratamento adequado da ação `on_complete` para disparar as transições corretas de nível ou combate.  
- [ ] **Passo 5: Validação da Cena Piloto**  
  * Criar uma cena narrativa de teste curta (exemplo: introdução da missão *A Bola Perdida* com Felipe e O Filhote).  
  * Testar o ciclo completo em execuções com resoluções de desktop (16:9) e telas virtuais móveis (9:16).  
  * Validar a alternância da opção *Movimento Reduzido*.

