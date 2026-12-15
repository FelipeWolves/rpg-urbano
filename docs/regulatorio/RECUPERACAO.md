# REG-IA-05 · Preservação e recuperação das fontes

**15/12/2026 · Recuperação local verificada.** [Governança](GOVERNANCA-IA.md) · [Central](../../scripts/README.md) · [Rotina de backup](../../scripts/regulatorio/Conferir-Backup.ps1)

A partir do [REG-IA-06](AUTORIA.md), novas cópias também incluem as fichas privadas AUT presentes em privado/autoria. O resumo separa essa contagem das fichas GEN. As cópias anteriores permanecem válidas para seu escopo original.

## Nova cópia após recuperação do Atlas

REG-IA-05-20261215-163746-493 verificada por SHA-256. São 357 arquivos, incluindo 27 Blender, 81 fichas AUT (uma histórica) e 14 GEN. O teste local no Blender 5.3 das cinco bases antigas do Lobo e de HubPracaArvore encontrou zero blocos ausentes, zero bibliotecas vinculadas e nenhum caminho externo ausente. Lobo-rig-refino-06.blend está na pasta do piloto e o pincel acompanha a instalação do Blender. As seis referências ficam conferidas neste computador, sem alteração dos originais. A portabilidade para outro computador continua sem teste.

## O que foi recuperado

O inventário REG-IA-01-20261215-155403-998 encontrou as 16 fontes Blender do Git nos caminhos atuais do commit a1d556c, com conteúdo idêntico. Os caminhos locais e hashes das 20 fontes coincidem com o levantamento REG-IA-01-20261215-105817-233. A reorganização das 16 fontes foi reconciliada. As outras quatro continuam deliberadamente em recebidos, fora do Git.

| Fonte local adicional | Resultado do ensaio |
|---|---|
| HubPracaArvore.blend | Aberta. Referência antiga a um pincel do Blender. |
| PracaPiso-LOBO.blend | Aberta. |
| Hub-Urbano.blend | Aberta. |
| Kouryshuu_Asas_Cauda.blend | Aberta. As duas imagens externas de corpo, asas e cauda carregaram a partir da restauração. |

O ZIP privado `REG-IA-05-20261215-155522-517.zip` contém os 253 arquivos da pasta 07 e as 14 fichas locais do REG-IA-03. Inclui os 14 registros de tarefa. Seu SHA-256 é `195BC9AE17FCAAABEF120E7444056D084E04EE46D14AC17D303CAF35834090C1`. Foram conferidas as 267 entradas restauradas em pasta separada e uma segunda leitura integral do ZIP. Nenhum original foi sobrescrito. A presença de fichas incompletas na cópia não comprova autorização.

No Blender 5.3, as 20 fontes restauradas abriram sem bibliotecas vinculadas ou blocos de dados marcados como ausentes. Restam seis caminhos externos antigos para investigar. As versões 01 a 03 de Lobo-base-garra e 01 a 02 de Lobo-base-Tripo-rig citam Lobo-rig-refino-06.blend. A árvore cita essentials_brushes-gp_draw.blend. Conferir antes de relincar. O ensaio não avalia a aparência de cada material ou animação.

## Operação local

1. Fechar edições antes de criar a cópia. Na raiz, usar `pwsh -NoProfile -File scripts/Central.ps1 Backup -Gravar`. Cada chamada cria um ZIP novo com manifesto e um arquivo .sha256 ao lado, em `entregas/11-distribuicao-servicos-e-direitos/privado/backup/`. Reservar espaço para o conteúdo sem compressão.
2. Para conferir a última cópia sem extrair, usar a opção 6 ou `pwsh -NoProfile -File scripts/Central.ps1 Backup`. A conferência cobre integridade do arquivo armazenado. Não mede se as fontes mudaram desde a cópia.
3. Para testar uma cópia específica, usar `pwsh -NoProfile -File scripts/regulatorio/Conferir-Backup.ps1 -Copia REG-IA-05-20261215-155522-517 -Restaurar`. A saída fica em uma pasta nova dentro de `build/r05/`. Manter os dados isolados, abrir sem scripts automáticos, conferir imagens e só recuperar originais por decisão explícita. A cópia de teste pode ser retirada após a validação.
4. Usar apenas arquivos locais confiáveis. O ZIP não tem criptografia. O hash detecta diferenças, mas um arquivo e seu hash adjacente podem ser substituídos juntos. Conferir o hash registrado separadamente. O diretório privado e a restauração ficam fora do Git. Não anexar esses arquivos a relatórios, compartilhamentos públicos ou pacotes do jogo.

## Limites e continuidade

O backup atual cobre a pasta 07 e as fichas GEN e AUT. Código, outras entregas, contas e credenciais estão fora do escopo. A cópia no mesmo disco não protege contra perda da unidade. Falta definir um segundo destino privado autorizado e testar a recuperação a partir dele. Não houve transferência externa.
