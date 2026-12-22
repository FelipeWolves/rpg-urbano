# **Diretrizes Alinhadas — Inventário, Balanceamento, Modos e Hub 3D**

Projeto: **Contos de Um Lobo** (`rpg-urbano`)  
Data de consolidação: 21/12/2026  
Objetivo: Consolidar em um único documento de referência as decisões tomadas sobre fonte de dados no Obsidian, inventário separado por modo, regras de balanceamento (TTK e orçamento dinâmico por evolução), sinalização de modos e papel oficial do Hub 2D vs. Hub 3D.

# **1\. Fonte Única da Verdade (Obsidian e Exportação)**

* **Obras no cofre:** *O Nascimento de um Lobo* (47 capítulos concluídos), *Contos de um Lobo na Cidade* (Vol. 1 em andamento) e *O Observador Solitário*.  
* **Fluxo de revisão com IA:** Rascunhos iniciais podem ser criados no ChatGPT, mas a auditoria de consistência (contradições, datas, detalhes não confirmados no texto) deve ser feita localmente no Obsidian via Codex, sempre restringindo o contexto com `@` apenas à ficha e aos capítulos da obra correspondente.  
* **Ponte para o jogo (`P2-04` — Inventário / Itens):**  
  * As fichas de personagens (`Livros/Personagens/`) mantêm a seção fixa `## Acessórios e Equipamentos`.  
  * Apenas itens/acessórios que entram no jogo ganham nota dedicada em `Jogo/Itens/`, com link de volta para o portador (ex.: `[[Kanda]]`).  
  * Metadados mínimos de exportação: `id_item`, `origem_canonica`, `modo_alvo` (`classico`, `padrao` ou `cosmetico_ponte`) e `portador`.

# **2\. Arquitetura de Inventários: Padrão vs. Clássico**

* **Regra de ouro:** *O cânone compartilha ID, identidade e arte; a matemática de combate e os inventários de gameplay nunca se misturam.*  
* **Inventários apartados por modo:**  
  * **Modo Padrão (estilo *Dislyte* / *gacha*):** Cofre de Relíquias/Sets com RNG de sub-atributos, *lock*, *presets* e *loadouts* rápidos.  
  * **Modo Clássico (estilo *Final Fantasy IX* / evento à parte):** Mochila e equipamentos fixos ligados à progressão linear da campanha e ao elenco da história, sem *reroll* de atributos.  
* **Ponte de integração (único vínculo permitido entre modos):** Recompensas cosméticas, molduras, insígnias ou *skins* de vínculo desbloqueadas ao concluir marcos do Modo Clássico e exibidas no Modo Padrão — sem transferir status de combate.  
* **Selo da Tempestade (`P2-04`):** Tratado como chaveiro/recurso de sistema com adaptador por modo, evitando forçar todos os itens a herdarem a mesma classe de combate.

# **3\. Regra de Balanceamento de Equipamentos**

* **Modo Padrão (estilo *Dislyte*):**  
  * **Valores fechados (flat):** Peças base de cima (quando aplicável), bônus secundários menores e **sempre Velocidade (`SPD`)** — nunca usar `%` em `SPD` para não quebrar a barra de turnos (ATB).  
  * **Porcentagem (`%`):** Atributo principal das peças principais de evolução/endgame (`ATQ%`, `DEF%`, `HP%`, `C.RATE%`, `C.DMG%`, `ACC%`, `RESIST%`), bônus de conjunto (*sets*) e sub-atributos de alto nível.  
* **Modo Clássico (estilo *FF9*):**  
  * **Valores fechados:** Armas e armaduras dão números diretos e previsíveis (`Ataque`, `Defesa`, `Defesa Mágica`, `Evasão`) mais eventuais bônus pequenos nos atributos base.  
  * **Porcentagem (`%`):** Reservada apenas para passivas, efeitos especiais e multiplicadores elementais (ex.: dano contra tipo específico ou resistência elemental).

# **4\. Ritmo de Combate (TTK) e Tabela-Base do Nível 1**

Referência de dificuldade tática (limites máximos sem cair no tédio):

* **Duelo comum:** deve cair em **até 5 turnos**.  
* **Chefe inicial:** deve durar em torno de **15 turnos** (divididos em 3 fases de 5 turnos para manter o ritmo variado).  
* **Sobrevivência:** personagem com vida cheia aguenta cerca de **4 golpes** sem morrer instantaneamente.

