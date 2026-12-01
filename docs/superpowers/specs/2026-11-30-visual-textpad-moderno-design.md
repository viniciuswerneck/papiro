# Papiro — Visual "TextPad moderno"

Data: 2026-11-30 · Status: aguardando aprovação

## Intenção

O Papiro é um TextPad para Linux. Funciona bem, mas o autor acha a aparência
"rústica". O objetivo desta etapa é deixar o visual atual e coerente, no
espírito do VS Code e do Sublime, sem perder a cara de editor clássico com
barra de ferramentas (TextPad/Notepad++).

Referência visual aprovada: opção **C, "Híbrido TextPad moderno"**
(`.superpowers/brainstorm/*/content/estilo-visual.html`).

## Problemas observados (print do autor, tema escuro, Ubuntu/GNOME Wayland)

1. Topo pesado: barra de título do sistema, menu, barra de ferramentas e abas
   formam 4 faixas, com cerca de 190 px antes da primeira linha de texto.
2. Ícones de estilos misturados: vêm de `QIcon::fromTheme` (tema do sistema),
   então cada um sai de um pacote diferente.
3. Macros aparecem como botões de texto ("Iniciar Gravação", "Parar Gravação",
   "Reproduzir Macro") e ocupam metade da barra (`ToolButtonTextBesideIcon`).
4. Há uma moldura cinza em volta do editor (`QPlainTextEdit` no `fluent.qss`
   tem borda e hover/focus de borda).
5. A barra de status tem blocos desiguais, segmentos vazios (seleção vazia
   com stretch, LSP vazio) e texto encostado nas bordas.
6. A aba ativa só tem um sublinhado azul e se destaca pouco.

## Objetivos

- Topo com 3 faixas compactas: **título + menu numa linha só** (cerca de
  32 px), **barra de ferramentas fina** (cerca de 32 px) e **abas** (cerca
  de 34 px).
- Um único conjunto de ícones de linha, embutido no app, colorido pelo tema
  (claro/escuro).
- Macros na barra como ícones: ● gravar (vermelho quando gravando), ■ parar,
  ▶ reproduzir, com tooltip e atalho.
- Editor sem moldura, encostado nas bordas da área de abas.
- Abas no estilo VS Code: a aba ativa tem o fundo do editor e uma linha de
  destaque no topo; as inativas ficam no fundo da faixa; o ✕ aparece na aba
  ativa e no hover; um ● indica arquivo modificado no lugar do ✕.
- Barra de status no estilo VS Code, discreta: à esquerda o ramo Git (se
  houver) e a seleção; à direita Ln/Col, indentação, encoding, EOL e sintaxe
  (sintaxe na cor de destaque). Segmentos vazios ficam escondidos, com padding
  consistente.
- Tudo funcionando nos temas **escuro e claro**, com as mesmas regras.
- Painéis laterais (Explorador, Clips, Busca, Saída) com cabeçalho e bordas
  no mesmo estilo, sem caixas dentro de caixas.

## Fora do escopo (não-objetivos)

- Funcionalidades novas (minimapa, paleta de comandos, multi-cursor, etc.):
  serão uma etapa separada.
- Reescrever a interface (QML) ou pintar widgets à mão (`QProxyStyle`), a
  não ser num ponto pequeno que o `.qss` não alcance.
- Barra lateral de atividades (opção A) e minimapa (opção B).
- Mudar cores de sintaxe.

## O que tornaria isso um fracasso

- Perder comportamento de janela no Linux: arrastar, redimensionar pelas
  bordas, maximizar com duplo clique, encaixar nas laterais (snap) e
  aparecer certo no Alt+Tab.
- Quebrar atalhos, menus ou testes existentes.
- Ficar bonito só no escuro e quebrado no claro, ou vice-versa.
- Regressão no Windows (Mica / barra de título própria que já funciona).

## Restrições

