# Atlas · Conferência de origem e bases de edição

**15/12/2026 · REG-IA-09T** · [Entrada de ativos](ENTRADAS.md) · [Autoria](AUTORIA.md) · [Recuperação](RECUPERACAO.md)

**20/12 · Igor Mestiço v02.** A [fonte da vitrine](../../entregas/07-cenarios3d-personagens-animacoes/Personagens/Igor/Mestico-integracao/) reúne o FBX original, o editável `IgorLivre.blend` e `SK_IgorLivre.fbx`. A malha e a saudação foram importadas deste último, com vínculo ao novo esqueleto. A conferência de origens cobre 14 importações e 6 referências. O controle de entrada também inclui duas versões do Jovem Lobo e totaliza 22 experimentais. Transformação automatizada para teste interno, sem liberação externa.

A revisão local REG-IA-09T-20261215-163526-793 identificou 12 importações e 5 vínculos internos. As 17 versões foram registradas para [teste interno controlado](ENTRADAS.md). O resultado de cada ensaio e a revisão para distribuição permanecem pendentes. O autor informou que abriu os modelos no Blender para inspecionar eventuais falhas antes de decidir se voltava ao Tripo. Não salvou alterações manuais. A inspeção foi registrada separadamente da transformação criativa exigida na [política](../projeto/POLITICA-VERSIONAMENTO.md).

| Grupo | Origem técnica | Revisão sugerida |
|---|---|---|
| Jackky · 8 | Malha Smart, esqueleto, material, cor, concordância, reverência, retrato fornecido e render HD recuperado. | Ajustar a interação entre mangas, mãos e casaco nas poses. Rever forma da cauda. Tratar a procedência dos dois retratos separadamente. |
| Gib V2 · 4 | Malha, material, cor e corrida derivada do Jovem Lobo. | Trabalhar pesos nos ombros e cotovelos e o balanço dos braços. Validar a adaptação no esqueleto de Gib. |
| Igor Mestiço · 4 | Malha, esqueleto, material e cor. | Revisar deformação dos bolsos, UVs e pintura de transição da roupa. |
| Jovem Lobo · 1 | A corrida importada corresponde a LoboJovem-CorridaNoLugar.fbx, preservado na pasta 07. | Ajustar apoios dos pés, centro de massa e continuidade do ciclo. |

## Arquivos para trabalhar

Em `entregas/07-cenarios3d-personagens-animacoes/recebidos/fontes-atlas/` ficam as bases locais Jackky.blend, Gib.blend, Igor.blend, Jovem.blend, Concordar.blend, Reverencia.blend e Corrida.blend. Os dois gestos contêm esqueleto e ação. A corrida também tem a malha do Jovem Lobo. Os materiais de cor são para revisão. A aparência final na Unreal e as interpenetrações continuam sujeitas a teste visual.

- Preservar as bases. Salvar o trabalho manual em uma nova versão curta, guardar as referências antes/depois e registrar as decisões. Uma simples conversão, um salvamento ou o aceite visual não satisfazem a política.
- A base Corrida.blend foi corrigida para incorporar Jovem.jpg, identificada pelo metadado de importação de T_LoboJovem_Cor. A ficha da primeira conversão fica no histórico e seu hash consta na sucessora. O FBX AN_Jovem_Lobo_Corrida da pasta Movimentos é outra exportação.
- Depois da reimportação, conferir os derivados que realmente mudaram. Usar a Central E para registrar o novo hash por caminho. Vincular os derivados ao trabalho manual correspondente. Registrar separadamente as permissões e a origem dos movimentos.
- O relatório local vinculos.csv usa os hashes de importação MD5 como identificadores históricos, SHA-256 para os arquivos atuais e referências de pacote da Unreal para materiais e esqueletos. A presença de referências não prova que o material está correto em tela. O controle não altera autoria, o conteúdo do jogo ou a decisão de entrada.
