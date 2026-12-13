# Android · Ambiente de referência

[Estado oficial do LOBO](ESTADO.md) · [Pendências e aceites](PENDENCIAS.md)

Samsung Galaxy S23 Ultra confirmado. O aceite final da candidata pelo usuário segue aberto. O Pixel 7 virtual tem registro próprio.

No Android, o Hub abre em retrato. Panorama pede paisagem, inclusive em Opções. Focar uma área ou entrar num destino restaura o retrato. O iOS permanece em retrato.

A Unreal seleciona o perfil do dispositivo. O registro LOBO_GPU_PROFILE informa o perfil ativo, modelo, GPU, efeitos, sombras e escala. A presença do registro por si só não comprova fluidez.

## Histórico técnico

> **10/12/2026 · r12.** APK de desenvolvimento ARM64/ASTC, código 12, API 36, com assinatura verificada e atualização instalada no emulador LOBO_API36_x64. Com GPU do computador, a abertura em retrato chegou ao hub. O SwiftShader parou na checagem do perfil Vulkan. O percurso completo no S23 Ultra permanece pendente. [Pacote e evidências](VALIDACAO-PRE-ALFA-R12-2026-12-10.md).

> **04/12/2026.** APK local de desenvolvimento 0.0.0.48.06-pre-alpha, código 5, ARM64/ASTC com dados embutidos, gerado em `build/releases/version_pre_alfa_0.0.0.48.06`. Assinatura verificada. Atualização instalada sobre o código 4 no Pixel 7 virtual LOBO_API36_x64, com data de primeira instalação preservada. Inicialização com Vulkan, toque, Hub 3D e fluxo do Kouryshuu conferidos. O HUD em retrato ainda sobrepõe parte da cabeça do chefe. Aparelho físico pendente.


> **28/11/2026.** O APK 0.0.0.34.60-pre-alpha, código 4 com a Estante de contos, está instalado no Pixel 7 virtual LOBO_API36_x64. Inicialização com Vulkan e carregamento do Hub confirmados. Reteste da Estante pendente. [Pacote e roteiro](2026-11-28_pre-alfa-34-60_v01.md).

> **Entrega concluída:** [projeto Unreal estável e guia de abertura](UNREAL-PROJETO-ESTAVEL.md). Controle de tela encerrado por solicitação; nova interação com o editor exige nova liberação. Atualização documental/Git apenas após essa solicitação.

> **23/11/2026.** SDK validado pelo Turnkey e APK de desenvolvimento testado no Pixel 7 virtual. As notas anteriores preservam o histórico. O resultado vigente está nas seções de teste e orientação abaixo.

# Android — instalação observada e dependências de teste

Conferência somente leitura em20/11/2026. Não foi aberto Android Studio, Java, adb, emulador, sdkmanager ou Unreal; nenhuma instalação, licença aceita, configuração, virtualização ou rede modificada.

## Evidência local

| Componente | Estado confirmado | O que isso não confirma |
|---|---|---|
| Android Studio | Registro do Windows:2026.2.2.9; DisplayIcon aponta D:\Android\bin\studio.exe. product-info.json e studio64.exe presentes em D:\Android; build262.10968.63.2622.16840690 | Compatibilidade do ambiente de build com Unreal 5.8.4 ou SDK completo |
| Java incluído | D:\Android\jbr\release informa25.0.4, JetBrains | Não executar nem selecionar esse Java para Gradle antes de verificar compatibilidade |
| SDK/NDK/AVD | Caminhos padrão consultados não encontrados; caminhos personalizados/configuração não identificados nessa checagem limitada | Não concluir que não existem em outro local; nem marcar AVD pronto |
| Unreal | Android_SDK.json da instalação5.8.4 foi lido: platformsandroid-36, build-tools36.0.0, cmake3.22.1, ndk27.2.12479018; faixaMain/Minr27c, Maxr29 | Valores locais são referência de conferência, não prova de SDK instalado/funcional; faixa permitida não é preferência por versão máxima |
| Dispositivo | Usuário informa S23 Ultra para etapa posterior; AVD8 GB como ambiente inicial desejado | Nenhum aparelho/emulador foi iniciado ou reconhecido poradb nesta entrega |

RegistroAndroid: instalação do programa confirmada. ToolchainAndroid pronto: **não confirmado**. AVD instalado/configurado: **não confirmado**. APK compilado/instalado: **não**. Desempenho mobile: **não medido**.

## Matriz de trabalho e critérios — execução futura

