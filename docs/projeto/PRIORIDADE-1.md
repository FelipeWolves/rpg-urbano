# Prioridade 1 · Revisão de estabilidade de 15/12/2026

Somente teste interno. A candidata r18 permanece igual. A nova geração de EXE e APK depende de permissão explícita. Não houve aceite físico desta revisão ou mudança de percentual.

## Atlas

- O erro do Gib V2 vinha de pesos dos dedos em vértices do tronco e de influências cruzadas nas mangas. Jackky Smart tinha vértices do casaco sob influência dos dedos. Foram ajustados os pesos e a abertura dos braços no LOD0 e nos clipes correspondentes. A vitrine usa o LOD0 do Jackky para preservar o ajuste. Avaliar custo no Android.
- O teste anterior dos ossos não media tecido. A nova rotina reconstrói a malha deformada com as poses da Unreal, compara comprimentos com o repouso e cruza as ilhas das mãos com triângulos dominados pelo corpo. O alerta inicial de estiramento é de 5 cm adicionais numa aresta. A triagem identifica clipe, instante, região e aresta. Não substitui revisão artística. Reanotar as regiões se houver retopologia.
- Maior alongamento observado na corrida do Gib caiu de 71,38 para 3,55 cm. No Jackky o gesto de concordância passou de 10,32 para 4,33 cm e a reverência de 10,85 para 2,99 cm. Foram amostradas 33, 97 e 145 poses respectivamente. Sem alerta nos três clipes. Em repouso ainda foram detectados 83 pares de triângulos na mão esquerda do Gib e 22 na do Jackky. Verificar contato intencional, dedos, mangas, entrada e saída dos gestos. Pares de triângulos não equivalem ao número de defeitos.
- Igor Mestiço e Jovem Lobo passaram a usar UV de alta precisão no primeiro nível, sem carregamento progressivo nem mipmaps na cor e limite de 2048 na preparação da textura. Monitorar memória e cintilação em movimento. Verificar quatro modelos com referências aprovadas e no pacote real. Orientação frontal é o único aceite visual anterior.
- Saíram apenas do catálogo do Atlas as entradas Piloto e Alado (Refino06). Adulto e Jovem permanecem. As fontes e os recursos históricos continuam preservados.
- A rodada atual tem 19 versões em ensaio interno, incluindo duas entradas adicionais do Jovem Lobo. As 17 da conferência de origem anterior permanecem como recorte específico. As alterações de pesos foram feitas nos recursos da Unreal. Reimportar os FBX originais sem transferir os ajustes pode desfazê-los. Registrar o resultado individual e encerrar a ficha só após decidir o destino de cada versão. Distribuição bloqueada.

## Hub e batalha

1. HUB / AMB. O arrasto limita a distância por quadro e suaviza a curva do centro. A gravação da preferência ocorre depois da transição. Vento, folhas, passo das nuvens e intervalo dos efeitos foram ajustados. Repetir gestos rápidos e lentos nas bordas, comparar com botões, medir os quadros durante o movimento das nuvens e verificar Movimento Reduzido. Flashes e fluidez continuam em reteste no S23 Ultra.
2. FUN / LAB-PVE. [Vitrine oficial](VITRINE_CHEFES.md) com foco 0,70 e campo de visão 19° recuperados do perfil de 13/12. Revisar janela de edição e vitrine comum em perfis novos e existentes. No Android a resolução da captura é 384 ou 512 conforme qualidade de efeitos. A cadência preserva o tempo fracionário, com alvos de 30 e 60 Hz. Não confundir alvo com desempenho medido.
3. AUD. Música de Kouryshuu com ganho base 0,24 e curva quadrática no controle Música. O impacto reutiliza o som local de chute em tom mais baixo e atenua a música por 340 ms. Conferir o ataque real e Testar efeito, com cada canal em 0, 50 e 100%, silêncio e retomada.
4. ENG / VIS. Hub → Lab-Exp → Combate Clássico. O treino abre a referência clássica com ATB em sessão separada. Conferir pausa, abandono, nova tentativa, término e retorno. A busca clássica continua disponível como segunda escolha.

## Verificação local

O módulo do Editor compilou. Em 450×800 e 1024×576, o teste automatizado entrou no Clássico pelo Lab-Exp, verificou o ATB e a restauração da sessão após abandono e resultado simulado. A vitrine leu o campo de visão de 19° nos dois formatos.

O Atlas passou na verificação do catálogo de nove malhas e da referência HD, no enquadramento dos dois gestos de Jackky e no balanço dos braços do Gib V2. Nas 275 poses animadas não houve cruzamento detectado entre as regiões mapeadas das mãos e do corpo. O repouso permanece em revisão. A comparação visual automática ainda precisa de imagens de referência aprovadas.

## Reteste e autorização

A conferência técnica em Windows não substitui o reteste no Android virtual e no Galaxy S23 Ultra. Ver [automações](../../scripts/README.md#prioridade-1). Aguardar autorização antes de gerar pacotes, instalar ou publicar.
