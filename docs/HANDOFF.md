# GladTranslate — Crash-Recovery Handoff Document

Last updated: 2026-12-25  
Status: Initial documentation, approved design spec, and 11-task MVP plan complete. Starting Subagent-Driven Development (SDD) execution.

---

## 1. Repositories & Branch Conventions

| Repository | Absolute Path | Base | Working Branch / Tag |
| --- | --- | --- | --- |
| **GladTranslate** (primary) | `/Users/gladskikh/Documents/GitHub/GladTranslate` | `main` (docs commit) | `feat/mvp` |
| **GladLLM** (shared library) | `/Users/gladskikh/Documents/GitHub/GladLLM` | `v0.1.0` | `feat/v0.2.0-streaming-fallback` → tag `v0.2.0` |
| **GladOCR** (regression consumer) | `/Users/gladskikh/Documents/GitHub/GladOCR` | existing | Do not modify; run tests only (104 tests) |

Note on remote pushes: Do **not** merge to `main`, push `GladLLM v0.2.0`, or push `GladTranslate` branches to GitHub until explicitly confirmed by the repo owner. In Task 3, `extern/gladllm` `.gitmodules` URL should point to `https://github.com/gladskikhda/GladLLM` while checking out the local `v0.2.0` commit; pushing `GladLLM` + `v0.2.0` is required before fresh remote clones succeed.

---

## 2. Authoritative Documents

- Agent rules: [AGENTS.md](../AGENTS.md)
- Overview / README: [README.md](../README.md) · [README.ru.md](../README.ru.md)
- Architecture: [03-architecture.md](03-architecture.md) · [03-architecture.ru.md](03-architecture.ru.md)
- Roadmap: [05-roadmap.md](05-roadmap.md) · [05-roadmap.ru.md](05-roadmap.ru.md)
- Glossary & ADR log: [07-glossary.md](07-glossary.md) · [07-glossary.ru.md](07-glossary.ru.md)
- Approved design spec: [2026-12-25-gladtranslate-design.md](superpowers/specs/2026-12-25-gladtranslate-design.md)
- Approved MVP implementation plan: [2026-12-25-gladtranslate-mvp.md](superpowers/plans/2026-12-25-gladtranslate-mvp.md)

---

## 3. Settled Architectural Decisions (ADR 1–10)

1. **Approach 1 (Selected):** Mirror `GladOCR`'s strict layered CMake targets (`gladllm` → `gladtranslate_core` → `gladtranslate_config` → `gladtranslate_models` → `gladtranslate_runtime` → `gladtranslate_app` → `gladtranslate`). `gladllm` is linked via git submodule `extern/gladllm` and stays free of `Qt6::Qml`/`Qt6::Quick` and host headers.
2. **Native Markdown preview:** Both panes use Qt Quick `TextEdit.MarkdownText` — **no `QtWebEngine`, KaTeX, or Pandoc**.
3. **`GladLLM v0.2.0` SSE streaming:** Add backward-compatible `LlamaClient::postJsonStream(...)` with per-chunk idle timeout reset, `[DONE]` handling, non-SSE JSON error fallback, abort, and `RequestJournal` tracing. Leave `postJson(...)` untouched.
4. **`GladLLM v0.2.0` ranked fallback:** Add optional `ModelTaskBinding::defaultRank`, `KnownModels::defaultIdsForTask()`, and `vramBytes`-aware selection in `ModelInstaller::defaultTaskChoices()`. Existing `isDefault = true` behaves as `defaultRank = 1` so `GladOCR` is unaffected.
5. **Explicit translation trigger:** Translation starts strictly via the **Translate** button (`Ctrl+Enter` / `Cmd+Enter`) and cancels via **Stop** preserving partial output. Never auto-translate on typing/paste.
6. **Data-driven JSON model profiles:** Languages/pairs, auto-detect support, styles, glossary templates, wire protocol (`chat` vs `completion`), prompts, launch/request params, and memory cards live in `resources/profiles/models/<id>.json` (+ `<AppDataLocation>/profiles/models/*.json`).
7. **Variant A UI layout:** Source/target language dropdowns live in left/right pane headers (`Theme.panelMenuHeight: 36`) with conditional swap (`⇄`). Top toolbar holds File, active model, dynamic Style, dynamic Glossary, Translate/Stop, and Settings.
8. **Per-chunk glossary filtering:** Glossaries stored as JSON in `<AppDataLocation>/glossaries/`. Only terms matching the current source chunk are injected (word-boundary for Latin/Cyrillic, substring for CJK).
9. **Starter catalog & `Yandex-8B-WMT26` handoff:**
   - `hy-mt3-7b` (`tencent/Hy-MT3-7B-GGUF`, `default: true`, `defaultRank: 1`)
   - `hy-mt3-1.8b` (`tencent/Hy-MT3-1.8B-GGUF`, `defaultRank: 2`)
   - `external-universal` (`externalOnly: true`)
   - `yandex-8b-wmt26`: `CompletionTranslationModel`, `pairs`-mode languages, 4 domain styles, `scripts/convert-hf-gguf.py`, docs, and `docs/profiles/yandex-8b-wmt26.template.json` ship and are tested in MVP. Active `resources/profiles/models/yandex-8b-wmt26.json` is gated on owner converting & uploading `gladskikh/Yandex-8B-WMT26-GGUF` (permitted under `YandexGPT-5-Lite-8B License` with license text + copyright notice).
