# REG-IA-08 · Identidade visual, fundos, tipografia e avisos

**15/12/2026 · r18, Android 18** · 0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub. [Governança](GOVERNANCA-IA.md) · [Licenças](LICENCAS.md) · [Central](../../scripts/README.md)

## Resultado por versão

A conferência REG-IA-08-20261215-162046-081 comparou o SHA-256 de 30 arquivos selecionados entre Content/Presentation atual, snapshot da r18, pasta Windows e arquivo interno assets/main.obb.png do APK. Os 30 coincidem nas quatro etapas. O APK confere com o manifesto da versão. Há cópias locais para todos, inclusive cópias de execução. A igualdade de bytes permite rastrear versões. A autorização comercial permanece em revisão.

## Logotipos

- **Hub.** O PNG coincide com assets/sources/logo-lobo-site.png. O [catálogo](../../data/presentation/hub-resources.json) identifica a imagem do site contosdeumlobo.com.br com nome klemzo123_silhouette-wolf-2-e1534524681539.png. O [manifesto de abertura](../../data/presentation/startup.json) cita um WebP preservado. A relação de conversão entre esse WebP e o PNG continua sem comprovação. Solicitar origem da silhueta e autorização para usar, adaptar e distribuir no jogo, ou substituir por arte de origem documentada.
- **Interface.** O arquivo logo-lobo-v01.png recebido em 05 tem 1254 × 1254. A cadeia de hashes passa pelo [catálogo de ícones](../../data/presentation/ui-assets-2026-11-22.json) e chega ao [derivado de 256 × 256](../../data/presentation/ui-runtime.json). Confirmar titularidade da arte e das partes reutilizadas separadamente. O aceite visual permanece válido no seu escopo.

## Fundos

| Conjunto | Quantidade | Evidência localizada |
|---|---:|---|
| Hub, tempo e iluminação | 6 | Cópias na entrega 05. Criação ou geração própria declarada para o dia ensolarado. Documentar também as cinco variações. |
| Panorama anterior | 1 | Cópia em assets/runtime/hub. Declaração de criação ou geração própria no [manifesto anterior](../../data/presentation/archive/startup-terraco-2026-11-21.json). Confirmar necessidade no pacote. |
| Terminal e Pub | 2 | Cópias em 05. |
| Biblioteca e estante | 3 | Cópias em 10. |
| A Bola Perdida, céu, campo e mapa | 6 | Cópias em 07. |
| Batalhas genéricas e do piloto | 6 | Cópias em 07. |

Para cada arte, vincular o [registro de ativo](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md) à versão, autoria, direitos de terceiros, fonte editável e intervenção humana quando aplicável. A triagem cobre fundos 2D de apresentação. Malhas, texturas internas da Unreal e elementos de interface fora do recorte exigem controles próprios.

## Fontes e avisos

Cormorant Garamond e Lora estão acompanhadas pelos respectivos textos OFL 1.1 no Windows e no Android. Os quatro arquivos coincidem com o catálogo e com as cópias do projeto. Preservar os créditos dos autores e revisar os termos caso haja modificação das fontes.

A consulta pontual REG-IA-08P-20261215-161807-124 usou UnrealPak -List nos PAKs do projeto. Foram listadas 1.496 entradas no Windows e 1.506 no Android, sem entradas em Notices. O snapshot da r18 também não inclui essa pasta. A tela de créditos e os avisos do REG-IA-02C foram adicionados depois. Os textos OFL acompanham as fontes separadamente.

No código atual, a Central conferiu 14 referências e textos. Para a próxima compilação, conferir no pacote **12 avisos no Windows** (8 comuns e 4 Win64) e **10 no Android** (8 comuns e 2 Android), além das duas OFL em ambos. Comparar os textos extraídos e abrir a tela de créditos offline em cada plataforma. Atualizar as quantidades se o inventário mudar.

## Repetição

A opção Visual confere o código atual, os catálogos, os arquivos de apresentação em disco, o APK e as entradas do snapshot. A listagem interna dos PAKs foi uma verificação separada desta rodada. Repeti-la na versão seguinte. Não houve build, teste em dispositivo, publicação ou alteração de ativos.
