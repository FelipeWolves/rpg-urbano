# Catálogos de equipamentos — Padrão e Clássico

Os dois JSON recebidos foram arquivados sem alteração em data/presentation. O Padrão define 25 conjuntos e seis espaços. O Clássico define 13 itens e cinco espaços. Regras, atributos, efeitos, drops e maestria de habilidades ficam como dados de design recebidos para a implementação de equipamento.

Na prévia, abra **Equipe / Save → Catálogos de equipamentos (desenvolvimento)**. Alterne entre **Padrão** e **Clássico**. Cada item, conjunto ou espaço expõe o ID técnico e um campo de nome editável. As descrições recebidas aparecem para consulta.

**Salvar nome** grava a substituição local por catálogo e ID na configuração do jogo. Salvar com o campo vazio restaura o nome recebido. As alterações locais servem para experimentação. Para publicar um nome aprovado, ele deve ser copiado ao campo displayName do JSON canônico e entrar no próximo pacote. Os IDs, as descrições e o catálogo recebido foram preservados nesta entrega.

O acesso à tela depende de uma compilação de desenvolvimento. A preparação inclui os JSON. O teste em jogo precisa conferir renderização, troca de perfil, persistência ao reabrir, restauração e teclado virtual no Android.