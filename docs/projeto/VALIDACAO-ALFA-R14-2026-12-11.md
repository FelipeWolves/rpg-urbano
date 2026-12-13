# Candidata interna à Alfa 0.5.0 · r14

**11/12/2026.** A r14 reúne o EXE Windows Development e o APK Android ARM64/ASTC completo. Os dois saíram da mesma fotografia local do projeto, baseada em `988eab3` com as mudanças locais registradas no manifesto. O Android usa o nome de versão `0.5.0-alpha` e o código 14. A passagem formal pelo portão da Alfa depende do aceite no aparelho físico.

## O que entrou

- Chuva em 3D na praça do Hub, com cobertura e descarga na marquise, acúmulo e drenagem no trecho de piso e ondulações em pontos de impacto. O piloto usa superfícies locais com inclinação e altura configuradas. O caminho da água pelo restante da geometria segue na fila.
- Um vento compartilhado dirige as duas camadas de nuvens, a oscilação da copa e o voo das folhas. As seis árvores mantêm a geometria aprovada e ganharam folhas pousadas ao redor. Os perfis leves limitam a quantidade de instâncias. O modo Movimento Reduzido congela a composição dinâmica.
- O mapa `EditableHub` contém os quatro pontos na pasta **Clima da praça**. As copas usam folhas modeladas e materiais com cor por vértice. A textura fotográfica de folha segue como acabamento. A arquitetura e os limites do piloto estão na [diretriz do Hub 3D](../../entregas/07-cenarios3d-personagens-animacoes/2026-12-11_diretriz-acabamento-hub-3d.md#piloto-de-chuva-em-espaço-3d--r14).

## Verificação executada

| Área | Resultado |
| --- | --- |
| Unreal editável | Compilada. Quatro pontos de clima salvos no mapa. Prévia Windows em 540 × 960 capturada em tempestade com e sem Movimento Reduzido. Na mesma região do céu, a comparação de duas capturas encontrou 3.068 de 6.960 amostras com mudança de cor em movimento normal e uma de 6.960 em movimento reduzido. |
| EXE Windows | Empacotamento concluído. O EXE abriu o vídeo correspondente e chegou ao Hub 3D em sessões isoladas nas resoluções 450 × 800 e 1280 × 720. |
| APK Android | Empacotamento concluído. Biblioteca ARM64 e dados do jogo presentes. Assinatura v2 validada e certificado compatível com a r13. A abertura e a fluidez em dispositivo ainda aguardam teste. |
| Rastreabilidade | O manifesto registra as entradas da mesma revisão. `SHA256SUMS.txt` na pasta de entrega identifica o APK, o lançador Windows, o executável interno e os dados principais. |

Os arquivos estão em `F:/Testes de jogos/Dislyte Local - Teste/LOBO-alfa-0.5.0-candidata-r14`, com instruções no `README.md`, logs e manifesto. O EXE deve permanecer com as pastas do pacote Windows.

## Próximo aceite

Conferir no Pixel 7 virtual com GPU do computador e no Galaxy S23 Ultra o perfil `LOBO_GPU_PROFILE`, o toque, a fluidez e a leitura do Hub em dia, noite e tempestade. No S23 Ultra, repetir a Rota Dourada com versão identificada e conferir a retomada após fechar o aplicativo. Registrar também a atualização sobre um save da r13. As rodadas de validação usam os critérios da [auditoria da candidata à Alfa](2026-12-11_auditoria-e-candidata-alfa.md#5-próxima-compilação-proposta--050-alpha-candidata-interna) e da [Rota Dourada](ROTA-DOURADA-BOLA-PERDIDA.md). A estimativa ponderada permanece a da última rodada aceita.
