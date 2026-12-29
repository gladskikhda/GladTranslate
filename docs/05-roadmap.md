# 05. Development Roadmap

Status legend: ✅ done · 🟡 in progress · ⬜ todo · ⏸ deferred

## Stage 0 — Documentation & Design — ✅ DONE
- [x] Brainstorming and approved MVP design specification (`docs/superpowers/specs/2026-12-25-gladtranslate-design.md`). ✅
- [x] Core documentation: `README.md` / `README.ru.md`, `AGENTS.md`, `docs/01-overview.md`, `docs/03-architecture.md`, `docs/05-roadmap.md`, `docs/07-glossary.md`. ✅
- [x] Approved MVP implementation plan (`docs/superpowers/plans/2026-12-25-gladtranslate-mvp.md`). ✅

## Stage 1 — `GladLLM` v0.2.0 Extension — ✅ DONE
- [x] Add backward-compatible SSE streaming (`LlamaClient::postJsonStream`) with idle-timeout reset, `[DONE]` handling, non-SSE error fallback, abort, and `RequestJournal` logging. ✅
- [x] Add optional `ModelTaskBinding::defaultRank`, `KnownModels::defaultIdsForTask()`, and `vramBytes`-aware multi-model fallback in `ModelInstaller::defaultTaskChoices()`. ✅
- [x] Extend `mock_llama_server` and `GladLLM` unit tests; verify all `GladLLM` and `GladOCR` tests pass; tag `v0.2.0`. ✅

## Stage 2 — `GladTranslate` Core, Config, Models, Runtime & App Layers — ✅ DONE
- [x] Initialize CMake project (`CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `.clang-format`, `.qmllint.ini`, `scripts/check.sh`) and pin `extern/gladllm` submodule at `v0.2.0`. ✅
- [x] `gladtranslate_core`: `ModelProfiles` (built-in + user JSON profiles), `LanguageCatalog`, `Glossary` (chunk term matcher), `TextChunker` (paragraph & Markdown fence-safe splitter), `TranslationRequest` / `TranslationResult`, `RequestProfile`, `ValueParsing` + unit tests. ✅
- [x] `gladtranslate_config`: `SettingsStore` (single task `translate`, persisted language/style/glossary), `RequestProfileStore`, `RequestParametersModel`, `SecretStore` (macOS/Win/Linux), `GlossaryStore` (JSON files + TSV/CSV import/export) + unit tests. ✅
- [x] `gladtranslate_models`: `TranslationModel` base/factory, `ChatTranslationModel` (`/v1/chat/completions` + SSE delta parser), `CompletionTranslationModel` (`/v1/completions` + SSE text parser for `Yandex-8B-WMT26`) + unit tests. ✅
- [x] `gladtranslate_runtime`: `RuntimeHost`, `RuntimeSettingsAdapter`, `ModelDescriptors` (including `defaultRank`), `SelfTestController`, `RuntimeLog`, `LogDocumentSync` + unit tests. ✅
- [x] `gladtranslate_app`: `AppController`, `TranslationController` (chunked streaming runner + Stop), `UiController`, `I18n`, `WindowPlacement` + unit tests via `mock_llama_server`. ✅

## Stage 3 — Two-Pane UI, Glossaries, Settings & Setup Wizard — ✅ DONE
- [x] Port `Theme.qml`, `Common/*`, `WindowSettings.qml`, and `ServerLogWindow.qml` from `GladOCR` (adapted to `GladTranslate` QML module) + placeholder app icon. ✅
- [x] Build main window (Variant A): `Header.qml` (File, active model, dynamic Style & Glossary controls, Translate/Stop, Settings), `SourcePane.qml` & `TargetPane.qml` (pane-header language dropdowns, swap `⇄`, Paste/Clear/Copy/Save `.txt`/`.md`, `Text (MD) | Preview` via `TextEdit.MarkdownText`, metadata strips), drag-and-drop `.txt`/`.md`, `Footer.qml`. ✅
- [x] Port & adapt `SettingsWindow.qml` (5 sections: Runtime, Models, Glossaries, Request Parameters, Interface) and `SetupWizard.qml` (4 steps with `hy-mt3-7b` → `hy-mt3-1.8b` auto-pick). ✅
- [x] Add English & Russian Qt Linguist translations (`.ts` → `.qm`) + `qmllint` & `clang-format` verification via `scripts/check.sh`. ✅

## Stage 4 — Starter Model Profiles, Calibration & `Yandex-8B-WMT26` — 🟡 IN PROGRESS
- [x] Pin and calibrate `hy-mt3-1.8b.json` (`tencent/Hy-MT3-1.8B-GGUF`, `defaultRank: 2`) and `hy-mt3-7b.json` (`tencent/Hy-MT3-7B-GGUF`, `default: true, defaultRank: 1`) + `external-universal.json`. ✅
- [x] Port `scripts/convert-hf-gguf.py` and write `docs/12-model-yandex-8b-wmt26.md` (+ `.ru.md`) with exact conversion commands and `YandexGPT-5-Lite-8B License` attribution instructions. ✅
- [x] Convert `Yandex-8B-WMT26` (`Q8_0` & `Q4_K_M`) via `scripts/convert-hf-gguf.py`, install locally in `<AppDataLocation>/models/gladskikh__Yandex-8B-WMT26-GGUF/`, smoke-test via `llama-server /v1/completions`, and activate `resources/profiles/models/yandex-8b-wmt26.json`. ✅
- [x] Verify in GladTranslate UI, publish [`gladskikh/Yandex-8B-WMT26-GGUF`](https://huggingface.co/gladskikh/Yandex-8B-WMT26-GGUF) (with `LICENSE` and Section III attribution), and pin `files.revision` / `provenance.published.revision` (`b55f1ff98a0eac84f1ecb40878fea42b9f29c85c`). ✅
- [ ] Smoke-test live local translations (raw text, long `.md`, glossaries, styles, Stop/cancel) on macOS.

## Stage 5 — Post-MVP Extensions — 🟡 IN PROGRESS
- [x] **Direct image-to-translation (`mmproj` & external):** single-image paste/drop/open in `SourcePane` when the active model declares `vision.supported: true` (no intermediate OCR stage); enabled on `external-universal` and shipped `Index-Translate-2B/9B` profiles (with `GladLLM v0.3.1` projector-reset fix). ✅
- [x] **Additional translation models (`PLaMo-3-Translate`):** added pinned `plamo-3-translate-{0.8b,2b,8b}` profiles using PFML3 over `/v1/completions`, native glossary, and target-scoped Japanese `polite`/`plain` styles. ✅
- [ ] **More vision translation profiles:** evaluate and add `TranslateGemma-4B/12B`, `Qwen3.5-4B/9B`, and `Gemma 4 E4B/12B`.
- [ ] **Larger translation models (>8B):** evaluate and add `Hy-MT3-30B-A3B` (MoE) and `ATH-MaaS/Qwen-MT-Lumen` (14.8B) on capable hardware.
- [ ] **Final application icon** (replace placeholder across Windows/macOS/Linux).
- [ ] **Packaging & CI:** Windows/macOS/Linux installers, code signing, GitHub Actions matrix.
