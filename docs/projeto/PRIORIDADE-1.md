# Prioridade 1 · Estabilidade

<!-- LOBO:resumo -->
> Revisão documental 30/12/2026 · Medição de 21/12/2026 · **Demo estimada em [58,02%](PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](PRIORIDADE-2.md) com 0/13 concluídas. **P2-10 · Exploração e câmeras (Em curso)**.
> P2 · 9 em validação, 1 em curso, 3 planejadas e 0 bloqueadas. [Verificações abertas](VALIDACOES-P1-P2.md) · Windows 23, Pixel 17, S23 18. [Entregas](../../CHANGELOG.md)
<!-- /LOBO:resumo -->

[Validações do jogador](VALIDACOES-P1-P2.md) · [Windows](VALIDACOES-P1-P2.md#windows) · [Android virtual](VALIDACOES-P1-P2.md#android-virtual--pixel-7) · [S23 Ultra](VALIDACOES-P1-P2.md#samsung-galaxy-s23-ultra)

## Fechamento da implementação

Os seis ajustes da fila de retorno chegaram à prévia do editor. O aceite refere-se ao aspecto observado pelo jogador. A validação da revisão em pacote continua aberta. A r18 não contém essas alterações. A versão das observações posteriores à r18 e o aparelho não foram informados em todos os casos.

| ID | Frente da P1 | Entrega local | Evidência técnica | Aceite do jogador | Ainda verificar |
|---|---|---|---|---|---|
| P1-01 | Clássico | Concluída | Lab-Exp, ATB, abandono e retorno. 45 capturas, quatro vistas e retorno ao ponto em 3×3. | Funcionamento confirmado. | Composição final, alvo, transições, pausa, nova tentativa e toque no pacote. |
| P1-02 | Jackky Smart | Concluída | 97 poses de concordância e 145 de reverência na revisão de malha. | Deformações observadas corrigidas. | Mão esquerda em repouso, material e custo do LOD0 no Android. |
| P1-03 | Igor Mestiço v02 | Concluída | Pulso sobe 29,9 cm e retorna à pose inicial. | Mãos livres e saudação aprovadas. | Toque, textura e Movimento Reduzido no aparelho. |
| P1-04 | Jovem Lobo | Concluída | Três ciclos sem deriva e margem projetada mínima de 17 px no quadro de 512 px. | Corrida no lugar aprovada no Atlas. | Textura, giro e enquadramento no pacote. |
| P1-05 | Gib V2 | Concluída | 33 poses da corrida revisada sem alerta de contato. | Passada, mãos e braços aprovados na corrida. | Repouso da mão esquerda, transição e textura no aparelho. |
| P1-06 | Vento | Concluída | 16 quadros no Windows, seis árvores com fases próprias, base fixa e Movimento Reduzido. | Vento mais perceptível confirmado. | Foco, Panorama e fluidez nos dois ambientes Android. |

### Validações que continuam abertas

- **Hub.** Comparar botões e gestos lentos e rápidos nas bordas. Verificar flashes, engasgos e passagem das nuvens no S23 Ultra. Repetir no Pixel 7 virtual como referência de desempenho.
- **Vitrine.** Enquadramento do Kouryshuu aprovado. Verificar a persistência dos ajustes em perfis novos e existentes e a fluidez do holograma nos dois aparelhos. O campo de visão conferido no Windows foi 19°.
- **Som.** Conferir música, efeito de impacto e retomada no ataque real em 0%, 50% e 100%. O aceite de áudio da Rota Dourada não cobre essa mixagem.
- **Atlas.** Obter referências de cor aprovadas e revisar contatos em repouso. Manter os resultados por versão. A contagem de 275 poses corresponde ao ensaio anterior descrito abaixo.
- **Versão e permissões.** Separar o aceite físico final da r18 no S23 Ultra do teste de uma futura compilação com P1. Conferir [entradas](../regulatorio/ENTRADAS.md) antes de empacotar. Nenhuma autorização de distribuição foi concedida.

## Acabamento posterior

| Frente | Detalhe adiado pelo jogador | Retomar com |
|---|---|---|
| Jackky | Giro de antebraços, pulsos, palmas, dedos e transição de volta ao repouso. | P2-08 |
| Igor | Fechar a aparente abertura nos bolsos e preparar referência de alta qualidade. | P2-08 |
| Jovem Lobo | Rever a iluminação sobre o modelo em batalha. | P2-08 |
| História 2D | Refinar ritmo, expressão e articulação. O movimento ainda parece artificial. | P2-11 |
| Ambiente | Calibrar a força por horário, tempo seco, chuva e tempestade. | P2-09 |
| Interface | Legibilidade em telas pequenas e hierarquia dos indicadores. | P2-03 |

## Triagem antes da P2

No corte `cee2a4f`, a comparação dos insumos com as revisões de teste não encontrou alterações para Gib e vento. No Clássico mudou parte do elenco. Para Jackky e Igor mudaram código compartilhado e verificadores. Para o Jovem mudou o verificador. Tratar estes quatro resultados como triagem, sem invalidar automaticamente o aceite do jogador nem certificar o comportamento da nova combinação. Na próxima verificação integrada, reunir os três casos do Atlas na mesma execução. Conferir o Clássico com o elenco atualizado.

## Evidências da implementação

## Atlas

- O erro do Gib V2 vinha de pesos dos dedos em vértices do tronco e de influências cruzadas nas mangas. Jackky Smart tinha vértices do casaco sob influência dos dedos. Foram ajustados os pesos e a abertura dos braços no LOD0 e nos clipes correspondentes. A vitrine usa o LOD0 do Jackky para preservar o ajuste. Avaliar custo no Android.
- O teste anterior dos ossos não media tecido. A nova rotina reconstrói a malha deformada com as poses da Unreal, compara comprimentos com o repouso e cruza as ilhas das mãos com triângulos dominados pelo corpo. O alerta inicial de estiramento é de 5 cm adicionais numa aresta. A triagem identifica clipe, instante, região e aresta. Não substitui revisão artística. Reanotar as regiões se houver retopologia.
- Maior alongamento observado na corrida do Gib caiu de 71,38 para 3,55 cm. No Jackky o gesto de concordância passou de 10,32 para 4,33 cm e a reverência de 10,85 para 2,99 cm. Foram amostradas 33, 97 e 145 poses respectivamente. Sem alerta nos três clipes. Em repouso ainda foram detectados 83 pares de triângulos na mão esquerda do Gib e 22 na do Jackky. Verificar contato intencional, dedos, mangas, entrada e saída dos gestos. Pares de triângulos não equivalem ao número de defeitos.
- Igor Mestiço e Jovem Lobo passaram a usar UV de alta precisão no primeiro nível, sem carregamento progressivo nem mipmaps na cor e limite de 2048 na preparação da textura. Monitorar memória e cintilação em movimento. Verificar quatro modelos com referências aprovadas e no pacote real. O aceite de 13/12 cobria somente a orientação frontal. Os aceites posteriores constam no quadro de fechamento.
- Saíram apenas do catálogo do Atlas as entradas Piloto e Alado (Refino06). Adulto e Jovem permanecem. As fontes e os recursos históricos continuam preservados.
- Em 20/12, a rodada passou de 19 para 22 versões em ensaio interno com a nova malha, o esqueleto e a saudação do Igor. As duas entradas adicionais do Jovem Lobo estão incluídas. As 17 da conferência de origem anterior permanecem como recorte específico. As alterações de pesos foram feitas nos recursos da Unreal. Reimportar os FBX originais sem transferir os ajustes pode desfazê-los. Registrar o resultado individual e encerrar a ficha só após decidir o destino de cada versão. Distribuição bloqueada.

## Hub e batalha

1. HUB / AMB. O arrasto limita a distância por quadro e suaviza a curva do centro. A gravação da preferência ocorre depois da transição. Vento, folhas, passo das nuvens e intervalo dos efeitos foram ajustados. Repetir gestos rápidos e lentos nas bordas, comparar com botões, medir os quadros durante o movimento das nuvens e verificar Movimento Reduzido. Flashes e fluidez continuam em reteste no S23 Ultra.
2. FUN / LAB-PVE. [Vitrine oficial](VITRINE_CHEFES.md) com foco 0,70 e campo de visão 19° recuperados do perfil de 13/12. Revisar janela de edição e vitrine comum em perfis novos e existentes. No Android a resolução da captura é 384 ou 512 conforme qualidade de efeitos. A cadência preserva o tempo fracionário, com alvos de 30 e 60 Hz. Não confundir alvo com desempenho medido.
3. AUD. Música de Kouryshuu com ganho base 0,24 e curva quadrática no controle Música. O impacto reutiliza o som local de chute em tom mais baixo e atenua a música por 340 ms. Conferir o ataque real e Testar efeito, com cada canal em 0, 50 e 100%, silêncio e retomada.
4. ENG / VIS. Hub → Lab-Exp → Combate Clássico. O treino abre a referência clássica com ATB em sessão separada. Conferir pausa, abandono, nova tentativa, término e retorno. A busca clássica continua disponível como segunda escolha.

## Verificação local

O módulo do Editor compilou. Em 450×800 e 1024×576, o teste automatizado entrou no Clássico pelo Lab-Exp, verificou o ATB e a restauração da sessão após abandono e resultado simulado. A vitrine leu o campo de visão de 19° nos dois formatos.

O Atlas passou na verificação do catálogo de nove malhas e da referência HD, no enquadramento dos dois gestos de Jackky e no balanço dos braços do Gib V2. Nas 275 poses animadas não houve cruzamento detectado entre as regiões mapeadas das mãos e do corpo. O repouso permanece em revisão. A comparação visual automática ainda precisa de imagens de referência aprovadas.

## Retorno do jogador e próxima fila

Aceites de 15/12 para a situação observada pelo jogador. Aparelho e versão não informados. Kouryshuu teve o enquadramento aprovado. O combate Clássico funcionou. A corrida do Gib V2 não apresentou deformação visível no teste. Continuam separados o aceite da postura, a persistência do enquadramento entre aparelhos, o holograma e o áudio.

O recorte iniciado em 19/12 foi concluído na prévia local. Os registros abaixo detalham cada ajuste.

1. **ENG / VIS · Combate Clássico.** Na lateral e na diagonal Noroeste do treino interno no Lab-Exp, Felipe, Gib e Igor ficam à direita (marcas em V ciano) contra Michel, Jackky e Jovem Lobo à esquerda (losangos vermelhos). Os marcadores acompanham os times em todas as perspectivas. Mantém IDs e regras do encontro de referência. Gib usa a pose estática do Atlas neste treino porque não ficou visível com o clipe de repouso. O Jovem Lobo também usa pose estática. O botão de câmera e a tecla C percorrem Lateral → Noroeste → Frente → Nordeste → Lateral. Frente olha de trás da equipe para os adversários. A entrada aleatória escolhe Lateral ou Noroeste para preservar os lados na seleção de comandos. A formação usa os mesmos pontos dos pés em retrato e paisagem. A equipe fica centralizada em um eixo, com recuo de 20 cm entre [F] e [R] no treino e orientação de repouso comum por lado. A câmera produz a diagonal e reserva espaço para o painel. As quatro vistas usam lente de 23° e distâncias adaptadas a duelo, treino, grupo cheio e chefe. O fundo acompanha a distância da câmera. A troca de tela não recria a formação. O avanço do treino é visual e retorna ao ponto de repouso. Para fixar a vista inicial, use `-ClassicCamera=Lateral|Noroeste|Frente|Nordeste`. `Diagonal` equivale a `Noroeste` e `Auto` usa Noroeste na interface empilhada e Lateral na horizontal. A automação com `-Visoes` verifica seis modelos renderizados nas quatro perspectivas e seus lados na lateral e em Noroeste. A prévia registra a seleção, o avanço e o retorno em 3×3, além de duelo, 4×4, 5×5 e chefe nas duas vistas iniciais. A opção `-RetratoAlto` acrescenta 360×772. Conferir manualmente silhuetas, transições, toque e área útil do aparelho. A entrada implementada na P1 ainda requer pacote e aceite físico no S23 Ultra.
2. **Atlas · Jackky Smart.** Em 20/12, o jogador confirmou no Atlas que as deformações observadas foram corrigidas. Aceite visual restrito à correção da malha. Em etapa posterior, revisar o giro dos antebraços e pulsos, a orientação das palmas e a articulação dos dedos ao estender e recolher as mãos. Suavizar também a transição entre repouso e gesto.
3. **Atlas · Igor Mestiço v02.** O cadastro estava sem gesto e os antebraços terminavam nos bolsos. Em 20/12, a variante interna recebeu antebraços, mãos e munhequeiras reconstruídos, rig próprio da vitrine e saudação de 2 s. No Blender e no FBX reaberto, 61 quadros sem interseção das mãos com a malha fixa. Na Unreal, a raiz do gesto importado veio 100 vezes menor. Após restaurar a transformação de referência da raiz e o material M_IgorMestico, a conferência mediu subida do pulso de 29,9 cm e retorno à pose inicial. Repetir a verificação de material, UV e escala após reimportar. O original e o Dálmata seguem preservados. **Aceite visual do jogador** para as mãos livres e a saudação no Atlas. Em etapa posterior, investigar a aparente abertura sem textura nos bolsos e preparar uma peça de referência em alta qualidade para refinar o modelo. Com Movimento Reduzido, manter só o giro. Caminhada e combate do Mestiço ficam fora deste ajuste.
4. **Atlas · Jovem Lobo.** Em 20/12, corrigido o deslocamento horizontal do quadril na vitrine, com a raiz parada. A posição é calculada em cada captura a partir do ponto original, preservando o movimento vertical e o avanço em batalha. A simulação de três ciclos com giro não acumulou deriva. Em 33 poses do LOD0, o desvio original chegou a 94,3 cm e a margem projetada após o ajuste ficou em 17 px ou mais no quadro de 512 px. **Aceite confirmado pelo jogador** para a corrida no Atlas. A iluminação do Jovem Lobo em batalha e a naturalidade dos movimentos dos personagens 2D ficam para acabamento posterior.
5. **Atlas · Gib V2.** Em 20/12, a corrida recebeu ajustes de rotação no tronco, ombros, pescoço, cabeça, braços e pulsos. A referência veio da passada do Jovem Lobo, adaptada ao casaco e às proporções do Gib. O clipe continua com 1,25 s. Na primeira revisão, as posições dos quadris e pernas permaneceram iguais. A excursão dos pulsos em relação aos ombros passou de 33,6 para 65,9 cm à esquerda e de 34,0 para 55,4 cm à direita. A automação mede o alcance de cada braço, a rotação dos ombros pela diferença de avanço e a alternância com o joelho oposto. As 33 poses passaram sem alertas de contato entre as mãos e o corpo, compressão do cotovelo ou folga na manga. O contato anterior da mão esquerda no repouso continua em revisão. O ajuste está em AN_GibV02_Run na Unreal e precisa ser preservado ao reimportar o FBX. Após o vídeo do jogador, a segunda revisão ajustou a altura do quadril, a trajetória das pernas por cinemática inversa, o apoio dos pés e a flexão dos braços, pulsos e dedos. A animação tem duas passadas completas de 15 intervalos a 24 fps. Em 33 amostras da Unreal, o desvio lateral dos joelhos caiu de 12,9 e 10,4 cm para 4,0 e 4,2 cm. Os pulsos percorrem 49,7 e 50,7 cm em relação aos ombros. Sem alertas de contato na corrida. A automação confere também direção dos pés perto do solo, oscilação dos joelhos e continuidade entre os ciclos. **Corrida aprovada pelo jogador no Atlas.** O contato da mão esquerda em repouso permanece em revisão separada.
6. **HUB / AMB · Vento.** O jogador só percebia uma árvore em movimento no Panorama. Ajuste aplicado às seis árvores nas três alas e conferido localmente. O jogador confirmou a melhora na visibilidade do vento. O reteste no Android virtual e no S23 Ultra continua pendente. A calibração da intensidade por horário, tempo seco, chuva e tempestade fica para uma etapa posterior.

### Vento nas três alas · 21/12

As seis árvores compartilham o vento do Hub, com uma fase por posição. Casca e folhas usam a mesma fase e o peso do balanço aumenta com a altura, mantendo a base fixa. A copa ganha uma oscilação lateral mesmo em tempo seco. Folhas soltas surgem e desaparecem gradualmente. Movimento Reduzido zera o balanço e oculta as folhas em voo. O ajuste preserva a câmera, a velocidade das nuvens, a chuva e o escoamento.

O módulo do editor compilou no Windows. Nas oito execuções, a Unreal registrou seis árvores, seis fontes de folhas e seis fases configuradas. Foram comparados 16 quadros do mapa EditableHub. Em Foco diurno (450×800), os recortes das copas apresentaram deslocamento horizontal estimado de 4 a 6 px na esquerda, 4 px no centro e 5 e 4 px em sentidos opostos na direita. No Panorama (1280×720), a copa próxima se deslocou cerca de 3 px em tempo seco e 5 px na tempestade. A base permaneceu fixa e a copa teve deslocamento estimado de 0 px com Movimento Reduzido.

São diferenças entre pares de quadros, sem medir a amplitude total ou o desempenho. Foram usados os quadros 90 e 240 com passo fixo de 1/40 s e uma segunda amostra a 1/35 s no centro e à direita. Evidência local em `Saved/WindQA` do projeto Unreal. No próximo pacote autorizado, comparar Foco e Panorama com o mesmo clima e perfil gráfico, observar árvores próximas e distantes e alternar Movimento Reduzido. Verificar a fluidez nos dois aparelhos. Nuvens, engasgos e flashes seguem em revisão separada.

### Extensão da mão direita · 20/12

No gesto de concordância, a rotação dos dedos em relação à palma chegava a 176,9° na base. Foi ajustada para uma abertura progressiva com flexão de até 30° na base e redução do desvio da palma. Os pesos da malha na junção da palma com o antebraço são compartilhados pelos gestos. As trilhas de reverência permanecem como na etapa de cotovelos. Comparação das poses 43, 65, 80 e 85 reexportadas pela Unreal em `build/qa-p1/jackky-mao-direita.png`. A conferência entre quadros durante a reprodução no Atlas permanece manual. O retorno imediato à pose estática observado perto de 4,65 s na gravação é uma pendência separada.

### Manga e cotovelos · 20/12

Na gravação do jogador, a concordância evidencia a deformação entre 9,4 e 11,1 s, especialmente na extensão à esquerda da tela. No LOD0, os dois cotovelos passaram a distribuir a dobra entre o braço, o antebraço e uma rotação intermediária em `lowerarm_twist_02_l/r`. O ajuste em `lowerarm_twist_01_r` controla a abertura do punho direito, os dois detalhes da roupa e a junção sob a manga. A reexportação dos dois gestos confirmou que só essas três trilhas auxiliares mudaram. Posições de repouso, triângulos, mãos e dedos preservados.

A verificação das poses exportadas pela Unreal no Blender passou sem alertas na concordância (97 poses), reverência (145) e corrida do Gib V2 (33). Na concordância, o menor determinante da transformação local no cotovelo direito passou de 0,064 para 0,627. Na reverência passou de 0,352 para 0,702. Quanto mais próximo de 1, menor a compressão indicada. A maior distância no percentil 95 entre o punho direito e seu apoio ficou em 2,03 cm e 1,99 cm, respectivamente. Os indicadores são aproximações, sem equivalência direta a volume anatômico ou aceite visual.

A comparação técnica em `build/qa-p1/jackky-antes-depois.png` mostra os quadros 43, 65 e 80 da concordância e 60 da reverência. Linha de cima anterior, linha de baixo atual. Cores de diagnóstico. Conferir clipes novos que usem esta malha, pois a compensação depende dos três ossos auxiliares. A pose de repouso continua em revisão separada. Somente teste interno.

### Evidência de pulso · 19/12

Em Jackky Smart, a torção axial direita relativa ao repouso alcançava 179,8° na concordância (quadro 86, 3,58 s) e 167,1° na reverência (quadro 66, 2,75 s). O ajuste de hand_r usa a rotação mínima entre as direções da palma em repouso e em movimento (mão até a base do dedo médio), limitada a 58°. Remove a torção axial local nos dois clipes, com possível mudança na orientação artística da palma. Mantidas as trilhas dos dedos, o tempo e a raiz. Os arquivos originais permanecem disponíveis em b6c644c.

Na concordância, 40 quadros indicaram cruzamento com a manga esquerda. A correção atribui ao antebraço esquerdo 456 vértices das duas ilhas do punho e da pele sob a manga. A reexportação confirmou os mesmos vértices e triângulos. A Central do Atlas passou em 97 poses da concordância, 145 da reverência e 33 da corrida de controle do Gib, sem alertas. A comparação local do pulso direito está em `build/qa-p1/pulso-jackky.png`. A pose de referência com 22 pares de contato entre mão e corpo continua separada dos testes animados. Ensaio interno restrito ao LOD0 da Unreal. Não altera a aprovação de distribuição nem o aceite do jogador.

### Evidência de câmera · 19/12

O ensaio interno do Editor passou em 45 capturas (15 por formato). A maior inclinação da vertical de referência foi 2,38° em 1024×576, 1,70° em 450×800 e 1,41° em 360×772. Nenhum corte estimado. O avanço no 3×3 retornou com 0,000 cm de desvio nos três formatos. A interseção máxima dos retângulos de tronco foi 9,9% durante o avanço. O teste não mede cada pixel de roupa, asas ou cauda. Os retratos são simulações no Windows. Manter em teste interno para revisão visual. A comparação local com b6c644c fica em `build/qa-p1/perspectiva.html`.

## Reteste e autorização

A conferência técnica em Windows não substitui o reteste no Android virtual e no Galaxy S23 Ultra. Ver [automações](../../scripts/README.md#prioridade-1). Aguardar autorização antes de gerar pacotes, instalar ou publicar.
