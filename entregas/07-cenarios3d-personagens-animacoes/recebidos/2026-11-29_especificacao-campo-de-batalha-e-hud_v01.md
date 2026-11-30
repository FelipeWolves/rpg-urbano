# Especificação Técnica — Campo de Batalha, Câmera Híbrida e HUD (`BattleField & BattleHUD`)

**Projeto:** Mundus Lupis Disco (`LOBO`)  
**Versão de referência:** `v0.28-pre-alpha` (34,60% da demo integrada)  
**Data:** 29 de novembro de 2026  
**Objetivo:** Definir a estrutura espacial, os pontos de ancoragem (*sockets*), a câmera híbrida (`9:16` Mobile / `16:9` Desktop) e o contrato da HUD de batalha antes da entrada dos modelos 3D finais dos personagens e chefes.

---

## 1\. Princípio de Adiantamento sem Modelos 3D Finais

O campo de batalha deve ser montado sobre uma arquitetura **desacoplada entre malha visual e lógica/HUD**:

1. **Cenário Base Neutro:** O palco/arena é construído na Unreal Engine com iluminação, piso, profundidade espacial e *sockets* fixos antes da chegada das malhas definitivas.  
2. **Substituição Transparente (`Blockout` / *Billboard* → 3D Final):** Enquanto os modelos 3D finais não chegam, cada *socket* pode receber temporariamente um manequim *blockout* ou um *billboard* 2D/2.5D com a arte do personagem/chefe. Ao integrar os modelos 3D definitivos, apenas o *mesh* e o *anim blueprint* são trocados, sem alterar posições de câmera ou widgets de interface.  
3. **Respeito ao Núcleo C++20:** A arena e a HUD apenas refletem o estado simulado pelo núcleo determinístico (AP/iniciativa, HP, escudo, buffs/debuffs, fases de chefe e desfecho).

---

## 2\. Anatomia do Campo de Batalha e Pontos de Ancoragem (`Sockets`)

### 2.1 Formação e Geometria da Arena

* **Equipe Aliada (Terço/Metade Inferior):** Posicionada de costas ou em ângulo de três quartos em relação à câmera, em formação tática em arco ou **V invertido** para até 5 combatentes (`Ally_01` a `Ally_05`), com linha de frente/flancos e núcleo central evitando sobreposição visual.  
* **Oponentes / Chefes (Terço Superior):**  
  * **Encontro de Chefe / Guardião:** Âncora central ampla (`Boss_01`) em escala elevada sobre plataforma/estrado de destaque.  
  * **Encontro de Equipe / Ondas:** Até 5 âncoras inimigas (`Enemy_01` a `Enemy_05`) distribuídas em arco oposto.

### 2.2 Sockets Obrigatórios por Combatente

Cada combatente (aliado, inimigo ou chefe) deve expor três *sockets* padronizados na cena/personagem:

* `Socket_Feet` (Base no chão): Ancora o **anel luminoso de turno ativo**, sombras de contato e efeitos de piso.  
* `Socket_Chest` (Centro do torso/impacto): Ancora projéteis, cortes, *hitstop* visual e VFX de impacto.  
* `Socket_HeadTop` (Topo da cabeça/silhueta): Ancora o *Nameplate* flutuante (*World-to-Screen*) com nível, afinidade elemental, barra de HP/escudo e linha de buffs/debuffs.

---

## 3\. Enquadramento Híbrido: Mobile (`9:16`) vs. Desktop (`16:9`)

| Aspecto | Perfil Mobile (`9:16` Retrato) | Perfil Desktop (`16:9` Widescreen) |
| :---- | :---- | :---- |
| **Câmera Tática** | Enquadramento vertical com maior profundidade entre o chefe no topo e os aliados na base | Campo de visão horizontal mais amplo para acomodar os 5 aliados nos flancos sem compressão lateral |
| **Chefe / Oponentes** | Ocupa o terço superior com leitura clara da silhueta e pontos de impacto | Mantém presença central/superior com maior respiro lateral do cenário ao redor |
| **Painel de Comando Inferior** | Retrato destacado no canto inferior esquerdo \+ botões de habilidade (`A1`, `A2`, `A3`) \+ barra de AP na base | Mantém a mesma hierarquia de comando e barra de AP na base, aproveitando a largura extra sem inflar o centro |
| **Áreas Seguras e UI** | Respeitar *Safe Zones* para entalhes/bordas e *Movimento Reduzido* | Respeitar janelas estreitas e *Movimento Reduzido* |

---

## 4\. Contrato da HUD de Batalha (`BattleHUD`)

### 4.1 Topo (Modo Chefe / Guardião)

* Barra larga de **HP** do chefe com percentual visível e indicadores de fases/limiares quando aplicável.  
* Identificação do chefe e ícones de **PASSIVA** (não clicáveis, com inspeção ao tocar/clicar).  
* Contador central de **Ciclos / Turnos** (ex.: `CICLOS: 1/5`) e indicador de rodada/onda (`RODADA`).  
* Controles auxiliares no canto direito (pausa, velocidade de batalha, modo automático e histórico/log conforme habilitado).

### 4.2 Sobre o Campo (*World-to-Screen* por Combatente)

* **Anel de Turno Ativo:** Destaque visual em `Socket_Feet` apenas para o combatente com turno ativo no momento.  
* **Nameplate Compacto:** Nível, ícone elemental, barra de HP (com visualização distinta de escudo/camada protetora) e fileira de ícones de **Buffs / Debuffs** com contador de turnos/cargas.

### 4.3 Rodapé (Comando do Turno e Barra de AP)

* **Painel do Combatente Ativo:** Retrato do personagem ativo, nome, nível e **3 slots de habilidade** (`A1`, `A2`, `A3`), sinalizando claramente quando uma habilidade é **PASSIVA** ou está em recarga/bloqueio.  
* **Linha de Iniciativa (AP):** Barra horizontal na base da tela mostrando a ordem prevista de atuação dos combatentes em direção ao ponto de ação.

---

## 5\. Checklist de Entrega para o Agente (Quando Retomar)

1. Criar o *layout* base da arena (`BattleArena`) com os *sockets* `Socket_Feet`, `Socket_Chest` e `Socket_HeadTop` para aliados, inimigos e chefe.  
2. Configurar os dois *presets* de câmera (`9:16` e `16:9`) compatíveis com *blockouts*/*billboards* provisórios e troca futura para malhas 3D.  
3. Implementar o esqueleto da `BattleHUD` (barra superior de chefe, *nameplates* flutuantes, botões `A1/A2/A3` com estado `PASSIVA` e barra de AP inferior) ligada aos eventos do núcleo C++20.  
4. Garantir compatibilidade com *Movimento Reduzido* e áreas seguras.