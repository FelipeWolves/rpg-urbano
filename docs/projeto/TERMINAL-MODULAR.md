# Terminal Multimodal · próxima etapa de exploração

**TER-MOD · Em estudo no Editor, esforço muito grande.** Depende de peças identificadas e da exploração com câmera, colisão e retorno na [P2-10](PRIORIDADE-2.md#p2-10--controles-de-exploração). O exterior TER-HD-01 serve para estudar as vistas do Hub. O primeiro térreo usa três das nove peças. Seu aceite continua separado.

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

## Lote TER_PARTES · 31/12/2026

Inventário preliminar em `Edificios/TER_PARTES` com 9 FBX (389 MiB juntos), 45 JPG e 9 PNG. Conferir correspondência entre referências, texturas e modelos. A contagem não mede o custo em execução. Montagem e inspeção de malha pendentes.

1. **Recepção · médio.** Resolvidos 62 de 63 caminhos acima de 150 caracteres relativos (máximo absoluto de 303). Mapear pastas curtas e testar vínculos das texturas. Preservar as matrizes. Conferir REG-IA por versão. Priorizar Blender e Unreal locais. Saldo do Studio esgotado segundo Felipe. Qualquer uso da API depende de estimativa e aceite prévio.
2. **Montagem provisória · alto.** Alinhar fachada central, fachada repetível e átrio pelo piso e pelas portas. Conectar a rodoviária atrás. Reservar os volumes de plataformas A/B, monotrilho e jardim acima, mezanino inferior e metrô abaixo. Conferir no memorial e nas pranchas qual linha atende A/B e quais mezaninos estão presentes.
3. **Correção por módulo · alto a extra alto.** Registrar captura, referência, medida e defeito. Separar objetos deslocados, eliminar duplicações e corrigir vãos bloqueados antes da decoração. Escalar para extra alto se houver peças fundidas, pisos incompatíveis ou reconstrução de escadas e plataformas. Testar cada emenda nos dois sentidos.
4. **Primeira entrega caminhável · alto.** Praça → fachada → átrio → saída de ônibus → volta. Usar colisões simples separadas da arte. Conferir pés, câmera, portas e rota por clique. Só depois expandir para circulação vertical, transportes e interações das etapas abaixo.

### Resultado da triagem · 31/12/2026

[63 arquivos conferidos](../regulatorio/ter-partes.csv) nas origens e nas cópias curtas em `build/qa-p2/ter/20261231-114650`. Fontes renomeadas em recebidos por módulo, fora do Git, com hashes reconferidos. A coluna Nome preserva o caminho anterior. Usar Modulo/Copia para localizar cada fonte. Usar o teste.blend de cada pasta para trabalhar com os vínculos curtos. Os FBX são cópias exatas com referências de origem. Nove malhas, todas com UV e material. Cor 4096 × 4096, normal, metal e rugosidade lidos. RM separado preservado. Sem aceite visual ou medição de desempenho.

| Módulo | Triângulos | X × Y × Z na importação |
|---|---:|---|
| Átrio | 1.575.734 | 0,643 × 1 × 0,409 |
| Fachada | 608.126 | 1 × 0,562 × 0,576 |
| Lateral | 221.336 | 1 × 0,202 × 0,499 |
| Ônibus | 2.238.448 | 0,802 × 1 × 0,149 |
| Trem | 2.490.372 | 0,621 × 1 × 0,286 |
| Monotrilho | 1.608.504 | 0,506 × 1 × 0,316 |
| Jardim | 2.108.024 | 1 × 0,656 × 0,130 |
| Mezanino | 1.192.828 | 0,630 × 1 × 0,340 |
| Metrô | 1.692.848 | 0,608 × 1 × 0,378 |

Total de 13.736.220 triângulos antes de repetir módulos. Cada maior eixo mede 1. Calibrar pelas portas, pisos e vãos do memorial. Se o átrio inteiro fosse estendido a 110 m de profundidade, teria cerca de 45 m de altura. Medir a parcela do térreo antes de fixar escala. Conferir ilhas conectadas antes de mover objetos dentro de cada malha.

### TER-MOD-01 · prévia isolada do térreo

Em 31/12, teste em eixo contínuo, sem decisão sobre o acesso definitivo. [Atalho do Windows](../../Testar-Terminal.cmd) e [roteiro técnico](../../scripts/README.md#térreo-modular). O Hub habitual continua com a estação inteira e os bilhetes 2D. No estudo, a estação inteira e os veículos estão suspensos para que não atravessem o átrio. Sem embarque de ônibus.

| Peça | Posição longitudinal | Ajuste experimental |
|---|---|---|
| Fachada central | 0 a 17,5 m | Maior eixo de 63 m. Cortado o fundo fechado. |
| Átrio | 17,5 a 110 m | Profundidade de 92,5 m. Removidos obstáculos no eixo central. |
| Rodoviária | 110 a 184 m | Rotação de 180° e profundidade de 74 m. Acesso apenas ao patamar de chegada. |

Escala provisória baseada nos andares. A largura de 250 m continua reservada para a composição completa. Átrio chega a 35,64 m, conferir cobertura antes de encaixar o jardim. A malha da rodoviária começa 2,3 mm após o átrio. O piso contínuo cobre a emenda. A passagem tem reserva de 13 × 5,8 m, caminho restrito a 6 m de largura e parada a 119,5 m. O Blender reabriu a cópia e verificou emendas de até 5 mm, texturas e o volume central sem triângulos das três malhas. Total de 4.169.550 triângulos no recorte. O corte por face ainda exige revisão de bordas, pilares, ornamentos, iluminação e alinhamento de portas. A circulação lateral, as escadas e os demais níveis continuam pendentes.

**Ensaio de ida e volta aprovado no Editor Windows · 31/12/2026.** Módulo `B701F5539067`, registros em `build/qa-p2/ter`. Panorama `rota-20261231-121334-649` e Foco `rota-20261231-121419-192`. Simulação da praça ao patamar de ônibus e de volta à coordenada inicial. Após corrigir a guia e a junção do piso, conferidas as capturas. O botão Praça frontal retorna à entrada do Terminal, enquanto o ensaio percorre toda a volta. Aceite manual da montagem, iluminação das laterais e teste de câmera livre ainda pendentes.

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
