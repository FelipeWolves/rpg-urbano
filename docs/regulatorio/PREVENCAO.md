# REG-IA-04 · Prevenção antes de gerar

**15/12/2026 · Triagem local executada, revisão aberta.** [Governança](GOVERNANCA-IA.md) · [Política do projeto](../projeto/POLITICA-VERSIONAMENTO.md) · [Central](../../scripts/README.md)

## Resultado registrado

Na base a1d556c com alterações locais, o relatório REG-IA-04-20261215-160213-885 relaciona as 14 tarefas do REG-IA-03. Os 13 textos descrevem elementos arquitetônicos e objetos. A triagem por termos e a conferência do vocabulário não identificaram menções explícitas a obras, autores, personagens ou franquias de terceiros. A tarefa GEN-053F6B09A746A8CE utiliza três vistas do Lobo. Conferir as imagens originais e suas permissões com a ficha privada do [REG-IA-03](GERACOES.md).

Nos 106 arquivos de código examinados, nenhuma linha correspondeu aos padrões de licença ou procedência. Continua pendente a comprovação do filtro de código público do Codex. O projeto não forneceu evidência que permita afirmar se esse controle está ativo ou disponível na configuração em uso. Essa revisão é independente do inventário de bibliotecas REG-IA-02.

## Antes de gerar um ativo

1. Salvar o texto final em UTF-8 na pasta local `entregas/11-distribuicao-servicos-e-direitos/privado/prompts/`. Usar um nome simples, por exemplo `praca-v01.txt`. Não colocar chaves ou dados pessoais no texto.
2. Executar `pwsh -NoProfile -File scripts/Central.ps1 Prevencao -Rascunho praca-v01.txt -Gravar`. Essa opção examina somente o TXT escolhido. A opção 7 do menu executa a consulta geral, incluindo as tarefas históricas e os rascunhos existentes.
3. Conferir manualmente o texto completo, inclusive referências negativas, nomes próprios e alusões. Descrever com termos originais a composição, materiais, formas, movimento e luz. Revisar a origem das imagens e o direito de usá-las. Se necessário, reformular o texto, retirar a referência indevida e repetir a verificação. Não alterar registros históricos.
4. Registrar na [ficha do ativo](../../entregas/11-distribuicao-servicos-e-direitos/MODELO-ATIVO.md) o SHA-256 do texto conferido, a data, o responsável, a decisão, o identificador do relatório e a referência privada da permissão de entrada. Para uma tarefa sem texto, indicar a análise das imagens. Repetir se a entrada mudar. Para uso do Tripo, manter estimativa e aceite prévio do gasto.

## Código público

A [rotina](../../scripts/regulatorio/Conferir-Prevencao.ps1) busca avisos de licença, links de repositórios e sinais declarados de adaptação no código local de src, app, include, tools e no Source e Plugins do projeto Unreal. Uma ocorrência pede revisão de origem e condições. A busca não compara trechos com repositórios externos nem detecta toda reprodução sem atribuição. As [regras locais](../../scripts/regulatorio/regras-prevencao.json) contêm exemplos para triagem e a lista de ferramentas de código a conferir. Atualizar essa lista ao adotar outra ferramenta.

Conferir o controle na ferramenta ou com o administrador, para a conta e o ambiente usados. Registrar a evidência fora do Git e apenas sua referência em `entregas/11-distribuicao-servicos-e-direitos/privado/filtros-codigo.json`. O exemplo representa o estado ainda pendente.

```json
[
  {"ferramenta":"Codex","estado":"pendente","data":"","referencia":""}
]
```

Preencher `bloqueio-ativo` somente com comprovação, data em AAAA-MM-DD e referência interna com 3 a 64 letras ASCII, números, hífens ou sublinhados. Se indisponível ou incerto, manter pendente e registrar a limitação. Revalidar ao mudar de conta, ambiente ou ferramenta. A automação verifica o preenchimento da declaração. Não consulta contas, altera configurações, autentica comprovantes ou libera automaticamente o uso do código.

## Verificação e limites

Com `-Gravar`, a central cria resumo e revisao.json em build/regulatorio. Registra chaves, hashes, motivos e localizações de código sem copiar o prompt, as imagens ou o conteúdo das linhas. O código 0 indica ausência de alertas no recorte, 2 indica revisão necessária e 1 indica erro. O [teste isolado](../../scripts/regulatorio/Testar-Prevencao.ps1) usa dados fictícios. A triagem é preventiva, não intercepta comandos externos e não substitui o aceite humano.
