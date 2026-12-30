# Terminal Multimodal · próxima etapa de exploração

**TER-MOD · Planejado, esforço muito grande.** Depende de peças identificadas e da exploração com câmera, colisão e retorno na [P2-10](PRIORIDADE-2.md#p2-10--controles-de-exploração). O exterior TER-HD-01 serve para estudar as vistas do Hub. A montagem do interior tem aceite próprio e ainda não começou.

## Fontes e limites da maquete

Usar o [memorial v0.1](../../entregas/07-cenarios3d-personagens-animacoes/recebidos/Edificios/Terminal_Multimodal_Memorial_e_Montagem.md) junto às [dez pranchas](../../entregas/07-cenarios3d-personagens-animacoes/recebidos/Edificios/Terminal_Multimodal_Pranchas_Conceituais.pdf), recebidos em 30/12/2026. A planta 02 mostra o acesso traseiro previsto para os ônibus. O autor confirmou que ele falta na peça inteira. As pranchas 08 e 09 mostram cortes em profundidades diferentes. Não empilhar todas as vias no mesmo eixo.

O envelope modular de referência é **250 × 110 m**, de −16 a +35 m, com origem no centro da fachada ao nível da praça. Cada metro equivale a 100 unidades Unreal. Na montagem atual da praça, a lateral para a direita de quem olha a fachada é +Y e o fundo é +X. Converter os eixos do memorial uma vez na implantação. Não usar largura com viadutos para medir o corpo do prédio nem ampliar o FBX inteiro até esse envelope. Manter as cotas de piso separadas do topo da viga, do boleto dos trilhos e da folga do material rodante. O volume simples anterior permanece como comparação de silhueta.

## Percurso de Felipe

| Cota de piso | Função | Conferência jogável |
|---|---|---|
| +30 m | Jardim até +35 m, varandas segmentadas e claraboias planas | Chegar pelo núcleo vertical e ver o átrio sem atravessar o vidro. |
| +21 m | Monotrilho, mezanino próprio, saída esquerda ao fundo | Uma viga atrás da Biblioteca, duas plataformas laterais e composição totalmente recolhida na parada. Reservar 70–75 m para ensaio com 60 m. |
| +11 m | Regional, mezanino próprio, saída direita à frente | Duas vias, duas plataformas externas, sem ilha. Ensaiar 170–200 m em reserva de 210 m. Na parada pode aparecer só a cabine. |
| 0 m | Praça, saguão, saída traseira e conexão coberta | Travessia pública livre até o futuro terminal de ônibus externo. Escadas, rolantes e elevadores laterais, comércio e vegetação fora do eixo. |
| −7 m | Mezanino inferior exclusivo do metrô | Descer pelo térreo, localizar a bilheteria e atravessar o controle antes da ilha. Prever caminho acessível. |
| −16 m | Metrô subterrâneo | Duas vias laterais e uma ilha com duas faces. Ensaiar 130 m em reserva de 140 m. Sentido do túnel e reversão em aberto. |

Cada modal ferroviário tem sua própria bilheteria e catracas. No modelo de ensaio os dois veículos curtos fazem o percurso externo. As reservas internas, o recolhimento e a reversão fazem parte do modular.

## Ordem de execução após a entrega

| Etapa | Esforço | Saída verificável |
|---|---|---|
| 1. Receber peças e testar escala | Médio | Inventário com origem, autorização por versão, hashes, unidade, pivôs, eixos, UVs, materiais e limites. Preservar matrizes. Montar volumes simples com as seis cotas e comparar a Biblioteca. |
| 2. Abrir o percurso principal | Alto | Travessia praça–saguão–saída de ônibus e retorno com Felipe, sem câmera atravessando pilares, pisos ou vãos. Testar teclado, mouse e toque. |
| 3. Encaixar os três sistemas | Muito alto | Modelos de teste no tamanho das reservas, mezaninos e fins de linha. Conferir rodas e viga ao longo de todo o percurso, folgas de plataforma, embarque, parada e retorno sem sobreposição. |
| 4. Montar fachadas e jardim | Alto | Vidro, pedra, madeira, metal, terraços e vegetação em peças independentes. Validar átrio, luz e vistas das três alas. |
| 5. Tornar os acessos interativos | Muito alto | Conectar bilheterias, catracas, escadas, rolantes e elevadores aos destinos do mesmo catálogo do 2D. Conferir saída, retomada e persistência. |
| 6. Acabamento e decisão por aparelho | Alto | Aplicar o emblema oficial em medalhão, mosaico e vidro separadamente. Medir memória, carregamento, tempo de quadro, calor e colisões no Windows, emulador e S23. Avaliar instâncias, carregamento por setores e redução de malha a partir dessas medidas. |

**Primeiro teste.** Atravessar o saguão com o volume do trem regional já reservado acima. Isso revela cedo conflitos entre o trem longo, o vão do átrio, os mezaninos e a saída traseira. A estimativa de prazo depende da quantidade e da compatibilidade das peças recebidas.

**Decisões pendentes.** Definir com Felipe se a entrada é contínua ou se abre outra área. Validar cotas de encaixe, folgas, espessuras, tamanhos das composições, posição dos ornamentos e limites de desempenho. PC e celular capaz poderão usar o 3D. Manter os bilhetes 2D em aparelho limitado, perfil desconhecido ou falha ao carregar. Até esses testes, o acesso continua em 2D em todos os perfis. Nenhum aceite do exterior libera as peças para distribuição.
