# GladTranslate — Context for AI Agents

> Read this file first. It describes the project, its rules, and where details live.

## What it is

**GladTranslate** is a cross-platform desktop application for offline text
translation powered by local LLMs. It runs a managed local `llama.cpp` server
(or connects to an OpenAI-compatible endpoint) via the shared `gladllm` module
and translates raw text, `.txt`, and `.md` files through a classic two-pane
interface (source on the left, translation on the right).

## Stack (short)

- **Application:** Qt 6.10 + C++20 + QML (`qt_add_qml_module`), built with CMake.
- **Markdown preview:** native Qt Quick `TextEdit.MarkdownText` — **do not add
  `QtWebEngine`**, KaTeX, or Pandoc.
- **LLM runtime & HTTP:** shared `gladllm` static library in `extern/gladllm/`
  (git submodule pointing to `https://github.com/gladskikhda/GladLLM`, pinned to
  `v0.3.0`).
- **Shared UI & design system:** shared `GladUI` static QML/C++ module in
  `extern/gladui/` (git submodule pointing to
  `https://github.com/gladskikhda/GladUI`, pinned to `v0.1.0`): `Theme.qml`,
  `Glad*` and common controls, 44 Lucide UI SVG icons, Russian translations,
  `VisualDefaults`, and `WindowPlacement`.
- **Secrets:** OS secret store (`src/config/SecretStore.*`: macOS Keychain,
  Windows Credential Manager, Linux Secret Service).

## Documentation map

Core documentation is bilingual: English primary, `*.ru.md` mirror.

| File | Content |
| --- | --- |
| `README.md` / `README.ru.md` | Project overview, starter models, build steps |
| `docs/01-overview.md` / `.ru.md` | Idea, goals, non-goals, requirements |
| `docs/03-architecture.md` / `.ru.md` | CMake layers, key abstractions, data flow |
| `docs/05-roadmap.md` / `.ru.md` | Development stages and status |
| `docs/07-glossary.md` / `.ru.md` | Glossary and ADR log — **record all architectural decisions here** |
| `docs/superpowers/specs/2026-12-25-gladtranslate-design.md` | Approved MVP design specification |
| `docs/superpowers/plans/2026-12-25-gladtranslate-mvp.md` | Detailed MVP implementation plan |

## Rules for the agent

1. **Do not change the base stack (Qt 6 / C++20 / QML / CMake)** without an
   explicit request. Never introduce `QtWebEngine`.
2. **Follow the strict layered CMake architecture** (`docs/03-architecture.md`):
   `gladllm` → `gladtranslate_core` → `gladtranslate_config` →
   `gladtranslate_models` → `gladtranslate_runtime` → `gladtranslate_app` →
   `gladtranslate`. The QML UI never accesses network, processes, or files
   directly.
3. **`GladLLM` compatibility is mandatory.** `GladOCR` also depends on
   `GladLLM`. Any change to `GladLLM` must be backward-compatible, keep
   `gladllm` free of `Qt6::Qml`/`Qt6::Quick` and host headers, land in `GladLLM`
   first with unit tests + a new version tag, and keep both `GladLLM`'s and
   `GladOCR`'s test suites green. Never copy or fork `gladllm` sources into
   `GladTranslate`.
4. **Model capabilities belong in JSON profiles**, never hardcoded in C++ or
   QML. Supported languages, auto-detect, style presets, glossary support, wire
   protocol (`chat` vs `completion`), prompts, launch/request parameters, and
   VRAM memory cards live in `resources/profiles/models/<id>.json` (and optional
   user profiles under `<AppDataLocation>/profiles/models/*.json`).
5. **Translation starts only on explicit user action** (the Translate button or
   `Ctrl/Cmd+Enter`). Never trigger LLM inference automatically on paste or text
   edits.
6. **UI design code and `GladUI` invariants:**
   - **No magic numbers in the UI.** All UI values (font sizes, spacings,
     paddings, heights, radii, icon sizes, etc.) must come from `Theme.qml`
     tokens (`GladUI`).
   - **Adding new values to `Theme.qml` requires explicit user approval.**
   - **Check `GladUI` before creating a new control.** When a new control is
     needed, evaluate and agree with the user whether it should live in
     `GladUI`.
   - **Strict adherence to the `GladUI` design code.** Any new color requires
     explicit user approval.
7. **Comments only when strictly necessary** — explain *why* (invariants,
   workarounds, ADR refs), never narrate *what* the code does, and never leave
   commented-out code or section banners.
8. **Secrets never go into `QSettings`.** API keys and Hugging Face tokens live
   only in `SecretStore` and travel to `gladllm` via `SecretProvider` with
   explicit `Status` (`Ok`, `NotFound`, `Refused`, `Unavailable`, `Failed`).
   Never log or display stored keys.
9. **Test settings isolation:** any test constructing `SettingsStore` must
   declare `TestSettingsIsolation m_settingsIsolation;` as its **first** member
   so tests never overwrite the user's real `QSettings`. All unit tests run
   headless with `TIMEOUT` and without real network (`mock_llama_server`).
10. **Keep ADRs current:** update `docs/07-glossary.md` (and `.ru.md`) whenever
    an architectural decision changes.

## Build & test (target paths)

- **macOS:** `Unix Makefiles`, Qt at `~/Qt/6.10.3/macos` (`cmake --preset dev`;
  do not use Ninja or vcpkg on macOS).
- **Windows:** MSVC 2022 64-bit, `Ninja` (`cmake --preset dev-win`), Qt at
  `C:/Qt/6.10.3/msvc2022_64`, ZLIB from vcpkg (`vcpkg.json`). Put
  `C:\Qt\6.10.3\msvc2022_64\bin` on `PATH` before running `ctest`.
- **Single verification script:** `scripts/check.sh` (configure if needed →
  build → `ctest` → `clang-format` → `qmllint`).
- **Placeholder icon:** keep the placeholder app icon until final artwork is
  provided.
