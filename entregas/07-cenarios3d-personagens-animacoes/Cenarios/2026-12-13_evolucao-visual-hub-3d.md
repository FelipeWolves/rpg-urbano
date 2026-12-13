# Hub 3D · Evolução visual em cinco frentes

**13/12/2026 · HUB / VIS / ART / AMB · Planejado**

O objetivo é dar à praça profundidade urbana, movimento natural e destinos fáceis de identificar. O panorama diurno do LOBO orienta a composição e a identidade. Dislyte é referência de acabamento e integração da interface.

[Estado oficial do LOBO](../../../docs/projeto/ESTADO.md) · [Pendências e aceites](../../../docs/projeto/PENDENCIAS.md)

A base de execução é a r18. No Android, o Hub abre em retrato. Panorama pede paisagem, inclusive em Opções. Focar uma área ou entrar num destino restaura o retrato. O iOS permanece em retrato.

A referência visual original veio de `0.5.56-alfa-candidata-hub-3d-animado-e-marcadores` (versionCode 17). Trabalhar sobre a revisão atual, preservando os [aceites posteriores e o kit urbano](2026-12-11_diretriz-acabamento-hub-3d.md), inclusive Panorama e horários da r18. O usuário já confirmou o Galaxy S23 Ultra como aparelho físico. O próximo ciclo ainda aguarda execução e aceite. A validação física final da r18 permanece separada da futura entrega visual.

## Processo para os recursos 3D

1. **Tripo AI.** Identificar as lacunas do kit existente. Para gerar bases estilizadas de prédios, fachadas, marcos e objetos urbanos, apresentar antes a estimativa de créditos e aguardar autorização do usuário.
2. **Blender.** Antes da integração, limpar a topologia, ajustar escala métrica e pivô na base (Z = 0), organizar UVs sem sobreposição e preparar mapas Base, Normal e ORM por bake. Refinar silhuetas e encaixes sem deslocar âncoras, câmeras ou drenagem.
3. **Unreal.** Integrar no EditableHub / ProbeHub3D, ajustar por perfil de GPU (`LOBO_GPU_PROFILE`) e registrar mudanças e impacto na fluidez móvel. Manter o Terminal 2D como destino.

## Sequência e evidências

Avançar em ordem, com pausas apenas para decisões críticas ou aprovações necessárias. Em cada frente, registrar na prévia a mesma ala e condição de luz em retrato focado e Panorama horizontal. Para movimento, incluir uma sequência que mostre a transição. Preencher a tabela com links para as evidências.

| Frente | Critério de conclusão | Retrato | Horizontal |
|---|---|---|---|
| 1 · Arquitetura | Separar primeiro plano, plano médio e horizonte. Refinar fachadas, marquises, bordas, degraus e desníveis. A cidade deve continuar além da praça sem cortes visíveis nem obstruções ao deslizar pelas três alas. | Pendente | Pendente |
| 2 · Materiais | Distinguir pedra seca e molhada, metal e vidro. Conferir reflexos, realces nas bordas e contato das bases com o piso por sombras e oclusão. | Pendente | Pendente |
| 3 · Luz e clima | Equilibrar luz âmbar/ouro (#F59E0B, #FACC15), preenchimento ardósia (#0F172A, #1E293B) e ciano (#06B6D4, #22D3EE). Controlar exposição e bloom. Revisar céu, duas camadas de nuvens, lua e estrelas de dia, à noite clara, com chuva e tempestade. | Pendente | Pendente |
| 4 · Movimento | Refinar respiração, olhar e postura do Jovem Lobo, fonte, chuva, drenagem nas três alas, totens, trem, folhas e partículas. Garantir transições fluidas e uma pose natural em Movimento Reduzido, sem travar o personagem no meio de um gesto. | Pendente | Pendente |
| 5 · Interface | Ajustar ícone, título, espaçamento e linha de ligação dos marcadores 2D. Manter cada alvo dentro das bordas úteis, com pelo menos 48 × 48 dp após aplicar a escala. Conferir legibilidade com a cena em movimento. | Pendente | Pendente |

## Regressões a acompanhar

- **Frente 3.** Investigar o avanço irregular das nuvens no S23 Ultra com a câmera parada e em movimento. Usar o Windows como referência de fluidez.
- **Frente 4.** Tornar o vento perceptível no celular. Eliminar engasgos e flashes brancos em deslizes normais e rápidos junto às bordas, nas duas direções. Comparar com gestos lentos e botões. Preservar a volta ao retrato ao focar uma ala ou abrir um destino.

## Fechamento do ciclo

Somente após reunir os cinco pares de evidências, gerar EXE e APK em uma única rodada pelo script local, sem pacotes intermediários. Instalar no Android virtual sem abrir o jogo nem executar testes automáticos ou de sessão. Esta regra substitui o reteste imediato no virtual previsto na diretriz anterior para este ciclo. Entregar o resumo com as evidências e aguardar a validação física do usuário no S23 Ultra. Qualquer rodada adicional no virtual depende da avaliação prévia do usuário sobre o limite disponível.
