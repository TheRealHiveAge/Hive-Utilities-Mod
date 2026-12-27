---
sessionId: session-261212-202508-17as
---

# Requisitos

### Objetivo
Transformar o atual otimizador em **Hive's Mod Menu**, um mod Geode de qualidade de vida cujo menu abre/fecha com `Ctrl+Tab` e reúne personalização de ícones, perfis reutilizáveis e ferramentas para o editor.

### Escopo do MVP
- Oferecer um menu próprio com busca e favoritos para localizar e organizar suas opções.
- Permitir ajustar as cores suportadas independentemente por forma/modo de jogo, com prévia ao vivo; confirmar salva e cancelar restaura os valores anteriores.
- Incluir um customizador de ícone individual: selecionar um ícone específico entre os disponíveis e personalizar sua aparência suportada sem alterar os demais ícones; a prévia é reversível e respeita os limites do jogo/SDK.
- Salvar e aplicar presets de cores e loadouts completos contendo os IDs de ícones selecionados, configurações individuais suportadas e cores por forma.
- Usar `Ctrl+Tab` como atalho inicial para alternar o menu, com configuração para alterar ou desativar o atalho.
- Oferecer undo/redo próprio para alterações confirmadas nos valores de triggers do editor, ativado por padrão e controlado por uma opção nas configurações do Hive's Mod Menu.
- Retirar as funções antigas de análise/cópia LDM e supressão de screen shake; elas não fazem parte do novo produto.