| Ordem | Trabalho nosso | Dependência | Evidência para encerrar |
|---|---|---|---|
|1| Localizar SDK/NDK/JDK e configuraçãoUnreal usando metadados locais, listar versões sem executar ferramentas quando possível | Instalação existente; nenhum novo download necessário para inventário | Caminhos/versões e divergências registrados, sem segredos |
|2| Comparar toolchain/Java/Gradle e suporteAndroidARM64 da engine instalada com requisitos da5.8.4 | Ordem1; conferir documentação/localBuild antes de mudar configuração | Matriz compatível, faltante ou não verificada; plano preciso antes de instalação |
|3| Preparar apresentação mobile testável no Windows | AUT-01–03; não exige AVD ou celular | Layout/entrada separados da plataforma, sem chamar simulação de APK |
|4| Conferir/criar perfil AVD quando autorizado | SDK/emulator/system-image; ABI compatível com binárioUE, aceleração virtualização/renderizador e memória do host | AVD inicia e é reconhecido; versãoAPI/ABI/GPU/RAM explícitas.8 GB alocados não equivalem a8 GB físicos do celular |
|5| BuildAndroid mínimo com mídia/arena provisória | Toolchain compatível, suporteAndroidUE e plano de assinatura de desenvolvimento | Saída de build, manifestoABI/API e tamanho; corrigir erro isoladamente |
|6| Instalar/abrir/encerrar no AVD compatível | Ordem4/5 e autorização de execução | Sem tela preta, controles/retrato/retomada/save; log resumido e limites. Não instalar apenas arrastando APK incompatível |
|7| S23 Ultra e aparelho mínimo representativo quando disponíveis | DepuraçãoUSB autorizada, ABI/renderizador compatível e consentimento para instalação | Áreas seguras, toque, memória, GPU, temperatura/bateria e30/60FPS medidos. S23 Ultra não certifica mínimo intermediário |

Nenhuma etapa acima foi executada por este plano. Instalação de sistema-imagem, componentesSDK/NDK ou ajustes de virtualização/rede exigem autorização aplicável; não usar bypass de política. Não reinstalarAndroid Studio apenas porque os caminhos padrão não apareceram.

## Pendências específicas

Localização real do SDK/NDK e da pastaAVD; versão da imagem/ABI/renderizador; suporteAndroid da engine; Java compatível; ambiente de assinatura de teste; memória disponível doPC. Não solicitar credenciais ou chaves privadas no repositório. Imagem mobile ausente no Windows já foi esclarecida como janela vertical da versãoCanvas; não é falha de umAPK que não foi produzido.

Metas4K/HDR/ultrarrealismo/física/presets são requisitos desejados a avaliar. LOD/downscale/AVD não garantemFPS, custo de decodificação de vídeo ou compatibilidade de todos os recursos. Não publicar mínimos de hardware antes de medições.

ConferênciaAndroid20/11 concluída em leitura:Studio D:\Android presente;SdkPath vazio,SDK/NDK/AVD não localizados nas configurações/caminhos examinados. Java25doStudio fora da matriz suportada doGradle8.13/AGP8.13.0daengine. [Resultado e próximos passos](ANDROID-CHECK-2026-11-20.md). Não instalar/configurar/executar automaticamente;buscar SDK personalizado ou preparar componentes/JDK compatível sob autorização. AUTWindows não bloqueado.

## Atualização após instalação manual —20/11/2026

SDK confirmado em **D:\AndroidSDK**. NDK27.2.12479018,CMake3.22.1,BuildTools36.0.0,PlatformTools37.0.3,Emulator37.3.10 eCommandLineTools presentes por arquivos/metadados. Também presentesCMake4.1.0 eBuildTools37.0.0. PorémSDKPlatforms contém apenasandroid-37.0;**platforms/android-36/android.jar não existe**. BuildTools36 não substitui SDKPlatform36. Ainda falta instalarAPI36estável para a base escolhida e confirmar caminho doJDK17 separado. Nenhuma pasta system-images noSDK;AVD não confirmado. Somente leitura,nada executado/configurado. O diagnóstico anterior deSDKnão localizado é histórico e foi superado por esta instalação.

API36 confirmada após nova instalação manual: D:\AndroidSDK\platforms\android-36\android.jar presente, ApiLevel36/revisão2. Pendência da Platform36 resolvida; restam confirmar caminho JDK17 e preparar/validar AVD e build. D:\Java\jdk-17 não localizado; isso não exclui instalação em outro caminho. Nenhuma ferramenta executada.

JDK separado confirmado por metadados: D:\AndroidJava\jdk-17.0.21.1+2, Eclipse Adoptium, Java17.0.21.1, x86_64; java.exe e javac.exe presentes. FamíliaJava17 alinhada ao build planejado; não executado. Pendência de localização doJDK resolvida. Próximo: indicar naUnreal os caminhos SDK D:\AndroidSDK, NDK D:\AndroidSDK\ndk\27.2.12479018 e esteJDK, depois validar toolchain/AVD. Nenhuma configuração realizada pelo assistente;buildAndroid ainda não testado.