10. **Post-MVP (Stage 5):** Direct image translation (`mmproj`, zero intermediate OCR), models >8B, final icon artwork, installers/CI.

---

## 4. SDD Execution State & Crash-Recovery Procedure

### How to Recover After a Crash / Restart
1. Check `git status` and `git log --oneline -n 15` in both `/Users/gladskikh/Documents/GitHub/GladLLM` and `/Users/gladskikh/Documents/GitHub/GladTranslate`.
2. Locate the SDD ledger inside `/Users/gladskikh/Documents/GitHub/GladTranslate/.superpowers/sdd/*/progress.md` (git-ignored scratch directory created by `subagent-driven-development/scripts/sdd-workspace`).
3. Read `/Users/gladskikh/.agents/skills/subagent-driven-development/references/resuming.md`.
4. Trust the ledger and `git log` over memory. Do **not** re-run completed tasks whose commits already exist and passed review.

### Task Checklist (Tasks 1–11)

| # | Task | Status | Repo | Branch / Commits | Notes |
| --- | --- | --- | --- | --- | --- |
| 1 | `GladLLM`: SSE streaming (`LlamaClient::postJsonStream`) + `mock_llama_server` SSE | Pending | `GladLLM` | `feat/v0.2.0-streaming-fallback` | |
| 2 | `GladLLM`: `defaultRank`, `defaultIdsForTask()`, `vramBytes` fallback, tag `v0.2.0` | Pending | `GladLLM` | `feat/v0.2.0-streaming-fallback` | Verify `GladOCR` regression |
| 3 | `GladTranslate`: CMake skeleton, `extern/gladllm` (`v0.2.0`), tooling, smoke test | Pending | `GladTranslate` | `feat/mvp` | |
| 4 | `gladtranslate_core`: `ModelProfiles`, `LanguageCatalog`, `Glossary`, `TextChunker` | Pending | `GladTranslate` | `feat/mvp` | |
| 5 | `gladtranslate_config`: `SettingsStore`, `SecretStore`, `RequestProfileStore`, `GlossaryStore` | Pending | `GladTranslate` | `feat/mvp` | `TestSettingsIsolation` first member |
| 6 | `gladtranslate_models`: `ChatTranslationModel`, `CompletionTranslationModel` | Pending | `GladTranslate` | `feat/mvp` | `<think>` tag stripping |
| 7 | `gladtranslate_runtime`: `RuntimeHost`, `ModelDescriptors`, `SelfTestController`, `RuntimeLog` | Pending | `GladTranslate` | `feat/mvp` | Single task `"translate"` |
| 8 | `gladtranslate_app`: `TranslationController`, `AppController`, `UiController`, `I18n` | Pending | `GladTranslate` | `feat/mvp` | |
| 9 | Two-pane MainWindow UI (Variant A), `Theme.qml`, `Common/*`, `main.cpp` | Pending | `GladTranslate` | `feat/mvp` | Native `TextEdit.MarkdownText` |
| 10 | `SettingsWindow`, `GlossariesSection`, `SetupWizard`, EN/RU i18n | Pending | `GladTranslate` | `feat/mvp` | |
| 11 | Pin `Hy-MT3` profiles, `convert-hf-gguf.py`, `Yandex-8B-WMT26` manual & template | Pending | `GladTranslate` | `feat/mvp` | HF API fetch may need network |

---

## 5. Verification Commands

- **GladLLM:**
  ```sh
  /Users/gladskikh/Documents/GitHub/GladLLM/scripts/check.sh
  ```
- **GladOCR regression check:**
  ```sh
  cmake --build /Users/gladskikh/Documents/GitHub/GladOCR/build -j 8 && \
    ctest --test-dir /Users/gladskikh/Documents/GitHub/GladOCR/build --output-on-failure
  ```
- **GladTranslate:**
  ```sh
  cd /Users/gladskikh/Documents/GitHub/GladTranslate && scripts/check.sh
  ```
  (macOS strictly uses `Unix Makefiles` and `CMAKE_PREFIX_PATH=~/Qt/6.10.3/macos` — no Ninja or vcpkg.)
