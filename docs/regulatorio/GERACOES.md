# REG-IA-03 · Rastreabilidade das gerações

**15/12/2026 · Conferência técnica executada. Revisão documental aberta.** [Governança](GOVERNANCA-IA.md) · [Referência das tarefas](../../entregas/11-distribuicao-servicos-e-direitos/geracoes-referencia.csv) · [Modelo para outros ativos](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md)

## Resultado

O levantamento encontrou 14 tarefas Tripo de 03/12/2026 em UTC, todas com modelo v3.1-20260211. São três da Biblioteca, três da praça e fachadas do Hub, três do Pub, quatro do Terminal e uma do Lobo. Treze usam texto e a do Lobo registra três vistas. As 55 saídas declaradas incluem modelos e prévias. Todos os hashes individuais conferem com o inventário local REG-IA-01-20261215-105817-233. A referência registra o SHA-256 das entradas serializadas e o SHA-256 da lista ordenada de nomes e hashes de saída. Esses valores não são o hash isolado do GLB.

A execução local REG-IA-03-20261215-155117-811 encontrou zero divergências técnicas e 14 fichas incompletas. Os dados disponíveis não comprovam o plano na data, termos aceitos, direitos de entrada ou intervenções humanas. A indicação anterior de interesse no plano Pro não foi usada como prova. Não houve consulta de conta, geração ou aprovação comercial.

## Como conferir

Na [Central](../../scripts/README.md), escolha 5 ou rode `pwsh -NoProfile -File scripts/Central.ps1 Geracoes`. A consulta lê os registros locais de tarefas em tripo-out e as fichas existentes. Um clone sem esses registros sinaliza tarefas ausentes. Use a mesma chamada com `-Gravar` para criar apenas fichas faltantes e gerar em build/regulatorio um resumo, relatório por arquivo e CSV candidato. O comando verifica previamente as exclusões Git. O CSV de referência só deve mudar após a revisão das diferenças. Saídas 0 para conferência sem lacunas detectadas, 2 para revisão e 1 para erro de execução.

O [teste isolado](../../scripts/regulatorio/Testar-Geracoes.ps1) usa dados fictícios e cobre nova tarefa, preenchimento, preservação da ficha, mudança de conteúdo e ausência de arquivo ou tarefa. A conferência não interpreta o interior dos recursos Unreal e não prova quais gerações entraram numa build.

## Como completar as fichas

Na pasta local `entregas/11-distribuicao-servicos-e-direitos/privado/geracoes/`, use a chave GEN da referência para localizar cada JSON. Preserve os dados técnicos e complete somente os campos abaixo. Se a mesma evidência cobrir várias tarefas, reutilize a referência após conferir o período e o escopo.

| Campo | Informação esperada |
|---|---|
| PlanoNaData | Plano demonstrado na data da geração. |
| TermosNaData | Versão ou data e referência ao texto aplicável preservado. |
| RefComprovante | Código interno do comprovante de vigência, guardado fora do repositório. |
| RefPermissaoEntradas | Referência à origem e permissão das imagens, ou à revisão do texto quando essa for a única entrada. |
| Responsavel | Identificador interno do responsável pela conferência. |

Não colocar senhas, recibos, dados de pagamento ou URLs assinadas nas fichas. Fazer backup privado autorizado das fichas e dos registros de tarefa. A verificação de preenchimento não valida a veracidade das referências. Revisar manualmente as fontes, termos e decisões de uso. Os prompts ficam para REG-IA-04 e a comprovação da intervenção humana para REG-IA-06.

## Fora da cobertura automática

Para FBX exportado pelo Studio sem task.json, imagens, vídeo, áudio ou outras ferramentas, iniciar uma ficha por versão com o modelo da pasta 11. Vincular o arquivo e seu hash à evidência original de criação ou recebimento. Manter a origem em aberto quando não houver prova. Não atribuir uma geração pela semelhança do nome ou do personagem. A mesma regra vale para derivados no Blender e para os destinos em Content.