### Referências e diferenciação
- A discussão comunitária [What quality of life features does Geometry Dash need?](https://gdforum.freeforums.net/thread/63777/quality-life-features-geometry-dash) cita salvar/carregar layouts de ícones, mais zoom-out e opções de grade no editor. O MVP incorpora layouts; grade e zoom ficam fora do escopo atual.
- [Chroma Icons](https://geode-sdk.org/mods/naxrin.chroma_icons) já oferece cores por modo e menu integrado; [Custom Gamemode Colors](https://geode-sdk.org/mods/rooot.custom-gamemode-colors) também permite overrides por modo; [QOLMod](https://geode-sdk.org/mods/thesillydoggo.qolmod) é um menu amplo de QoL. Portanto, não alegar exclusividade das cores nem do formato de menu: o foco é combinar customização individual de ícone, loadouts, prévia, busca/favoritos e undo configurável.
- O undo de triggers é uma extensão escolhida para o Hive; não será apresentado como pedido dessa discussão nem como recurso exclusivo sem pesquisa adicional.

# Design Técnico

### Implementação atual
`src/main.cpp` inicializa `RuntimeOptimizer`; `src/optimizer/` contém `LevelAnalyzer`, `EditorOptimizer` (que registra uma aba pelo Editor Tab API) e `RuntimeOptimizer` (hook de `PlayLayer` para screen shake). `mod.json` ainda apresenta o nome antigo e depende de `alphalaneous.editortab_api`. `CMakeLists.txt` compila recursivamente `src/*.cpp`, usa C++23 e configura Geode `6.1.0` para `gd.win`; novos componentes em `src/` não exigem alterar a descoberta de fontes. `tests/` não contém testes atualmente.

### Decisões
- Remover o otimizador antigo e a dependência do Editor Tab API; manter os hooks Geode `$modify` e os componentes Cocos usados pelo projeto.
- Usar `ModMenuLayer` como ponto de entrada das opções e `HotkeyController` para alterná-lo com `Ctrl+Tab` por padrão. Ignorar a combinação enquanto um campo de texto/modal captura entrada; permitir alterar/desativar o atalho nas configurações do mod.
- Confirmar no SDK `6.1.0` os canais de cor, APIs de seleção de ícones por forma e propriedades que possam ser personalizadas por ícone individual. A prévia mantém snapshot temporário; confirmar salva as preferências, e cancelar/fechar sem confirmar restaura o estado inicial.
- Separar a personalização de cores por forma do customizador de um ícone selecionado; alterações individuais não devem afetar outros ícones, salvo quando o jogo expuser somente uma configuração compartilhada — nesse caso, documentar essa limitação e não simular independência.
- Persistir presets de cor e loadouts nomeados com IDs de ícones, personalizações individuais efetivamente suportadas e cores por forma; não desbloquear itens nem gravar campos que não sejam expostos pelo jogo.
- Implementar undo/redo de triggers em uma pilha própria do Hive: capturar valores antes/depois de alterações confirmadas, oferecer ações próprias no editor e nunca interceptar `Ctrl+Z`/`Ctrl+Y` nativos. Uma opção nas configurações do Hive's Mod Menu, ativa por padrão, controla a captura; desativar limpa o histórico pendente, e sair do nível/editor descarta snapshots daquela sessão.
- Tratar escopo de hooks como dependente das APIs confirmadas: não prometer undo para popups ou campos que não possam ser capturados/restaurados com segurança.

### Componentes e fluxo
`ModMenuLayer` organiza busca, favoritos e configurações; `HotkeyController` abre/fecha o menu. `IconColorCustomizer` cuida das cores por forma, enquanto `SingleIconCustomizer` seleciona e personaliza um ícone por vez sem afetar os demais quando o jogo permitir. `IconLoadoutManager` serializa/aplica presets de cor e loadouts. `TriggerHistory` captura alterações confirmadas e fornece undo/redo separado, somente quando habilitado.

```mermaid
graph LR
A[Ctrl+Tab] --> B[HotkeyController]
B --> C[ModMenuLayer]
C --> D[Busca e favoritos]
C --> E[IconColorCustomizer]
E --> F[Prévia de cores]
C --> M[SingleIconCustomizer]
M --> N[Prévia individual]
C --> G[IconLoadoutManager]
G --> E
G --> M
H[Popup de trigger confirmado] --> I{Undo Hive ativo?}
I -->|Sim| J[TriggerHistory]
J --> K[Ações próprias Undo/Redo]
I -->|Não| L[Sem captura Hive]
```

### Estrutura de arquivos prevista
- Atualizar `src/main.cpp` para inicializar o menu e remover a inicialização do otimizador.
- Remover `src/optimizer/` e adicionar `src/menu/ModMenuLayer.hpp/.cpp`, `src/menu/HotkeyController.hpp/.cpp`, `src/icons/IconColorCustomizer.hpp/.cpp`, `src/icons/SingleIconCustomizer.hpp/.cpp`, `src/presets/IconLoadoutManager.hpp/.cpp` e `src/editor/TriggerHistory.hpp/.cpp`.
- Atualizar `mod.json`, `about.md` e `README.md`; retirar a dependência `alphalaneous.editortab_api`. Manter o ID atual até existir uma identidade de publicação definida.
- `CMakeLists.txt` pode continuar usando `GLOB_RECURSE`; só precisará de ajuste se os testes isolados exigirem um alvo próprio.
- Usar como referências locais as APIs em `GJGarageLayer.hpp` (`onSelect`, `updatePlayerColors`), `PlayerObject.hpp`, `EditorUI.hpp` (`undoLastAction`, `redoLastAction`), `LevelEditorLayer.hpp` e `UndoObject.hpp`. A escolha por histórico Hive é deliberadamente separada das pilhas nativas.

# Validação

### Cenários verificáveis
- Testar a lógica isolada de atalho, busca/favoritos, serialização de presets/loadouts, confirmação/cancelamento das prévias de cor e de ícone individual, e pilhas de undo/redo sem exigir uma sessão do jogo.
- Confirmar que formas mantêm cores independentes, que personalizar um ícone não altera outros quando suportado, e que um loadout restaura apenas IDs/campos suportados; entrada inválida ou ícone indisponível não corrompe preferências.
- Confirmar que `Ctrl+Tab` alterna o menu quando permitido, que o atalho configurado persiste e que campos de texto/modais não recebem um toggle acidental.
- Confirmar que undo/redo restaura e reaplica valores de triggers capturados, que o recurso desativado não captura alterações e que `Ctrl+Z`/`Ctrl+Y` nativos continuam sem interceptação pelo Hive.
- Compilar/empacotar para `gd.win` com Geode `6.1.0`; validar manifesto, dependências removidas, integridade do `.geode` e arquitetura Windows x64 da DLL.
- Tratar testes visuais dentro do Geometry Dash como validação posterior, pois o projeto não possui atualmente harness de integração com o jogo.

# Delivery Steps

### ! Step 1: Substituir o otimizador pelo shell do Hive's Mod Menu
O projeto deixa de carregar as funções LDM e abre o novo menu com `Ctrl+Tab`.
- Remover `src/optimizer/` e sua inicialização em `src/main.cpp`; remover a dependência do Editor Tab API em `mod.json`.
- Criar `ModMenuLayer` e `HotkeyController` em `src/menu/`, com `Ctrl+Tab` padrão, opção de alterar/desativar e proteção contra foco em campos de texto/modais.
- Atualizar nome e descrição em `mod.json`, `about.md` e a visão geral do `README.md`, sem inventar um ID de publicação.
- Validar abertura/fechamento, foco de entrada, ausência das opções antigas e build do mod.

### ✓ Step 2: Implementar cores por forma com prévia reversível
O jogador altera as cores suportadas por forma de ícone e pode confirmar ou cancelar vendo o resultado.
- Criar `IconColorCustomizer` em `src/icons/` e usar os bindings confirmados em `GJGarageLayer.hpp`/`PlayerObject.hpp` para aplicar e atualizar a prévia.
- Manter snapshot temporário da configuração; confirmar persiste e cancelar/fechar restaura os valores anteriores.
- Validar canais suportados, valores padrão, independência entre formas e a lógica de rollback com testes isolados.

### ✓ Step 3: Adicionar o customizador de ícone individual
O jogador escolhe um ícone específico e personaliza sua aparência suportada sem alterar outros ícones.
- Criar `SingleIconCustomizer` em `src/icons/`, usando os bindings confirmados em `GJGarageLayer.hpp` e `PlayerObject.hpp` para listar/selecionar ícones disponíveis e aplicar prévia individual quando a API permitir.
- Manter snapshot próprio da seleção e das propriedades personalizáveis; confirmar persiste e cancelar/fechar restaura o estado anterior.
- Não conceder ícones bloqueados nem alegar isolamento por ícone quando o jogo expuser apenas valores compartilhados; mostrar/documentar a limitação.
- Testar seleção de ícone disponível, independência de outros ícones, rollback da prévia e estados sem suporte.

### ✓ Step 4: Adicionar presets de cor e loadouts completos
O jogador salva e reaplica combinações nomeadas de cores, ícones e personalizações individuais suportadas.
- Criar `IconLoadoutManager` em `src/presets/` com presets de cor e loadouts contendo IDs de ícones por forma, configurações individuais suportadas e campos de cor.
- Salvar preferências usando armazenamento do mod; validar dados carregados antes de aplicá-los e não conceder ícones bloqueados.
- Testar salvar, selecionar, aplicar, substituir e rejeitar presets/loadouts inválidos sem perder os válidos.

### ✓ Step 5: Organizar as opções com busca e favoritos
O menu permite filtrar opções e manter favoritas entre sessões.
- Adicionar busca sobre opções registradas e controle para marcar/desmarcar favoritos em `ModMenuLayer`.
- Persistir favoritos no mod e preservar a busca/categoria atual ao atualizar a interface.
- Testar consulta sem resultados, correspondência parcial, favoritos persistidos e combinação de busca com favoritos.

### * Step 6: Implementar undo/redo Hive para valores de triggers
Alterações confirmadas de triggers têm histórico próprio, ativado por padrão e habilitável/desabilitável nas configurações do Hive's Mod Menu.
- Criar `TriggerHistory` em `src/editor/` e hooks apenas nos popups/campos cuja captura e restauração seja suportada pelo SDK `6.1.0`.
- Guardar estado anterior e posterior por alteração confirmada; oferecer ações próprias de undo/redo sem interceptar `Ctrl+Z`/`Ctrl+Y`.
- Adicionar nas configurações do Hive's Mod Menu a opção de ativar/desativar captura, ativa por padrão; limpar o histórico ao desativar ou sair do editor e ignorar snapshots inválidos.
- Testar edição, undo, redo, desativação, troca/saída de nível e independência do histórico nativo; concluir build/empacotamento Windows e alinhar a documentação às limitações verificadas.