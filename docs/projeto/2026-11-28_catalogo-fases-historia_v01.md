# Catálogo de fases dos contos

O arquivo data/presentation/story-phase-plan.json guarda a divisão de cada conto em fases. Use o ID estável do conto, listado em src/startup_presentation.cpp. A ordem da lista é a ordem das fases. Cada fase recebe id único dentro do conto, title e, quando aplicável, part com o número da parte ou cena literária a partir de 1.

O exemplo abaixo ilustra o formato. A seção chapters permanece vazia até a divisão oficial ser definida.

    {
      "schemaVersion": 1,
      "chapters": {
        "3-cenas": [
          { "id": "fase-a", "title": "Título de exemplo", "part": 1 }
        ]
      }
    }

No Modo História, abra um livro e selecione um conto. Quando a lista do conto estiver cadastrada, o detalhe mostra a contagem e os nomes em ordem. Contos sem lista válida seguem com **Fases a definir**. O piloto Último Embarque tem trilha e progresso de QA próprios.

Para editar dados na prévia, copie o JSON para Content/Presentation/data/presentation/story-phase-plan.json dentro do projeto Unreal e reabra o conto. A preparação do pacote inclui o arquivo canônico.

## Trilha jogável de QA

Na estante do Modo História, abra **Fases do catálogo (QA)**. A seção qaPilot usa as mesmas chaves de fase e acrescenta encounter, com os valores ritual e phased. O piloto começa com Patrulha de teste e Guardião de teste. O botão **Jogar fase disponível** inicia o primeiro encontro ainda em aberto. Vitória salva a conclusão e libera a fase seguinte. Derrota ou abandono permitem repetir. A tela mostra concluídas, disponíveis, bloqueadas e o percentual de conclusão.

O save local fica em Saved/QA/StoryCatalog/completed-v1.txt. O piloto usa os encontros de QA existentes e tem seu próprio progresso. A ligação das fases oficiais ao combate e ao progresso depende da adaptação dos contos e da definição dos encontros. O aceite em jogo da trilha de QA está pendente.