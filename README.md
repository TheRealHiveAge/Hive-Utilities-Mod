# Hive's Utilities

Mod Geode de qualidade de vida para Geometry Dash, com suporte a Windows e Android usando Geode `6.1.0`.

## Pré-requisitos

- Geode CLI (binário Linux x86_64): [releases oficiais](https://github.com/geode-sdk/cli/releases/latest)
- CMake 3.29 ou superior
- Clang, LLD, Ninja e Git
- Android NDK (somente para compilar a versão Android)
- Geometry Dash com Geode instalado para testar no jogo

## Instalação do SDK

Baixe o ZIP Linux x86_64 da [página oficial de releases da Geode CLI](https://github.com/geode-sdk/cli/releases/latest), extraia o executável `geode` para `$HOME/.local/bin` e garanta que essa pasta esteja no `PATH` (por exemplo, `export PATH="$HOME/.local/bin:$PATH"`). Instale as ferramentas C++ listadas acima, configure um perfil Geode e então execute:

```sh
geode config setup
geode sdk install
geode sdk update v6.1.0
geode sdk install-linux
geode sdk install-binaries --platform win --version 6.1.0
```

Confira o caminho do SDK definido por `geode sdk install`. Se não for `$HOME/Documents/Geode`, ajuste `GEODE_SDK` em `geode-env.sh`. Os caminhos de `SPLAT_DIR` e `CMAKE_TOOLCHAIN_FILE` também podem ser ajustados se o SDK Linux foi instalado em outro local.

## Compilar

No terminal, a partir da raiz do projeto:

```sh
source geode-env.sh
geode build --config RelWithDebInfo
```

O build gera dois pacotes na raiz: `hive-api.geode` e `hive-utilities.geode`. Instale ambos; `Hive's Utilities` declara `Hive API` como dependência obrigatória. Use `RelWithDebInfo` para evitar dependências das bibliotecas de runtime de depuração do Visual C++, que não fazem parte do Redistributable comum. Se o Windows ainda não carregar a DLL, instale ou atualize o Microsoft Visual C++ 2015–2022 Redistributable (x64), necessário para as bibliotecas de runtime normais. Para instalá-los automaticamente no Geometry Dash, configure um perfil com `geode config setup`; sem perfil, instale os pacotes manualmente pelo Geode.

## Android

Instale o Android NDK, defina `ANDROID_NDK_ROOT` para a pasta do NDK e instale os binários Geode para Android:

```sh
geode sdk install-binaries -p android64
geode build -p android64 --config RelWithDebInfo
```

O pacote será criado em `build-android64`. Copie o arquivo `.geode` para `Android/media/com.geode.launcher/game/geode/mods/` no dispositivo. Na tela inicial do jogo, toque em **HIVE** para abrir o painel sem precisar de teclado; no desktop, **Ctrl+Tab** continua disponível.

## Funcionalidades

- Toque em **HIVE** na tela inicial para abrir o painel em dispositivos móveis. No desktop, **Ctrl+Tab** abre ou fecha o painel; altere ou desative a combinação nas configurações do mod em **Menu hotkey**.
- O idioma padrão é inglês. Use o seletor **Language** na barra lateral para alternar entre inglês, português sem acentos e espanhol; a escolha é salva entre sessões.
- O menu usa navegação lateral por **Visão geral**, **Ícones**, **Editor** e **Favoritos**, com busca e lista rolável em um painel escuro compacto.
- **Mudar cor do ícone** altera somente o par forma/ID selecionado. Outros IDs e modos mantêm as cores do jogo; confirme para aplicar na garagem e durante a partida. A navegação procura IDs até `4096` e nunca desbloqueia itens.
- **Presets e loadouts** salvam combinações nomeadas. Um loadout inclui IDs selecionados, cores por forma e cores individuais suportadas; itens bloqueados ou indisponíveis são ignorados ao aplicar.
- A busca filtra títulos e descrições sem diferenciar maiúsculas/minúsculas e trata acentos comuns em português. **Fav** mantém uma opção nos favoritos entre sessões.
- **Local level organizer** busca níveis locais por nome, dificuldade e data; a busca aproximada agrupa títulos repetidos e exige confirmação antes de apagar.
- **Backup e restauração** exportam configurações, cores individuais e loadouts para um arquivo JSON na pasta de dados do mod; a restauração exige confirmação.
- Ajuste o tamanho do texto e dos controles e ative o alto contraste nas configurações do mod. **Diagnostics** mostra versões, estado da API, viewport e preferências de acessibilidade.

## API de componentes

`include/hive/api/MenuComponents.hpp` contém componentes reutilizáveis para criar painéis, rótulos, botões de navegação e linhas de ação com a paleta do Hive. `createModernLabel` usa tipografia sans-serif do sistema, enquanto `createLabel` mantém o rótulo bitmap do jogo para consumidores que precisam desse estilo. As posições dessas funções são relativas ao centro do elemento pai; a API converte para as coordenadas locais do Cocos2d. Esse header é distribuído pelo mod separado `Hive API` (`hive-api.geode`); `Hive's Utilities` depende dele e usa seus componentes no menu, servindo também como exemplo de integração.

```cpp
#include <hive/api/MenuComponents.hpp>

hive::api::createPanel(parent, {132.f, 300.f}, {-195.f, -15.f});
hive::api::createNavigationButton(parent, "ÍCONES", {-195.f, 20.f}, {116.f, 34.f}, true, [] {
    // Abrir a seção de ícones.
});
```

A personalização individual altera somente cores RGB primária/secundária; outros efeitos não expostos pelo jogo não são simulados. A aparência e o layout dos popups ainda precisam ser confirmados dentro do Geometry Dash.

## CLion

1. Abra esta pasta como projeto CMake.
2. Em **Settings → Build, Execution, Deployment → Toolchains**, use o toolchain Clang e carregue `geode-env.sh` como arquivo de ambiente.
3. Use o tipo de build `RelWithDebInfo` e o gerador Ninja; não distribua builds `Debug`.
4. Selecione o alvo `hive_packages` para gerar os dois mods; os artefatos serão copiados para a raiz do projeto.

Os manifestos declaram Geode `6.1.0`; mantenha o SDK nessa mesma versão ao compilar. O ID de `Hive API` é `hivedot.hive-api`, e o ID de `Hive's Utilities` permanece `local.geode-mods-workspace`; o desenvolvedor declarado é HiveDot.