## Teste no Pixel 7 virtual em 23/11/2026

O Turnkey da Unreal 5.8.4 validou o NDK r27c com os caminhos de SDK, NDK e JDK fornecidos à sessão do build. O Pixel 7 virtual com API 36 e imagem x86_64 anunciou suporte à tradução ARM64. O APK de desenvolvimento ARM64/ASTC foi gerado e instalado pelo ADB.

O primeiro APK abriu em paisagem, mas encerrou ao criar uma textura no OpenGL do emulador. A configuração Android passou a usar retrato e habilitar Vulkan no perfil genérico. O APK passou a incluir os dados locais. A câmera padrão libera o viewport em dispositivos móveis e a interface Android dispensa os joysticks virtuais padrão.

O Hub carregou os sete destinos, o gesto horizontal mudou a área do panorama 2D e do Hub 3D e o Terminal abriu a batalha de equipe. A seleção de habilidade e alvo seguida de confirmação foi aceita pelo núcleo. O player Android abriu o vídeo na primeira tentativa, desenhou a imagem e concluiu a reprodução e o comando de segurar para pular em testes separados.

O AndroidMedia com Vulkan exibiu cores incorretas no AVD. Um quadro do MP4 original, decodificado no Windows, confirmou que as asas eram brancas e o fundo azulado, enquanto o Android exibiu vermelho e verde na mesma cena. Esse é um problema de apresentação do vídeo, separado de abertura e controle de reprodução. O Electra chegou ao fim da reprodução, mas exibiu tela preta no AVD. Com AndroidMedia e Android.EnableMediaPlayerBRIR=0, a cópia dos quadros pela CPU restaurou as cores esperadas no emulador sem alterar o MP4.

O indicador de vídeo assistido não persistiu entre reproduções no AVD. Revisar o armazenamento do aplicativo e validar o áudio, o acabamento em retrato, uma batalha completa, o desempenho e a compatibilidade em aparelho físico. O APK de desenvolvimento é local, em build/android-smoke-media-cpu, e fica fora do Git.

## Orientação do Hub e da abertura no Android

- Os Hubs 2D e 3D abrem em retrato por padrão. **Panorama** pede paisagem e **Focar área**, **Esquerda**, **Centro** ou **Direita** pedem retrato.
- O panorama horizontal no Android é experimental em ambos os Hubs. O retrato permanece o formato de referência do jogo mobile. A visão horizontal continua disponível para PC/Windows e para a futura distribuição pela Steam.
- A abertura pede a orientação correspondente às dimensões cadastradas do vídeo, independentemente do Hub que a abriu. O player ajusta o vídeo inteiro à área disponível. Ao terminar, pular ou falhar após iniciar, retorna ao mesmo Hub em retrato, com a área anterior em foco.
- Este pacote de teste prefere o MP4 horizontal existente. AndroidIntroPreferLandscape=False restaura a preferência pela variante vertical, com fallback para o outro vídeo cadastrado. Essa opção seleciona o arquivo, e a proporção do arquivo selecionado determina a orientação.

Reteste de orientação no Pixel 7 virtual (API 36): Panorama 2D e 3D alternaram de 1080 × 2400 para 2400 × 1080. Focar área restaurou 1080 × 2400 nos dois. O MP4 horizontal girou a tela ao abrir nos dois Hubs e preservou o quadro inteiro. O fim natural no Hub 2D e o comando de pular no Hub 3D restauraram retrato sem falha. O APK de teste da variante vertical manteve 1080 × 2400 durante a reprodução. A opção do projeto foi restaurada para preferir o MP4 horizontal no pacote principal de teste.

## Qualidade gráfica automática por GPU

Em 11/12/2026, o projeto habilitou o seletor de perfis Android da Unreal. A qualidade inicial usa as regras da engine por família de GPU e capacidade gráfica. Quando o aparelho cai no perfil Android genérico, distância de visão, sombras, texturas, efeitos e folhagem usam o nível médio como base. O Pixel 7 virtual deve usar o perfil leve de emulador. O Hub ajusta o orçamento de chuva ao nível de efeitos. As configurações de Vulkan foram preservadas.

No próximo teste, abrir o jogo no emulador com aceleração gráfica e no Galaxy S23 Ultra. Conferir o perfil escolhido, a família da GPU e os níveis de efeitos e sombras no log, e observar a fluidez do Hub 3D em dia e chuva. O perfil é escolhido na inicialização.

```powershell
adb logcat -d | Select-String 'LOBO_GPU_PROFILE'
```
