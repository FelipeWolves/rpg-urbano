# Atlas Geral e Árvores de Correlação — núcleo de QA

**Data:** 28/11/2026

O módulo C++ expõe quatro entradas fictícias (dois personagens, uma facção e um evento) e três vínculos. Cada entrada tem ID, tipo, nome, biografia e afiliação quando aplicável. O catálogo inclui entradas antes de serem registradas, e o estado de registro pertence à sessão de QA.

| Correlação | Registros exigidos | Pré-requisitos | Recibo de QA |
| --- | --- | --- | --- |
| Juramento | Guardiã da Estação e Vigias da Plataforma | Nenhum | Duas fichas fictícias |
| Mensagem | Mensageiro da Chuva e Vigias da Plataforma | Juramento resgatado | Um bilhete fictício |
| Revezamento | Apagão da Plataforma | Juramento e Mensagem resgatados | Um buff fictício |

Um vínculo aparece como desconhecido, bloqueado, disponível ou resgatado. Cada resgate gera um único recibo por sessão. Os recibos são consultáveis em memória. Fichas, itens e buffs nessa etapa são dados de QA para validar o contrato de recompensa.

## Prévia da Ala Geral

Abra **Biblioteca** no Hub 2D ou 3D. No panorama, selecione **Atlas Geral** ou **Sociograma**. O painel de consulta também tem a aba **Recibos de QA**. Para trocar a capa, entre em **Compêndios**, selecione o Volume 1 e use **Trocar capa (QA)**. Para diagnóstico, `-AtlasQA` e **F4** continuam disponíveis.

1. Abra a ficha da Guardiã ainda sem registro. Confira biografia, afiliação, motivo da inclusão no Atlas e vínculo com o conto fictício **Último Embarque**.
2. Em Árvores de Correlação, abra **Juramento** e confira os registros faltantes. Use **Simular registro** nas fichas da Guardiã e dos Vigias.
3. Resgate Juramento e consulte o recibo. Volte ao vínculo e confirme que está **Resgatado**. Registre Mensageiro e Apagão e siga até Revezamento.
4. Confira os três recibos e volte ao Hub pelo botão ou por **Esc**. Os registros e recibos persistem no save literário isolado de QA. Reabra a prévia e confira os recibos resgatados.

## Integração com História em QA

Abra História pelo Trem Regional e o Atlas pela Biblioteca. Os atalhos de diagnóstico continuam disponíveis. Em Último Embarque, a chegada registra os Vigias, qualquer rota registra o Mensageiro, o Portão registra a Guardiã e o chefe registra o Apagão. Repetir uma fase não duplica registros. O Atlas restaura esses registros a partir do save de História, mesmo ao abrir a Ala Geral primeiro. Os recibos e registros manuais são gravados no save literário isolado de QA.

Confira no reteste: completar uma fase, voltar ao Hub, abrir o Atlas, ver o registro e verificar quais pré-requisitos ainda faltam. Reinicie a prévia, abra o Atlas antes da História e confirme a restauração dos registros concedidos por fases.

## Próximo corte

Definir quais eventos da História registram cada entrada quando o catálogo por livro e conto chegar. Persistência de produção, arte e recompensas reais são etapas posteriores. A Ala Privada e o acesso ao Lab - Exp seguem seus contratos independentes.
