# Vitrine de chefes PvE na Unreal

Abra **Terminal → Ônibus → Ver chefes** na prévia do jogo. O Kouryshuu usa as mesmas peças 3D da batalha, com material próprio na vitrine.

**Atalho de autoria.** Em **Tools → LOBO → Personagens e Chefes**, selecione **Kouryshuu** para editar holograma, giro e câmera. **Salvar ajustes** e **Prévia 3D** usam os valores da vitrine. O teste abriu a aba e carregou `WBP_BossGallery`. O ajuste seguido de reabertura pela interface está pendente. [Guia das abas](EDITOR-FASES-UNREAL.md)

## Publicação da configuração oficial

A configuração de cada chefe deve poder ser ajustada uma vez na autoria e publicada como a configuração oficial. Depois de publicada, ela deve prevalecer em todas as telas que exibem a vitrine e em Windows, Android e futuras versões de produção. Incluir enquadramento, giro e efeitos. Cada layout adapta o quadro à proporção da tela preservando a composição escolhida pelo autor.

O aceite deve publicar uma mudança após a primeira instalação, abrir a vitrine em mais de uma rota e conferir a mesma revisão em aparelhos com dados locais existentes. A forma de distribuir revisões para instalações de produção será definida na implementação. O salvamento local da r18 continua documentado no [guia de autoria](EDITOR-FASES-UNREAL.md#ajustar-kouryshuu).

## Composição e câmera

1. No **Content Drawer**, abra `Content/UI/WBP_BossGallery`. Na aba **Designer**, ajuste a posição e o tamanho de `BossPreview`, do título e dos seletores. O widget usa uma **Safe Zone** como raiz.
2. Em **Class Defaults → Vitrine → Enquadramento**, use **Distância da câmera**, **Altura do foco** e **Campo de visão**. Para um close, diminua a distância e eleve o foco até o rosto e o peito.
3. Em **Vitrine → Rotação**, ajuste o giro e o ângulo inicial. Use **Play** para conferir o modelo em movimento no quadro. Compile e salve o widget após editar.

## Material da projeção

1. Abra `Content/UI/MI_KouryshuuHologram`. Ative as caixas de sobrescrita dos parâmetros que quiser editar, como **Cor do corpo**, **Cor das bordas**, **Brilho das linhas**, **Velocidade da faixa** e **Opacidade**.
2. Salve a instância. Para experimentar outra aparência, duplique-a e atribua a cópia em **Class Defaults → Vitrine → Holograma → Material do holograma**.
3. Para ver as texturas originais na vitrine, desligue **Usar holograma**. Com **Movimento reduzido** ligado no jogo, o giro e a varredura ficam parados.

O botão **Desafiar** continua usando a batalha de pontuação por dano. Ao reorganizar o widget no Designer, preserve os nomes `BossPreview`, `BossBack`, `BossKouryshuu` e `BossChallenge`, usados para conectar a projeção e os botões à navegação.