- C++17 / Qt 6.8, Linux (GNOME Wayland é o uso principal) e Windows.
- O tema é dirigido por `resources/themes/fluent.json` (tokens) e
  `resources/themes/fluent.qss`, aplicados por `src/ui/Theme.cpp`.
- Textos visíveis passam por `tr()` e entram nas traduções PT/EN/ES.
- Testes Qt Test em `tests/` (offscreen) precisam continuar passando.

## Abordagens consideradas

1. **Evoluir o que existe** (`FluentTitleBar`, tokens + `.qss`, ícones SVG
   embutidos, C++ só onde necessário). **Escolhida pelo autor.** Menor risco,
   aproveita a base e mantém os testes.
2. `QProxyStyle` com pintura em C++: controle total, mas muito mais código e
   duplica o `.qss`.
3. Reescrever em QML: visual moderno, mas é refazer o app. Desproporcional.

## Design

### 1. Barra de título + menu numa linha (só Linux)

**Decisão do autor:** só o Linux muda. No Windows, o caminho atual do
`FluentTitleBar` (Mica, `nativeEvent`, `WM_NCHITTEST`, layout e altura de
40 px) fica intocado; o Windows recebe apenas o que é compartilhado (tokens,
`.qss`, ícones, abas, barra de status). A preferência "Usar barra de título do
sistema" existe só no Linux. Se for preciso mudar código compartilhado do
`FluentTitleBar`, isolar com `#ifdef` para que o comportamento no Windows não
mude.

Hoje o `FluentTitleBar` só é usado no Windows; no Linux ele é destruído e a
janela usa a decoração do sistema (`MainWindow::setupFluentTitleBar`). Ele já
tem `setMenuBar` e põe ícone, título, menu e botões num `QHBoxLayout`.

- Usar o `FluentTitleBar` no Linux, com janela sem moldura
  (`Qt::FramelessWindowHint`).
- Layout de uma linha: ícone · menu · título centralizado (elidido,
  esmaecido) · botões –, ▢, ✕. Altura em torno de 32 px.
- No Linux, arrastar usa `QWindow::startSystemMove()` (funciona no Wayland),
  redimensionar usa `QWindow::startSystemResize()` numa margem invisível de
  cerca de 6 px nas bordas, e o duplo clique maximiza. Os cliques no menu não
  iniciam arrasto.
- **Minha decisão:** preferência "Usar barra de título do sistema" em
  Preferências → Aparência (desligada por padrão; aplica ao reiniciar). Ela
  volta ao layout atual, com o menu numa linha própria, como saída para quem
  tiver problema com o gerenciador de janelas. O VS Code faz o mesmo.
- O botão ✕ fica vermelho no hover; os outros, com fundo sutil. A janela
  inativa esmaece o título.

### 2. Ícones próprios

- **Minha decisão:** usar o conjunto **Lucide** (licença ISC), em SVG,
  incluído em `resources/icons/ui/` via `.qrc`, com o aviso de licença em
  `resources/icons/ui/LICENSE`. Traço de 1,5 a 2 px e um único tamanho de
  desenho.
- Um ajudante (por exemplo `Theme::icon(name)`) carrega o SVG, troca
  `currentColor` pela cor de texto secundário do tema e gera estados normal,
  desabilitado e ativo. Os ícones são recriados ao trocar o tema.
- Ele substitui `themedIcon(...)` / `QIcon::fromTheme` na barra de
  ferramentas e nos menus que têm ícone. Os ícones do sistema deixam de ser
  usados.

### 3. Barra de ferramentas

- `Qt::ToolButtonIconOnly`, ícones de 16 px, botões de cerca de 28 px,
  altura total de cerca de 32 px, separadores finos.
- Ordem: Novo, Abrir, Salvar | Desfazer, Refazer | Localizar, Substituir |
  Gravar macro, Parar, Reproduzir.
- Gravar macro mostra o ícone em vermelho enquanto grava. Parar fica
  desabilitado fora da gravação.
- Todos os botões têm tooltip com nome e atalho ("Salvar (Ctrl+S)").

### 4. Abas

