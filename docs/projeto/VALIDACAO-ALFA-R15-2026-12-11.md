# Candidata interna à Alfa 0.5.0 · r15

**11/12/2026.** O APK Android ARM64/ASTC, código 15, e o EXE Win64 Development foram preparados a partir da mesma fotografia do projeto. O diretório de entrega é `F:/Testes de jogos/Dislyte Local - Teste/LOBO-alfa-0.5.0-candidata-r15`. A candidata direciona o próximo aceite do Hub e mantém o registro histórico da [r14](VALIDACAO-ALFA-R14-2026-12-11.md).

## Alterações

- A chuva 3D acompanha o mapa exterior inteiro nas vistas panorâmica e focada. A aproximação da câmera suaviza o tamanho das gotas mais próximas.
- O escoamento cobre as superfícies mapeadas nas três alas. A grade liga pisos, desníveis, degraus, coberturas, trilhos, pontos baixos e bordas de descarga. O modelo liga 17 captações a uma grade de 944 células ativas. A fonte continua com ondulações no impacto.
- As seis árvores existentes alimentam as origens das folhas a partir da posição de cada instância. Nuvens, copas, folhas e precipitação compartilham o estado de vento. O alcance e a densidade dos efeitos respeitam o perfil Android. [Diretriz visual e limites da drenagem](../../entregas/07-cenarios3d-personagens-animacoes/2026-12-11_diretriz-acabamento-hub-3d.md#chuva-e-escoamento-em-todo-o-hub--r15).

## Evidências da rodada

| Recorte | Resultado |
| --- | --- |
| Prévia Windows | Capturas do panorama e dos três focos em tempestade. Cada execução registrou chão molhado e fluxo nas três alas e seis origens de folhas. A ala esquerda também foi capturada após o ajuste das gotas próximas. |
| EXE | Windows em retrato e paisagem abre o vídeo correspondente e chega ao Hub. |
| APK | Pacote contém a biblioteca ARM64 e os dados do jogo. Assinatura v2 válida e certificado compatível com a instalação anterior. |
| Rastreabilidade | Entradas no `snapshot.json`. Hashes do APK, EXE e dados principais em `SHA256SUMS.txt`. |

## Próximo aceite no aparelho

Na ala esquerda, verificar a Biblioteca, o Lab e o monotrilho. No centro, observar a marquise, o quiosque e a fonte. Na direita, conferir a Arena, o viaduto, as escadas e o terreno inferior do Pub. Alternar panorama, foco, chuva, tempestade, tempo limpo e Movimento Reduzido. No Pixel 7 virtual e no S23 Ultra, confirmar o perfil no log e a fluidez sob chuva. O selo, a reabertura e o andamento da História fazem parte da regressão de instalação sobre a versão anterior.
