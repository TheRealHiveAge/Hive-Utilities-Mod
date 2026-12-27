---
sessionId: session-261214-151212-o5gs
---

# Requirements

### Objetivo
Exibir a quantidade de atividades sociais pendentes num badge vermelho oval sobre o botão de perfil e mostrar avisos temporários dentro do Geometry Dash.

### Comportamento
- Contar notificações nativas, mensagens privadas/de grupo, convites e solicitações sociais não lidas, sem contar duas vezes o mesmo evento.
- Na entrada do jogo, exibir um único aviso agregado quando houver itens pendentes; avisos recebidos durante a sessão aparecem individualmente.
- Mostrar no aviso o tipo de evento, remetente e um trecho da mensagem quando disponível.
- Posicionar os avisos no alto à direita por padrão, com opção para o usuário escolher o lado esquerdo.
- Usar `/home/note-07/tin.wav` como som inicial; permitir selecionar outro WAV nas configurações e ajustar o volume.
- Esconder o badge quando não houver pendências e manter a contagem sincronizada com os avisos.

### Fora de escopo
Não alterar as notificações nativas nem marcar mensagens como lidas apenas por mostrar o badge ou o aviso.

# Technical Design

### Implementação atual
- `src/main.cpp` inicializa controladores no carregamento do mod; `src/menu/MobileMenuButton.cpp` já modifica `MenuLayer::init()` para adicionar o botão HIVE.
- O binding Geode configurado em `build-win/CMakeCache.txt` aponta para Geometry Dash `2.209.1`. `MenuLayer` expõe `m_profileButton`; `GameLevelManager` expõe `getNotifications` e callbacks para resultados, e `GJNotification` contém título, corpo e remetente. Mensagens e convites têm fluxos próprios.
- `hive-utilities/mod.json` já declara configurações Geode persistentes; `src/Localization.hpp` fornece traduções para inglês, português sem acentos e espanhol. `hive-utilities/CMakeLists.txt` inclui automaticamente fontes novas sob `src/`.

### Decisões
- Um `NotificationMonitor` central fará uma consulta inicial e verificações periódicas moderadas pelas APIs nativas disponíveis, normalizando e deduplicando eventos antes de atualizar a interface. Isso mantém o contador e os avisos consistentes, à custa de consultas adicionais.
- A consulta inicial produz um aviso agregado; eventos detectados depois dela geram avisos individuais. Mostrar a notificação não a marca como lida.
- O aviso será uma camada temporária sobre a cena, não um popup modal, para permitir continuar usando o jogo.
- As preferências usarão configurações Geode: escolha de lado, seletor de arquivo filtrado para `.wav` e volume com controle deslizante. `tin.wav` será incluído como recurso padrão e o som será reproduzido via `FMODAudioEngine`.

### Fluxo
```mermaid
graph TD
 A[Inicio e verificacoes] --> B[NotificationMonitor]
 B --> C[Eventos normalizados]
 C --> D[Badge MenuLayer]
 C --> E[Aviso temporario]
 E --> F[FMODAudioEngine]
 G[Configuracoes Geode] --> D
 G --> E
 G --> F
```

### Arquivos
- Novos: `src/notifications/NotificationMonitor.hpp`, `src/notifications/NotificationMonitor.cpp`, `src/notifications/ProfileNotificationBadge.cpp`, `src/notifications/NotificationToast.hpp`, `src/notifications/NotificationToast.cpp` e `src/assets/tin.wav`.
- Atualizados: `src/main.cpp` para iniciar o monitor; `hive-utilities/mod.json` para as opções; `src/Localization.hpp` para os textos do badge/avisos e estados.
- Testes: adicionar testes isolados para agregação, deduplicação e resumo inicial em `tests/`.

### Riscos e mitigação
- As fontes sociais retornam dados por callbacks diferentes; centralizar a normalização e deduplicar por identificadores nativos evita contagens duplicadas.
- Consultas podem falhar offline ou sem conta conectada; nesse caso, não mostrar erros como notificações e preservar o último estado válido da sessão.
- Validar carregamento do WAV selecionado e usar o recurso `tin.wav` como fallback se o caminho escolhido não puder ser reproduzido.

# Testing

### Validação automatizável
- Testes unitários da normalização e deduplicação entre fontes, da contagem agregada e da regra de um único resumo na inicialização.
- Verificar que o badge fica oculto com zero itens e recebe a contagem atualizada após uma nova resposta do monitor.
- Validar as configurações do manifesto: opção de lado, filtro `.wav` e faixa de volume; confirmar o recurso padrão no pacote.
- Compilar e validar os pacotes Windows e Android, garantindo que as fontes novas e o asset de áudio sejam empacotados.

A aparência e o som dentro do jogo exigem uma verificação manual no Geometry Dash.

# Delivery Steps

### ✓ Step 1: Implementar o monitor social central
O mod consolida notificações e atividades sociais em um estado deduplicado compartilhado.
- Criar `src/notifications/NotificationMonitor.hpp` e `.cpp` para consultar fontes nativas disponíveis de notificações, mensagens, convites e solicitações.
- Iniciar uma consulta ao entrar no jogo e verificações periódicas moderadas enquanto a sessão estiver ativa.
- Normalizar eventos, deduplicar por IDs nativos e separar o resumo inicial dos eventos novos.
- Adicionar testes unitários para deduplicação, agregação e transição entre estado inicial e novos eventos.

### ✓ Step 2: Adicionar badge ao botão de perfil
O botão de perfil exibe a quantidade social pendente atualizada pelo monitor.
- Criar `src/notifications/ProfileNotificationBadge.cpp` com um hook de `MenuLayer` que use `m_profileButton` existente.
- Desenhar um fundo vermelho oval e um rótulo numérico sobre o botão, ocultando ambos quando a contagem for zero.
- Atualizar o badge ao receber mudanças do `NotificationMonitor`, sem alterar o fluxo nativo de perfil.

### ✓ Step 3: Exibir avisos temporários e som
Novos eventos geram avisos detalhados no canto escolhido, e notificações pendentes na entrada geram um único resumo.
- Criar `src/notifications/NotificationToast.hpp` e `.cpp` para uma camada não modal no topo da tela, com suporte a alinhamento esquerdo/direito.
- Mostrar tipo, remetente e trecho disponível; apresentar um aviso agregado na primeira consulta da sessão e avisos individuais para eventos posteriores.
- Empacotar o `tin.wav` fornecido como som padrão e reproduzir o áudio com `FMODAudioEngine` usando o volume escolhido.

### ✓ Step 4: Adicionar preferências e validar plataformas
As opções de posição, arquivo de som e volume ficam disponíveis nas configurações, e os dois pacotes suportados compilam.
- Atualizar `hive-utilities/mod.json` com posição padrão à direita, seletor de arquivo `.wav` e controle deslizante de volume.
- Integrar o asset de áudio e os textos necessários em `src/Localization.hpp`.
- Validar manifesto, asset, testes do monitor e compilação/empacotamento para Windows e Android.