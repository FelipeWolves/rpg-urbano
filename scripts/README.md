# Central de automações do LOBO

Para uma conferência local, abra **[Central.cmd](Central.cmd)** no Windows. O menu oferece catálogo, verificação de avisos e controle histórico da r18. Nenhuma dessas opções escreve relatórios. A terceira exige o inventário local original e serve apenas para conferir a referência. Use PowerShell 7.3 ou superior.

## Uso por pessoas, Dot e outros agentes

Na raiz do repositório, comece com a ajuda ou filtre pelo assunto. Os comandos funcionam sem usar a tela do jogo.

```powershell
pwsh -NoProfile -File scripts/Central.ps1
pwsh -NoProfile -File scripts/Central.ps1 Catalogo -Filtro atlas
pwsh -NoProfile -File scripts/Central.ps1 Avisos
pwsh -NoProfile -File scripts/Central.ps1 Comparar -Inventario REG-IA-02-20261215-114902-226
```

- **Catalogo** lista os scripts de `scripts/` e os atalhos da raiz. O filtro pesquisa o caminho. Leia o arquivo indicado e suas dependências antes de usar uma rotina fora da central. A categoria descreve a finalidade, sem autorização automática de execução.
- **Avisos** compara as referências de ProbeCredits.cpp com os arquivos UTF-8 em Content/Notices. Não avalia obrigações jurídicas ou o conteúdo de um APK.
- **Comparar** lê uma pasta concluída em `build/regulatorio/`. Troque o ID do exemplo pelo inventário da versão em análise. Com `-Gravar`, escreve apenas um novo relatório datado. Sem esse parâmetro, apenas imprime o resumo. A data do inventário determina a idade das evidências.
- **Auditar** exige uma versão explícita, arquivos locais confiáveis da build completa, estágio preservado, Unreal e cache Gradle. Gera inventário, cópias locais de evidências e comparação em `build/regulatorio/`. Não gera o jogo. Para instalações com caminhos diferentes, use os parâmetros do [auditor](regulatorio/Auditar-Dependencias.ps1) e depois Comparar.

```powershell
pwsh -NoProfile -File scripts/Central.ps1 Auditar -Versao 0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub
```

**Códigos de comparação** — 0 sem diferenças no escopo, 2 revisão necessária, 1 falha ou entrada incompleta. Uma alteração de versão aparece como saída e entrada. A comparação ignora ordem e número de linha. Preserve o código de saída ao chamar a partir de outra ferramenta. Execute em processo separado, sem carregar o script na sessão por dot sourcing.

## Onde fica cada rotina

- [regulatorio/](regulatorio/) reúne inventários, conferências de Windows e Android, [comparação](regulatorio/Comparar-Dependencias.ps1) e [teste isolado](regulatorio/Testar-Comparador.ps1). O teste cria e remove apenas sua pasta temporária. A referência r18 fica versionável e só muda com revisão explícita. Veja [escopo e limites](../docs/regulatorio/LICENCAS.md#reg-ia-02d).
- [builds/](builds/README.md) contém geração e versionamento. Pode consumir recursos e alterar saídas.
- [unreal/](unreal/) inclui rotinas que acionam o editor. Os scripts de preparação, testes nativos e verificações por área permanecem no nível principal desta pasta para preservar chamadas existentes. Mesmo um plano de teste antigo pode gravar documentos.
- Os atalhos de execução na raiz continuam nos caminhos conhecidos. Não duplicar implementações. Para novas rotinas, usar uma subpasta por domínio em `scripts/`, descrever entradas, efeitos e saída resumida, e só adicionar à central comandos fixos revisados.

## Procedimento econômico

Consulte o resumo correspondente à tarefa e à revisão. Reutilize-o somente se as entradas continuarem válidas. Abra os registros divergentes ou o primeiro erro antes de ler arquivos extensos. Não envie evidências privadas, credenciais, dados de usuários ou logs brutos. A central não recebe comandos livres e não chama builds, editor, deploy, rede ou publicação. Use uma cópia confiável do projeto e confira mudanças nos scripts antes de executá-los. A central não isola código de terceiros.

## Caminhos portáveis no Windows

Use a opção **4** do menu ou `pwsh -NoProfile -File scripts/Central.ps1 Caminhos`. A consulta é local e inclui o índice Git, os arquivos novos não ignorados e os arquivos em entregas, inclusive os locais. Nenhum arquivo é enviado ou renomeado automaticamente. O verificador limita o resumo aos oito primeiros problemas.

- Limites internos de 150 caracteres desde a raiz do repositório e 240 incluindo o destino, o separador e a pasta extraída. Use um destino de até 89 caracteres para conservar a margem inteira. A meta para novos arquivos é 120 relativos. Evite nomes reservados pelo Windows, colisões de maiúsculas e minúsculas, pontos ou espaços finais e caracteres inválidos.
- Prefira `Personagens/<nome>/<variante>/<nome>-v02.fbx` e `<nome>-v02.jpg`. Use identificadores curtos e estáveis, por exemplo `parte-03-cor.jpg`. Guarde o identificador de origem e o nome recebido no inventário. Evite repetir pastas e transportar descrições inteiras ou UUIDs para nomes novos.
- Mantenha os arquivos originais recuperáveis. Se apenas uma mudança de pasta resolver o problema, preserve os vínculos internos, inclusive a pasta .fbm. Ao mudar uma imagem, corrija as referências, reimporte e confira materiais, rig e animações. Faça mudanças de assets internos da Unreal pelo editor. Preserve as regras de exclusão de materiais privados e confira o Git LFS.
- Para simular uma pasta de extração, use `pwsh -NoProfile -File scripts/git/Conferir-Caminhos.ps1 -Destino 'C:\Jogos\LOBO'`. Informe a pasta raiz final, incluindo a pasta adicional criada pelo descompactador. Os limites não cobrem automaticamente diretórios gerados em build, caches, versões antigas ou qualquer destino arbitrariamente longo.
- Em cada clone confiável, execute uma vez `pwsh -NoProfile -File scripts/git/Instalar-Verificacao.ps1`. O instalador copia a regra local de comprimento para pre-commit e preserva os hooks LFS. Se já houver outro pre-commit ou core.hooksPath, interrompe sem substituí-lo. O hook usa o índice do Git. O menu faz também as verificações de nomes e entregas locais. O gerador de versões em um clone Git executa a verificação do projeto antes de preparar o pacote.
