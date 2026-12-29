# GladTranslate

![Status](https://img.shields.io/badge/status-planning%20%2F%20MVP-orange)
![License](https://img.shields.io/badge/license-GPLv3-blue)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey)

**Cross-platform desktop text translation application powered by local LLMs.**

GladTranslate runs a managed local `llama.cpp` server (or connects to any
OpenAI-compatible endpoint) through the shared `gladllm` module and translates
raw text, `.txt`, and `.md` documents completely offline. Your text never leaves
the machine unless you explicitly configure an external endpoint.

> Русская версия этого файла: [README.ru.md](README.ru.md). Core documentation
> is bilingual: English primary, `*.ru.md` mirror.

---

## Features (MVP)

- **Classic two-pane interface** — source text on the left, translation on the
  right, with language selectors in each pane's header and a quick swap button
  (`⇄`) whenever the direction is reversible.
- **Explicit translation trigger** — translation runs only when you press
  **Translate** (`Ctrl+Enter` / `Cmd+Enter`, turning into **Stop** while
  active), so pasting text never blocks CPU or GPU resources.
- **Plain text, Markdown, and image I/O** — open or drag-and-drop `.txt` and
  `.md` files into the left pane; for vision-capable models
  (`Index-Translate-2B/9B` or `External`), open, drag-and-drop, or paste a
  single PNG, JPEG, WebP, or BMP image for direct end-to-end translation
  (no intermediate OCR). Edit, copy, or save the translation to `.txt` or `.md`;
  switch either pane between `Text (MD)` and native `Preview` in text mode.
- **Chunked streaming output** — long `.txt` and `.md` files are split at
  paragraph and Markdown block boundaries (never breaking fenced code blocks)
  and translated sequentially with live token streaming (SSE).
- **Model-driven capabilities via JSON profiles** — each model profile declares
  its supported languages (and whether auto-detection is allowed), style/domain
  presets, glossary support, wire protocol (`/v1/chat/completions` or
  `/v1/completions`), prompt templates, and memory card. The main window
  adapts automatically to the active model.
- **Terminology glossaries** — manage named glossaries in
  **Settings → Glossaries** (edit, import/export TSV/CSV) and pick a glossary
  (or *No glossary*) in the main window when the active model supports it. Only
  terms appearing in the current chunk are injected into the prompt.
- **Managed local runtime** — downloads, verifies (SHA-256), installs, and
  supervises `llama.cpp` releases and Hugging Face GGUF models via `gladllm`,
  with a first-run setup wizard that picks the best model fitting hardware
  memory (`hy-mt3-7b` → `hy-mt3-1.8b`).
- **External endpoint mode & OS secret store** — connect to any OpenAI-compatible
  server; API keys and Hugging Face tokens stay in the macOS Keychain, Windows
  Credential Manager, or Linux Secret Service, never in `QSettings`.
- **Bilingual UI & themes** — System / English / Русский (Qt Linguist) and
  System / Light / Dark (`Theme.qml`).

## Starter Model Catalog

| Model ID | Source / Weights | Languages | Styles | Glossary | Vision | Protocol | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `hy-mt3-7b` *(default)* | `tencent/Hy-MT3-7B-GGUF` | 102 (auto source) | Yes | Yes | No | Chat | Balanced default (~5.1 GB Q4_K_M) |
| `hy-mt3-1.8b` *(fallback)* | `tencent/Hy-MT3-1.8B-GGUF` | 102 (auto source) | Yes | Yes | No | Chat | Lightweight / CPU-friendly (~1.3 GB Q4_K_M) |
| `yandex-8b-wmt26` | `gladskikh/Yandex-8B-WMT26-GGUF` *(from `yandex/Yandex-8B-WMT26`)* | EN → RU/BE/KK/HY | 4 domains | No | No | Completion | Published GGUF (`Q8_0` / `Q4_K_M`) |
| `plamo-3-translate-8b` | `pfnet/plamo-3-translate-8b-GGUF` | 53 (auto source) | JA plain/polite | Yes | No | Completion | PFML3 (`minBuild: b11960`) |
| `plamo-3-translate-2b` | `pfnet/plamo-3-translate-2b-GGUF` | 53 (auto source) | JA plain/polite | Yes | No | Completion | PFML3 (`minBuild: b11960`) |
| `plamo-3-translate-0.8b` | `pfnet/plamo-3-translate-0.8b-GGUF` | 53 (auto source) | JA plain/polite | Yes | No | Completion | Ultra-light PFML3 (`minBuild: b11960`) |
| `index-translate-9b` | `IndexTeam/Index-Translate-9B-GGUF` | Multilingual (auto source) | Yes | Yes | Yes (`mmproj`) | Chat | Qwen3.5 + vision (`minBuild: b8200`) |
| `index-translate-2b` | `IndexTeam/Index-Translate-2B-GGUF` | Multilingual (auto source) | Yes | Yes | Yes (`mmproj`) | Chat | Compact Qwen3.5 + vision (`minBuild: b8200`) |
| `external-universal` | External server | Broad (auto source) | Yes | Yes | Yes | Chat | Weights-less external profile |

Adding future models requires only a new JSON profile in
`resources/profiles/models/` (or `<AppDataLocation>/profiles/models/`).

## Tech Stack

| Area | Technologies |
| --- | --- |
| Core / UI | Qt 6.10 · C++20 · QML (`qt_add_qml_module`) |
| Markdown preview | Native Qt Quick `TextEdit.MarkdownText` (no `QtWebEngine`) |
| LLM runtime & HTTP | `llama.cpp` (`llama-server`) via `gladllm` submodule (`extern/gladllm`, `v0.3.1`) |
| Secrets | macOS Keychain · Windows Credential Manager · Linux Secret Service |
| Build system | CMake ≥ 3.21 (`Unix Makefiles` on macOS; `Ninja` + MSVC 2022 + vcpkg ZLIB on Windows) |

## Build & Test (Target Workflow)

```sh
git submodule update --init --recursive
cmake --preset dev                  # macOS (~/Qt/6.10.3/macos)
cmake --build --preset dev -j 8
ctest --test-dir build --output-on-failure
```

Full check (build + tests + `clang-format` + `qmllint`):

```sh
scripts/check.sh
```

## Documentation

| # | Document | EN | RU |
| --- | --- | --- | --- |
| 01 | Idea, goals, requirements | [01-overview.md](docs/01-overview.md) | [ru](docs/01-overview.ru.md) |
| 03 | Architecture, layers, abstractions | [03-architecture.md](docs/03-architecture.md) | [ru](docs/03-architecture.ru.md) |
| 05 | Roadmap and status | [05-roadmap.md](docs/05-roadmap.md) | [ru](docs/05-roadmap.ru.md) |
| 07 | Glossary and ADR log | [07-glossary.md](docs/07-glossary.md) | [ru](docs/07-glossary.ru.md) |
| — | Agent instructions | [AGENTS.md](AGENTS.md) | — |
| — | Design specification | [2026-12-25-gladtranslate-design.md](docs/superpowers/specs/2026-12-25-gladtranslate-design.md) | — |
