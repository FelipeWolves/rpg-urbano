# Validações da Pré-Alfa r12

**10/12/2026 · Teste interno.** Windows Development e Android ARM64/ASTC, API 36, código 12. Os pacotes usam a mesma cópia do jogo, baseada em `6609d72` com mudanças locais rastreadas por `snapshot.json`. As abas de autoria foram compiladas no projeto editável depois de preparar essa cópia.

Os arquivos locais estão em `F:/Testes de jogos/Dislyte Local - Teste/LOBO-pre-alfa-2026-12-10-r12`. Abra `Windows/RpgEngineProbe.exe` com os arquivos da pasta juntos. No Android, use `LOBO-pre-alfa-2026-12-10-android-r12.apk`. O manifesto registra os hashes de entrada e `SHA256SUMS.txt` registra os dos artefatos principais.

| Verificação | Resultado observado | Evidência local |
|---|---|---|
| Regressão nativa | 154/154 verificações, incluindo 25 do tutorial. | [Resultado estruturado](../relatorios/atuais/TUTORIAL-R12-2026-12-10-TESTES.json) |
| Windows | Build e pacote concluídos. Vídeo correto e chegada ao hub em 450 × 800 e 1280 × 720. A sondagem do EXE aprovou os mesmos 11 checkpoints nos dois processos. | `build-windows.log` e `QA-Windows-Pacote/{retrato,paisagem}/jogo.log` |
| Android virtual | APK gerado, assinatura v2 verificada e atualização instalada. A abertura em retrato chegou ao hub com a GPU do computador. O SwiftShader parou na checagem Vulkan. | `build-android.log`, `validacao-android.txt` e `validacao-android-host.txt` |
| A Bola Perdida, prévia Windows | Duas vitórias automatizadas em retrato, retorno a 2/10 e selo único. A reabertura em paisagem restaurou progresso, equipamento e bônus no mesmo perfil isolado. | `QA-Rota/vitorias.log` e `QA-Rota/reabertura.log` |
| Jovem Lobo, prévia Windows | Material visível em retrato e paisagem após preparar o shader antes de registrar a malha. | Pastas `QA-Rota-Dourada/lobo-final-retrato-25e3ee0a` e `QA-Rota-Dourada/lobo-final-paisagem-715744da` no diretório de testes |
| Autoria, projeto editável | Compilação e `LOBO.Authoring.Tabs` aprovados. O teste abriu as duas abas e carregou o mapa base e a classe da vitrine de Kouryshuu. | `build-editor-autoria.log` e `QA-Autoria/tabs.log` |

Os 154 casos abrangem 10 de pipeline, 8 de controles, 13 de efeitos periódicos, 13 de Felipe, 2 de troca do hub, 11 do piloto, 7 de ondas, 11 de fases PvE, 14 de frentes compartilhadas, 13 de equipes sequenciais, 12 de feedback, 8 do Clássico, 7 de save visual e 25 do tutorial.

## Aceites pendentes

- Percorrer a [Rota Dourada](ROTA-DOURADA-BOLA-PERDIDA.md) pela interface e com perfil limpo, da abertura à vitória, ao inventário e à reabertura. Repetir no Galaxy S23 Ultra com artefato rastreado. Conferir áudio, toque, áreas seguras e desempenho.
- Criar, editar, validar, salvar e reabrir uma fase na aba, depois concluir a luta de teste. Salvar um ajuste de holograma ou câmera e conferir a vitrine de Kouryshuu na prévia. [Guia de autoria](EDITOR-FASES-UNREAL.md)
- Retestar a vitrine e a batalha de pontuação do Kouryshuu nos pacotes r12. Conferir os clipes de repouso de Gib v02 e Jackky, sinalizados com versão de recurso desconhecida durante a preparação.