- Sem moldura em volta do painel (`QTabWidget::pane` sem borda; documentMode
  ou equivalente).
- A aba ativa usa o fundo do editor, o texto principal e uma linha de 1 a
  2 px de destaque no topo. As inativas usam o fundo da faixa, texto
  secundário e uma divisória fina.
- Altura de cerca de 34 px e padding horizontal de 12 a 14 px.
- O ✕ aparece na aba ativa e no hover; em aba modificada, o ● fica no lugar
  do ✕ e vira ✕ no hover.
- O asterisco de "modificado" sai do nome da aba (ele continua no título da
  janela).

### 5. Editor

- Tirar borda, hover e focus de borda do `QPlainTextEdit` editor (manter
  borda só nos campos de texto de diálogos, se houver outros
  `QPlainTextEdit`).
- O gutter (números de linha) usa o mesmo fundo do editor e números em tom
  secundário, com o número da linha atual em tom principal.

### 6. Barra de status

- Altura de cerca de 24 px, fundo igual ao da faixa do topo e divisória fina
  em cima.
- Esquerda: ramo Git (se o arquivo estiver num repositório) e seleção
  ("12 selecionados") só quando houver seleção.
- Direita: `Ln 4, Col 12` · `UTF-8` · `LF` · sintaxe (na cor de destaque) ·
  status do LSP (só quando ativo).
- Segmentos vazios ficam escondidos; padding de 8 a 10 px por item; sem caixas
  nem bordas por item.
- **Minha decisão:** encoding e EOL viram botões planos que abrem os menus que
  já existem (`m_encodingMenu`, `m_eolMenu`), como no VS Code. A sintaxe fica
  como rótulo simples: hoje não existe troca manual de sintaxe, e criá-la é
  funcionalidade nova (fica para a etapa de funcionalidades).
- **Minha decisão:** sem item de indentação. O app não tem configuração de
  largura de tab nem tabs/espaços; mostrar isso seria funcionalidade nova.

### 7. Painéis laterais

- Cabeçalho do dock em caixa alta pequena, sem borda dupla, com fundo da
  faixa. As listas e árvores ficam sem moldura própria.
- Campos de busca e filtros mais baixos (cerca de 28 px), com o estilo dos
  tokens.

### 8. Tokens

- Ajustar `fluent.json` (escuro e claro) com as camadas: fundo da faixa
  (título/barra/abas inativas/status), fundo do editor, divisória, texto
  principal/secundário e destaque. O escuro segue os tons do mockup C
  (#181818 / #1e1e1e / #2b2b2b / #3794ff).
- Tirar do `.qss` cores fixas que deveriam vir dos tokens.
- **Atenção (achado da revisão):** hoje os tokens não dirigem nada.
  `Theme::loadFluentTokens()` lê o JSON, mas ninguém usa o resultado; o
  `fluent.qss` tem cores fixas, e as cores do editor e do gutter estão fixas em
  C++ (`Theme::colors()`). Fazer os tokens valerem de verdade exige construir a
  substituição (por exemplo, marcadores `@token` no `.qss` trocados em
  `Theme::apply`) e fazer `Theme::colors()` ler os mesmos tokens. Isso faz
  parte deste trabalho e é a primeira etapa, porque todo o resto depende dela.

## Verificação

- Prints antes/depois nos temas escuro e claro, com 1 arquivo e com vários
  arquivos abertos, e com um dock aberto.
- Teste manual no GNOME Wayland: arrastar, redimensionar pelas 4 bordas e
  cantos, maximizar com duplo clique, snap lateral, minimizar, Alt+Tab, e a
  preferência "barra de título do sistema".
- `ctest` passando; testes existentes ajustados se dependerem de
  texto/estilo da barra.

## O que fica a critério de quem implementar

- Valores exatos de cor, padding e altura dentro das faixas acima.
- A escolha de cada ícone Lucide para cada ação.
- Como organizar o ajudante de ícones (em `Theme` ou numa classe própria).
- A ordem dos commits.
