# GladTranslate — Crash-Recovery Handoff Document

Last updated: 2026-12-26  
Status: MVP implementation complete (Tasks 1–11 + final whole-branch review & fix wave clean). Ready for owner review, live smoke test, branch merge, and remote push.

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
| 1 | `GladLLM`: SSE streaming (`LlamaClient::postJsonStream`) + `mock_llama_server` SSE | Done (review clean) | `GladLLM` | `feat/v0.2.0-streaming-fallback` (`0966df1`) | 32/32 GladLLM tests pass |
| 2 | `GladLLM`: `defaultRank`, `defaultIdsForTask()`, `vramBytes` fallback, tag `v0.2.0` | Done (review clean) | `GladLLM` | `feat/v0.2.0-streaming-fallback` (`8d42ec5`, tag `v0.2.0`) | GladLLM 32/32; GladOCR 103/104 (unrelated QtWebEngine `test_editor_page` SIGTRAP), restored clean to `v0.1.0` |
| 3 | `GladTranslate`: CMake skeleton, `extern/gladllm` (`v0.2.0`), tooling, smoke test | Done (review clean) | `GladTranslate` | `feat/mvp` (`1589bc9`) | 33/33 passed via `scripts/check.sh` |
| 4 | `gladtranslate_core`: `ModelProfiles`, `LanguageCatalog`, `Glossary`, `TextChunker` | Done (review clean) | `GladTranslate` | `feat/mvp` (`bf92526`) | 36/36 passed via `scripts/check.sh` |
| 5 | `gladtranslate_config`: `SettingsStore`, `SecretStore`, `RequestProfileStore`, `GlossaryStore` | Done (review clean, 1 fix round) | `GladTranslate` | `feat/mvp` (`5bcb62c`) | 38/38 passed; macOS Keychain cold read-back verified |
| 6 | `gladtranslate_models`: `ChatTranslationModel`, `CompletionTranslationModel` | Done (review clean) | `GladTranslate` | `feat/mvp` (`6b3a56f`) | 39/39 passed; split `<think>` filter verified |
| 7 | `gladtranslate_runtime`: `RuntimeHost`, `ModelDescriptors`, `SelfTestController`, `RuntimeLog` | Done (review clean) | `GladTranslate` | `feat/mvp` (`9e57906`) | 40/40 passed; `QTextDocument *` in `RuntimeLog` |
| 8 | `gladtranslate_app`: `TranslationController`, `AppController`, `UiController`, `I18n` | Done (review clean, 1 fix round) | `GladTranslate` | `feat/mvp` (`76cc795`) | 41/41 passed; abort lifetime & same-lang guard fixed |
| 9 | Two-pane MainWindow UI (Variant A), `Theme.qml`, `Common/*`, `main.cpp` | Done (review clean, 1 fix round) | `GladTranslate` | `feat/mvp` (`bddf461`) | 41/41 + `qmllint` clean; VRAM & editor/combobox sync verified |
| 10 | `SettingsWindow`, `GlossariesSection`, `SetupWizard`, EN/RU i18n | Done (review clean, 2 fix rounds) | `GladTranslate` | `feat/mvp` (`8556c74`) | 41/41 + `qmllint` + 317 RU strings clean |
| 11 | Pin `Hy-MT3` profiles, `convert-hf-gguf.py`, `Yandex-8B-WMT26` manual & template | Done (review clean) | `GladTranslate` | `feat/mvp` (`78a33c0`) | 41/41 + `qmllint` clean; `Yandex` gated on owner HF upload |
| — | Final whole-branch review fix wave (`resolveForMode`, `loadInstance`, 5 minors) | Done (re-review clean) | `GladTranslate` | `feat/mvp` (`e7eb6c8`) | `./scripts/check.sh` 100% green (41/41 CTest, format, qmllint) |

### Remaining Owner Actions
1. **Push `GladLLM` `feat/v0.2.0-streaming-fallback` and tag `v0.2.0`** (and merge to `GladLLM` `main`) so remote clones of `GladTranslate` can resolve `extern/gladllm`.
2. **Review & merge `GladTranslate` `feat/mvp` into `main`** and push to remote.
3. **Optional live smoke test on macOS** (`./build/bin/gladtranslate` — download `Hy-MT3-7B` or `Hy-MT3-1.8B`, test raw text, long `.md`, glossaries, styles, Stop).
4. **Optional `Yandex-8B-WMT26` activation:** run `scripts/convert-hf-gguf.py`, publish `gladskikh/Yandex-8B-WMT26-GGUF` with `YandexGPT-5-Lite-8B License` + copyright attribution, and copy pinned fragment from `docs/profiles/yandex-8b-wmt26.template.json` into `resources/profiles/models/yandex-8b-wmt26.json` (`docs/12-model-yandex-8b-wmt26.md`).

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
