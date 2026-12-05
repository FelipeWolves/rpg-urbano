# Rascunho de batalha na Unreal

1. Abra o projeto no Editor e duplique o mapa `BattleArena` usando a Gaveta de Conteúdo. Abra a cópia.
2. Em **Place Actors**, busque **Rascunho de Batalha** (classe `ProbeBattleDraft`) e coloque um no mapa.
3. Selecione o ator no **Outliner**. Em **Details → Fase**, ajuste a lista de ondas, o limite total de ações e a recuperação da equipe entre ondas.
4. Nas ondas, escolha o Eco e ajuste seus PV e ataque. A condição de vitória é concluir todas as ondas dentro do limite.
5. Para mover a formação, ajuste os pontos de ancoragem já existentes no mapa. Salve a cópia e clique em **Play**. O teste abre direto na arena com Felipe, usa o sistema de combate normal e mantém o resultado na sessão de prévia.
6. Para criar uma variante, duplique esse mapa e edite o rascunho na cópia.

O rascunho inicial traz duas ondas. O editor avisa no **Output Log** se houver mais de um rascunho no mapa ou se a configuração estiver inválida. O catálogo inicial oferece os dois Ecos do laboratório. A vinculação ao capítulo, a seleção de equipe e múltiplos inimigos por onda seguem como extensões do editor.