| Entidade | HP | Ataque líquido (dano/turno) | Papel na conta (Nível 1\) |
| :---- | :---- | :---- | :---- |
| **Personagem Base** | 400 | 70 (base) | Sem itens, aguenta 4 golpes do inimigo comum ou chefe |
| **Equipamento Inicial** | \+50 (opcional) | \+30 | Fecha 100 de dano líquido por turno na referência inicial |
| **Inimigo Comum** | 500 *(1.500 em 3v1)* | 90 | Cai em 5 turnos; tira 450 HP no período se ignorado |
| **Chefe Inicial** | 1.500 *(4.500 em 3v1)* | 110–120 | Dura 15 turnos e pressiona o jogador a usar escudo/cura |

* **Escalonamento de níveis:**  
  * **Modo Clássico (linear):** `Base + (Nível × 10% da Base)`.  
  * **Modo Padrão (percentual):** `Base × (1,08 ^ Nível)` (mantendo HP e Dano na mesma taxa de crescimento).

# **5\. Evolução de Personagem e Orçamento Dinâmico de Poder**

Em vez de um `70/30` fixo para todo o jogo, o peso entre Personagem puro (Nível \+ Evolução \+ Kit) e Equipamentos / Sistemas (Relíquias \+ Hub \+ Sinergias) varia por faixa de progressão:

| Estágio / Situação | Peso do Personagem (Nível \+ Evolução \+ Kit) | Peso de Equipamento \+ Sistema (Relíquias/Itens/Hub) | Efeito prático |
| :---- | :---- | :---- | :---- |
| **Início / Evolução 1** | \~65%–70% | \~30%–35% | Personagem funciona bem mesmo sem *farm* |
| **Meio / Evolução 2** | \~60%–65% | \~35%–40% | Trocar peça ou fechar *set* já altera o TTK |
| **Evolução 3 (forma mais forte atual)** | **\~55%–60%** (teto sem equipamento) | **\~40%–45%** | Mantém o *farm* relevante e evita *power creep* |
| **Formas especiais / aprimoradas (futuro)** | Curva própria com teto em modos específicos | Retorno decrescente (*soft cap*) nos *substats* | Evita que novas variantes quebrem chefes antigos |

* **Trava de design:** na Evolução 3, o salto em relação às formas anteriores deve priorizar **utilidade, cadência, cobertura de alvos e sinergia**, evitando multiplicar dano bruto de forma descontrolada.

# **6\. Identidade do Personagem Entre Modos**

* **1 ficha de identidade, 2 blocos de números:** No banco de dados (Obsidian), cada personagem possui apenas uma ficha de identidade/lore, mas dois conjuntos de parâmetros matemáticos (`Clássico` e `Padrão`).  
* **Sinalização clara na interface (UI):**  
  * Exibir sempre um selo visível no topo da ficha e do inventário (`Modo Padrão` vs. `Modo Clássico`).  
  * Apresentar o **Modo Clássico** como capítulo/memória fechada com escala própria, e o **Modo Padrão** como coleção livre com escala de evolução e relíquias — evitando a sensação de "perda" ou nerf ao trocar de modo.

# **7\. Consolidação de Telas: Hub 2D, Hub 3D e Terminal**

* **Hub 2D \= Guia visual e *fallback*:** Não recebe mais novas features ou arte duplicada; permanece como referência de direção de arte (proporções, posições das alas, clima noturno) e plano de contingência até o encerramento da validação física no **Galaxy S23 Ultra**.  
* **Hub 3D \= Cena oficial única:** Concentra a evolução de câmeras (retrato focado nas 3 alas, Panorama horizontal no Android/desktop e futura câmera de ombro no PC). Quando o engasgo entre alas for resolvido no aparelho, o botão de alternância (`Voltar ao panorama`) pode ser ocultado da UI final.  
* **Terminal 2D \= Tela funcional de destino:** Ao selecionar `TERMINAL` no Hub 3D, a câmera faz a aproximação visual e abre diretamente a lista 2D dos bilhetes e modos (melhor leitura e toque de 48×48 dp no celular).  
* **Arena de Combate 3D única:** Reutiliza a mesma geometria para os dois modos, diferenciando-os apenas por câmera e UI:  
  * **Modo Padrão:** câmera em profundidade \+ inventário de relíquias (`%`, `SPD` fechada).  
  * **Modo Clássico:** câmera lateral \+ equipamentos fixos (valores fechados).

