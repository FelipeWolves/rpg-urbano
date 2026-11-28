# Pub, caçadas, instrumentos e Games

Diretriz de design recebida na consolidação v02 de 23/11/2026. Frente futura, orientada a dados. As prioridades da Pré-Alfa seguem a fila técnica.

## Quadro Negro

Diárias e semanais são metas recorrentes de progressão com recompensas configuráveis. Caçadas são contratos de alvos ou chefes específicos, com contratante, briefing narrativo, pista de localização vinculada ao Terminal ou à região e recompensas em Ouro, Gemas, Notas Musicais ou equipamentos.

A ficha deve exibir obrigatoriamente o nível de ameaça relativo ao nível atual da conta e à média de nível dos personagens da equipe selecionada ou disponível. O jogador deve distinguir desafio abaixo do nível, equilibrado ou arriscado. A ficha deve explicitar personagem, tipo, sintonia ou classe obrigatória e informar se o requisito vale para aceitar ou iniciar o contrato. Fórmula, limiares e seleção da equipe disponível ficam para o contrato de Caçadas.

## Piloto do Quadro Negro — QA

Abra **Pub** pelo Hub 2D ou 3D. Três contratos fictícios mostram briefing, pista no Terminal, ameaça relativa à conta e à equipe, requisitos de início e estado do recibo. Este recorte usa conta nível 12 e equipe média 12, ambos dados de teste. Uma diferença de até dois níveis é equilibrada. A partir de três níveis acima ou abaixo, a ficha indica desafio arriscado ou abaixo do nível.

| Contrato | Nível | Encontro | Estado com o perfil de QA |
| --- | ---: | --- | --- |
| O Farol Apagado | 8 | Ritual | Disponível, abaixo do nível |
| O Eco da Madrugada | 12 | Ritual com fase | Disponível, equilibrado |
| O Vigia do Subsolo | 20 | Ritual com fase | Arriscado, bloqueado pelos requisitos |

A vitória registra um recibo por contrato e por sessão. O quadro mostra o estado do recibo e a ficha permite consultá-lo. Derrota e abandono não emitem recibo. É possível repetir contratos disponíveis, e o quadro preserva os recibos até encerrar a prévia. As instâncias PvE do Pub são isoladas dos laboratórios do Terminal e da História.

**Reteste em jogo:** entrar pelos dois Hubs, abrir a ficha bloqueada e conferir o motivo, iniciar uma caçada, abandonar e confirmar ausência de recibo. Depois vencer, voltar ao quadro, abrir o recibo e repetir a caçada. Verificar retorno ao Hub e ausência de novo recibo. Diário, semanais, persistência, instrumentos e economia real ficam para as etapas próprias.

## Piano e instrumentos

Personagens obtidos e habilitados, fichas ou partituras conquistadas podem desbloquear a execução musical. Os efeitos devem ter impacto relevante na jogabilidade.

- Bônus permanentes ligados a marcos de domínio musical e combinações de instrumentistas.
- Bônus temporários ativados antes de fases, missões PvE e eventos, com duração por tempo ou número de batalhas. A integração usa os modificadores de combate e preserva os contratos ESC e SIS.

A evolução musical se conecta progressivamente a Games. Pub e Games devem ter acessos independentes de suas posições atuais no Hub. Devem poder mudar de lugar, ficar vizinhos ou compartilhar um polo sem quebrar as referências aos seus sistemas.

## Salão e balcão

Interações leves dos personagens no salão compõem a ambientação. Balcão e Barman permanecem opcionais e em aberto para bebidas consumíveis em troca de moedas ou recursos, com efeitos pontuais ou buffs leves.

## Aceite futuro

Validar o indicador de ameaça com mudanças no nível da conta e da equipe, a exibição e aplicação dos requisitos de cada caçada, a ativação e duração dos bônus e a troca de posição dos acessos do Pub e de Games.
