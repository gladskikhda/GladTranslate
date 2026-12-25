# GladTranslate — Design Specification

Date: 2026-12-25
Status: Approved (2026-12-25)

## 1. Intent and the Why

**GladTranslate** is a lightweight, cross-platform desktop application (Windows, macOS, Linux) for everyday offline text translation powered by local Large Language Models (`llama.cpp`) or external OpenAI-compatible servers.

It exists for daily translation of raw text and plain/Markdown documents when internet access is unavailable, unreliable, or undesirable for privacy reasons. Rather than building runtime management and desktop chrome from scratch, GladTranslate builds directly on the shared `GladLLM` static library (just extracted from `GladOCR`) and mirrors `GladOCR`'s proven layered C++/Qt 6/QML architecture, theme system, settings window, first-run setup wizard, and declarative JSON model profiles.

## 2. Goals, Non-Goals, and Anti-Goals

### Goals (MVP)
- **Classic two-pane interface** (Variant A): source text on the left, translation on the right, using `GladOCR`'s visual theme (`Theme.qml`, System / Light / Dark) and reusable QML controls (`Common/*`).
- **Manual translation trigger:** translation runs strictly on explicit user action (**«Перевести»** button or `Ctrl+Enter` / `Cmd+Enter`), turning into **«Стоп»** while active. Pasting or editing text never triggers inference automatically.
- **Plain text and Markdown I/O:** paste/type text, or open/drag-and-drop `.txt` and `.md` files into the left pane; edit, copy, or save the right pane as `.txt` or `.md`. Both panes include a `Text (MD) | Preview` toggle using native Qt Quick Markdown rendering.
- **Chunked streaming translation:** long `.txt` and `.md` inputs are automatically split into paragraph/Markdown blocks (never breaking inside fenced code blocks) and translated sequentially with live token streaming (SSE) so outputs appear immediately even on CPU and context limits (e.g., 8192 tokens on `Hy-MT3`) are never exceeded.
- **Data-driven model capabilities (JSON profiles):** every model's supported languages, auto-detect support, directional constraints, style presets, glossary support, wire protocol (`/v1/chat/completions` vs `/v1/completions`), prompt templates, launch/request parameters, and VRAM memory card live in `resources/profiles/models/<id>.json` (plus optional user profiles on disk). Main-window controls (language dropdowns, swap button, style dropdown, glossary dropdown) dynamically adapt to the active model's profile.
- **Terminology glossaries:** manage a global list of named glossaries in **Settings → Glossaries** (create, edit, rename, delete, import/export TSV/CSV). When the active model supports glossaries, the main window offers a glossary selector (including «Без словаря»). Only terms matching the current source chunk are injected into the prompt.
- **Runtime, Settings, and Setup Wizard from `GladOCR`:** managed `llama.cpp` install, Hugging Face model downloads with SHA-256 verification, hardware-based auto-selection (`0.9 × VRAM/RAM`), external server mode with OS secret store (`SecretStore`), server logs, and self-test — stripped of OCR-specific tasks/tabs and wired to a single task id `translate`.
- **Starter model catalog (MVP):**
  - `hy-mt3-1.8b` (`tencent/Hy-MT3-1.8B-GGUF`) — lightweight / CPU-friendly (~2 GB), 102 languages, auto-source, styles, glossaries.
  - `hy-mt3-7b` (`tencent/Hy-MT3-7B-GGUF`) — **default model** (~5.5 GB in Q4_K_M), 102 languages, auto-source, styles, glossaries.
  - `yandex-8b-wmt26` — specialized `EN → RU / BE / KK / HY` model with 4 trained domains (`news`, `social`, `speech`, `software`) and raw completion protocol; converted via `scripts/convert-hf-gguf.py` and published under `gladskikh/Yandex-8B-WMT26-GGUF` (permitted by the `YandexGPT-5-Lite-8B License` with license + copyright attribution; conversion script and guide also included in the repo).
  - `external-universal` — weights-less profile for external OpenAI-compatible endpoints.
- **Placeholder app icon** until final artwork is delivered.
- **Core documentation first:** write `README.md` (+ `README.ru.md`), `AGENTS.md`, `docs/05-roadmap.md` (+ `docs/05-roadmap.ru.md`), and foundational architecture/ADR docs before writing product code.

### Non-Goals (Deferred to Post-MVP Stages)
- **Direct image-to-translation (`mmproj`):** planned for Stage 5 on multimodal translation models (`TranslateGemma-4B/12B`, `Qwen3.5`, `Gemma 4`). Must never introduce an intermediate OCR stage.
- **Larger models (>8B):** `Hy-MT3-30B-A3B`, `Qwen-MT-Lumen-14.8B`, `TranslateGemma-12B/27B` deferred until testable hardware is available.
- **Binary/rich document formats:** no PDF, DOCX, DjVu, EPUB, HTML, or SRT import/export.
- **Heavy browser engine:** no `QtWebEngine`, no KaTeX, no Pandoc.
- **Multi-task pipelines or project archives:** no separate post-edit/critic LLM roles, no `.gladtranslate` container format, no CAT-tool translation memory DB, no RAG.

### Anti-Goals
- Breaking `GladOCR` when extending `GladLLM` (all 32 `GladLLM` tests and 104 `GladOCR` tests must remain green; `GladLLM` must never depend on `Qt6::Qml` or `Qt6::Quick`).
- Blocking CPU/GPU resources by auto-translating on typing or paste.
- Hardcoding language lists, style lists, or model prompts in C++ or QML instead of JSON profiles.
- Storing API keys or Hugging Face tokens in `QSettings`, logs, or CLI arguments instead of the OS secret store (`SecretStore`).
- Leaving residual OCR terminology, unused tasks, or dead settings keys in `GladTranslate`.

## 3. Constraints

- **Base stack:** Qt 6.10.3 + C++20 + QML (`qt_add_qml_module`), CMake ≥ 3.21.
  - macOS: `Unix Makefiles`, `~/Qt/6.10.3/macos` (no Ninja/vcpkg).
  - Windows: MSVC 2022 64-bit, `Ninja` preset `dev-win`, ZLIB via vcpkg (`vcpkg.json`).
  - Linux: standard Qt 6.10 + CMake + system ZLIB.
- **Layered CMake targets** (mirroring `GladOCR` ADR 106/366):
  `gladllm` → `gladtranslate_core` → `gladtranslate_config` → `gladtranslate_models` → `gladtranslate_runtime` → `gladtranslate_app` → `gladtranslate`.
- **UI & i18n rules:**
  - All font and icon sizes strictly via `Theme.*Size` / `Theme.*` from `Theme.qml` (never hardcoded).
  - Bilingual UI: System / English / Русский via Qt Linguist (`.ts` → `.qm`), plus `:/gladllm/i18n/gladllm_ru.qm`.
  - UI layer never touches network, processes, or filesystem directly — all via C++ singletons.
- **Secrets:** macOS Keychain / Windows Credential Manager / Linux Secret Service via `SecretStore`, returning explicit `SecretStore::Status` (`Ok`, `NotFound`, `Refused`, `Unavailable`, `Failed`) to `GladLLM`'s `SecretProvider` hook.
- **Comments:** only for *why* (invariants, workarounds, ADR refs), never narrating *what*.
- **Testing & CI:** every test target has headless platform + `TIMEOUT`, `TestSettingsIsolation` as first member of any test touching `SettingsStore`, no live network in unit tests (`mock_llama_server` from `extern/gladllm`), unified `scripts/check.sh` (build → `ctest` → `clang-format` → `qmllint`).
- **`GladLLM` versioning:** changes land in `GladLLM` first with tests and a new minor tag (`v0.2.0`), then `GladTranslate` (and optionally `GladOCR`) pins that tag via git submodule `extern/gladllm`.

## 4. Approaches Considered

### Approach 1 (Selected): Layered `GladOCR` Architecture + `GladLLM` v0.2.0 (SSE Streaming & Ranked Fallback) + Native Qt Quick Markdown Preview
- Connect `GladLLM` as git submodule `extern/gladllm`. Release backward-compatible `GladLLM` v0.2.0 with two focused additions: SSE streaming (`LlamaClient::postJsonStream`) and optional ranked default-model fallback (`ModelTaskBinding::defaultRank` + `vramBytes`-aware `defaultTaskChoices`); keep `postJson` and single-default `isDefault` behavior untouched so `GladOCR` is unaffected.
- Mirror `GladOCR`'s layered CMake targets, port `SecretStore`, `RequestProfileStore`, `Theme.qml`, `Common/*`, `Settings/*`, `Setup/*`, and `ServerLogWindow.qml`, adapting them cleanly for the single `translate` task and adding the `Glossaries` section.
- Render Markdown preview in both panes with built-in Qt Quick `TextEdit.MarkdownText` (no `QtWebEngine`).
- **Tradeoffs:** Qt's built-in Markdown renderer does not support LaTeX math (KaTeX) or arbitrary HTML, and `GladLLM` receives a small minor-version addition. In exchange, the app stays lightweight (saves ~200 MB of Chromium), builds cleanly without WebEngine constraints, and streams translated tokens live even on slow CPUs.

### Approach 2 (Rejected): Unmodified `GladLLM v0.1.0` (Non-Streaming) + `QtWebEngine` Preview
- Pin `GladLLM` at `v0.1.0` without changes (translating paragraph-by-paragraph via blocking `postJson`) and copy `MarkdownPreview.qml` with `QtWebEngine`.
- **Why rejected:** Long paragraphs on CPU leave the user staring at an empty pane for 15–30 seconds and risk hitting fixed `responseTimeoutMs`; bundling Chromium bloats an everyday text utility by ~200 MB and imposes WebEngine toolchain constraints without any OCR/LaTeX need.

### Approach 3 (Rejected): Extract a Third Shared UI/Config Library Before Building `GladTranslate`
- Refactor `GladOCR` first to extract `SecretStore`, `Theme.qml`, `Common/*`, and settings scaffolding into a separate shared QML/C++ library.
- **Why rejected:** Violates `GladLLM`'s strict Qt-Core-only boundary, delays `GladTranslate` MVP behind a major `GladOCR` refactor, and tightly couples two apps whose settings and workflows diverge (1 translation task + glossaries vs 4 OCR tasks + verification pipeline).

## 5. Detailed Design

### 5.1 `GladLLM` v0.2.0 Extension — SSE Streaming & Ranked Model Fallback

#### A. SSE Streaming (`gladllm/LlamaClient.h`, `gladllm/LlamaClient.cpp`)
- Keep existing `postJson(...)` signature and behavior 100% unchanged.
- Add:
  ```cpp
  using StreamChunkCallback = std::function<void(const QByteArray &dataPayload)>;

  QFuture<HttpResponse> postJsonStream(const QUrl &url,
                                       const QByteArray &body,
                                       const QString &apiKey,
                                       const QString &modelId,
                                       int connectionTimeoutMs,
                                       int idleTimeoutMs,
                                       StreamChunkCallback onData);
  ```
- **Transport contract:**
  - Sends `Content-Type: application/json` and `Accept: text/event-stream` (plus optional `Authorization: Bearer <key>`).
  - Parses incoming bytes incrementally on `QNetworkReply::readyRead` line-by-line (supporting `\n` and `\r\n`). For each SSE `data:` line: strips `"data:"` + optional single leading space; if payload is `"[DONE]"`, marks stream complete; otherwise invokes `onData(payload)` on the caller's thread (Qt event loop).
  - **Idle timeout:** instead of a single fixed total-response timeout, `idleTimeoutMs` resets on every received chunk (including SSE comment keep-alives `: ping`).
  - **Non-SSE error fallback:** if HTTP status is non-2xx (or `Content-Type` is `application/json`), buffers the body and returns `HttpResponse{false, body, extractServerError(body)}` identically to `postJson`.
  - **Abort & size cap:** `abort()` cancels either the TCP connect phase or the active `QNetworkReply` cleanly; total streamed bytes stay bounded (`kMaxResponseBytes`).
  - **Request journal:** records the request in `RequestJournal::instance()` upon completion with total received bytes, duration, HTTP status, and error (if any); API key never enters the journal.
- **Tests:** extend `extern/gladllm/tests/mock_llama_server` with an SSE streaming route (multi-chunk delivery, `[DONE]`, mid-stream abort, idle timeout, and HTTP 4xx JSON error) and add unit tests in `extern/gladllm/tests/test_llama_client.cpp`.

#### B. Ranked Multi-Model Wizard Fallback (`ModelDescriptor.h`, `KnownModels.*`, `ModelInstaller.cpp`) — *Builder-check call*
- Currently `ModelInstaller::defaultTaskChoices(budgetBytes)` inspects only a single default model per task (`defaultIdForTask`) and compares `budget` only against file `size`, never falling back to a lighter model.
- Add optional `int defaultRank = 0;` to `gladllm::ModelTaskBinding` (`0` = not in fallback chain; `1` = primary default; `2` = first fallback, etc.). Existing profiles that set only `isDefault = true` treat it as `defaultRank = 1`, preserving 100% backward compatibility with `GladOCR`.
- Add `QStringList KnownModels::defaultIdsForTask(const QString &task) const`, returning candidate model IDs sorted by ascending positive `defaultRank` (falling back to single-model `defaultIdForTask` when no ranks exist).
- Update `ModelInstaller::defaultTaskChoices(budgetBytes)` to check `vramBytes > 0 ? vramBytes : size` against `budget` (accounting for KV-cache footprint when a calibrated `memory` card is present, while staying compatible with tests/profiles lacking memory cards):
  1. Prefer an already-installed quant that fits the budget across ranked candidates in order (then any installed quant on a ranked candidate).
  2. Otherwise walk ranked candidates in order and pick the highest-quality quant that fits `budget`.
  3. If no quant of any ranked candidate fits, fall back to the smallest quant of the last (lightest) ranked candidate (`hy-mt3-1.8b`).
- Verify all `GladLLM` unit tests (including new multi-model fallback tests) and all 104 `GladOCR` unit tests pass before tagging `GladLLM v0.2.0`.

### 5.2 CMake Layer Map & Module Responsibilities

```
gladtranslate          (executable: main.cpp + resources + QML module GladTranslate)
  │
gladtranslate_app      AppController · TranslationController · UiController · I18n · WindowPlacement
  │
gladtranslate_runtime  RuntimeHost · RuntimeSettingsAdapter · ModelDescriptors ·
  │                    SelfTestController · RuntimeLog · LogDocumentSync
gladtranslate_models   TranslationModel (base/factory) · ChatTranslationModel ·
  │                    CompletionTranslationModel
gladtranslate_config   SettingsStore · RequestProfileStore · RequestParametersModel ·
  │                    SecretStore · GlossaryStore · GlossaryListModel
gladtranslate_core     ModelProfiles · LanguageCatalog · Glossary · TextChunker ·
  │                    TranslationRequest · TranslationResult · RequestProfile · ValueParsing
gladllm                git submodule extern/gladllm/ (pinned v0.2.0)
```

Each layer is an explicit CMake static library target under `src/<layer>/` (include root `src/`), and unit tests link those targets directly.

### 5.3 Declarative JSON Model Profiles (`resources/profiles/models/<id>.json`)

Profiles follow `GladOCR`'s top-level envelope (`schemaVersion`, `id`, `title`, `minBuild`, `license`, `runtimeNote`, `externalOnly`, `files`, `memory`, `provenance`, `roles`), with a single role key `"translate"`:

```json
{
  "schemaVersion": 1,
  "id": "hy-mt3-7b",
  "title": "Hy-MT3-7B",
  "minBuild": "b5000",
  "license": "https://huggingface.co/tencent/Hy-MT3-7B-GGUF",
  "files": {
    "repo": "tencent/Hy-MT3-7B-GGUF",
    "revision": "<pinned-commit-sha>",
    "quants": [
      { "id": "q8_0", "file": "...", "sha256": "...", "sizeBytes": 0 },
      { "id": "q4_k_m", "file": "...", "sha256": "...", "sizeBytes": 0 }
    ]
  },
  "memory": {
    "nLayer": 32, "nKvLayers": 32, "nHead": 32, "nKvHead": 8,
    "headDim": 128, "nEmbd": 4096, "nFf": 14336
  },
  "roles": {
    "translate": {
      "alias": "gladtranslate-translate",
      "default": true,
      "defaultRank": 1,
      "wireProtocol": "chat",
      "endpoint": "/v1/chat/completions",
      "maxOutput": 4096,
      "maxContextTokens": 8192,
      "vision": { "supported": false },
      "languages": {
        "autoDetectSource": true,
        "mode": "list",
        "codes": ["en", "ru", "zh", "de", "fr", "es", "ja", "..."],
        "promptNameStyle": "english"
      },
      "styles": {
        "supported": true,
        "presets": [
          { "id": "default", "titleEn": "Standard", "titleRu": "Стандартный", "prompt": "" },
          { "id": "formal", "titleEn": "Formal / Technical", "titleRu": "Формальный / технический", "prompt": "Use a formal, precise technical register." },
          { "id": "casual", "titleEn": "Conversational", "titleRu": "Разговорный", "prompt": "Use a natural, conversational tone." },
          { "id": "preserve_markup", "titleEn": "Preserve tags & code", "titleRu": "Сохранять теги и код", "prompt": "Never translate or alter Markdown syntax, HTML tags, code blocks, keys, or placeholders." }
        ]
      },
      "glossary": {
        "supported": true,
        "header": "Refer to the following translation:\n",
        "entryTemplate": "{source} translates to {target}",
        "separator": "\n",
        "footer": "\n\n"
      },
      "prompts": {
        "system": "",
        "user": "{glossary_block}{style_block}Translate the following text into {target_lang}, without additional explanation:\n{source_text}",
        "userWithSource": "{glossary_block}{style_block}Translate the following {source_lang} text into {target_lang}, without additional explanation:\n{source_text}"
      },
      "launch": [
        { "order": 1, "name": "ctx-size", "value": 8192 },
        { "order": 2, "name": "parallel", "value": 1 }
      ],
      "request": [
        { "order": 1, "name": "temperature", "value": 0.7 },
        { "order": 2, "name": "top_p", "value": 0.6 },
        { "order": 3, "name": "top_k", "value": 20 },
        { "order": 4, "name": "repeat_penalty", "value": 1.05 }
      ]
    }
  }
}
```

#### Model-Specific Variations Supported by the Same Schema
- **`yandex-8b-wmt26`:**
  - `wireProtocol: "completion"`, `endpoint: "/v1/completions"`.
  - `languages`: `"autoDetectSource": false`, `"mode": "pairs"`, `"pairs": [["en","ru"], ["en","be"], ["en","kk"], ["en","hy"]]`, `"targetHeaders": { "ru": "Текст для перевода на русский:", "be": "Текст для перевода на белорусский:", "kk": "Текст для перевода на казахский:", "hy": "Текст для перевода на армянский:" }`.
  - `styles`: 5 options — Default (no prefix), `news`, `social`, `speech`, `software` (using Yandex's official Russian domain directives verbatim).
  - `glossary.supported: false`, `vision.supported: false`.
  - `prompts.completion`: `"{style_block}{target_header}\n{source_text}"`.
  - `request`: greedy decoding (`temperature: 0.0`).
  - `provenance`: full `source` (`yandex/Yandex-8B-WMT26`, `YandexGPT-5-Lite-8B License`), `converter` (`llama.cpp`, `scripts/convert-hf-gguf.py`), and `published` (`gladskikh/Yandex-8B-WMT26-GGUF`).
- **`external-universal`:**
  - `externalOnly: true`, `wireProtocol: "chat"`, `autoDetectSource: true`, broad standard language list, `styles.supported: true`, `glossary.supported: true`, generic system/user prompt template.
- **Future extensibility:**
  - Built-in profiles load from `:/profiles/models`.
  - User-supplied JSON profiles in `<AppDataLocation>/profiles/models/*.json` are loaded on top (new ids extend the catalog; matching ids override built-ins), so adding a future translation model never requires recompiling.

### 5.4 Translation Engine & Chunking (`TextChunker` + `TranslationController`)

- **Chunking strategy:**
  - Short texts (below the chunk budget, derived from `min(maxOutput, maxContextTokens / 3)` in estimated tokens, roughly ~2500–3500 characters for an 8K model) go in a single streaming request with zero splitting overhead.
  - Longer `.txt` / `.md` inputs are split at paragraph boundaries (`\n\n`) while preserving exact inter-chunk whitespace separators so the translated output mirrors the original document structure.
  - **Markdown fence awareness:** fenced code blocks (` ``` ` / `~~~`) are kept intact and never split mid-block; optional oversized single paragraphs fall back to sentence-boundary splitting.
- **Per-chunk glossary filtering:**
  - Before rendering a chunk's prompt, `Glossary::matchForText(chunkText)` selects only entries whose source term appears in `chunkText` (case-insensitive whole-word/token-boundary match for Latin/Cyrillic scripts, substring match for CJK). If zero terms match, `{glossary_block}` expands to empty string.
- **Execution flow:**
  1. User clicks **«Перевести»** (`Ctrl+Enter` / `Cmd+Enter`).
  2. `TranslationController` calls `RuntimeController::ensureConnectionReady()` (for External: resolves immediately; for Managed: starts/checks `llama-server` and returns `ResolvedConnection`).
  3. Iterates through chunks `1..N`. For each chunk, builds payload via `TranslationModel` (`ChatTranslationModel` or `CompletionTranslationModel`) and calls `LlamaClient::postJsonStream(...)`.
  4. Streamed text deltas emit immediately to `AppController`, appending to the right pane buffer; footer/status displays `Блок i из N`.
  5. Clicking **«Стоп»** aborts either a pending server start (`cancelPendingStart()`) or the active HTTP stream (`abort()`), keeping all already-translated text intact in the right pane.
  6. Note on **streaming reasoning tags:** if a future/external model emits `<think>...</think>`, strip thinking spans cleanly or pass `enable_thinking: false` per profile request params.

### 5.5 Terminology Glossaries (`GlossaryStore` & Settings UI)

- **Storage:** each glossary is a UTF-8 JSON file in `<AppDataLocation>/glossaries/<id>.json` (`{ "id", "name", "entries": [{ "source", "target", "note" }] }`). Keeping glossaries as individual JSON files makes backup, sharing, and unit testing trivial.
- **Settings → Glossaries section:**
  - Select glossary from dropdown or list; create new, rename, delete.
  - Editable table of `Исходный термин | Перевод | Примечание` with `+ Добавить строку` and row delete.
  - Import/export TSV/CSV (2 or 3 columns) for bulk loading existing dictionaries.
- **Main window integration:**
  - Glossary dropdown in the top toolbar shows «Без словаря» + all saved glossaries.
  - Hidden (or disabled with tooltip, preferring hidden for uncluttered UI per mockup Variant A) when `activeModel.supportsGlossary == false`.

### 5.6 User Interface (Variant A — Approved)

Patterned directly on `GladOCR`'s `Theme.qml`, `Common/*`, `Header.qml`, `Footer.qml`, `SettingsWindow.qml`, and `SetupWizard.qml`:

- **Top Toolbar (`Header.qml`):**
  - Left group (`Файл`): **Открыть** (`.txt`, `.md`), **Сохранить перевод** (`.md`, `.txt`).
  - Middle group (model-driven): active model display/quick-switch indicator, **Стиль** dropdown (shown only if active model defines styles), **Словарь** dropdown (shown only if active model supports glossaries).
  - Right group: primary **▶ Перевести** button (switches to **■ Стоп** while busy), **Настройки** button.
- **Two-Pane `SplitView`:**
  - **Left pane (`SourcePane.qml`):** header strip (`Theme.panelMenuHeight`) with `Из: [Исходный язык / Авто ▾]` on the left, `[Вставить] [Очистить]` and segmented `Текст (MD) | Просмотр` switch on the right; scrollable `TextArea` (raw mode) or read-only `TextArea` with `TextEdit.MarkdownText` (preview mode); bottom thin metadata strip (filename / encoding, character & estimated token count).
  - **Right pane (`TargetPane.qml`):** header strip with swap button `[⇄]` (visible/enabled only when reversing current source↔target is valid for active model) + `На: [Целевой язык ▾]` on the left, `[Копировать] [Сохранить]` and segmented `Текст (MD) | Просмотр` switch on the right; editable `TextArea` (read-only only during active streaming to prevent cursor corruption, editable immediately after finish/stop) or Markdown preview; bottom metadata strip (translation status, chunk progress, elapsed time).
  - **Drag-and-drop (`DropArea`):** dropping `.txt` or `.md` onto the window loads UTF-8 text into the left pane and clears stale filename/error state; dropping unsupported extensions displays a brief non-blocking warning in the footer/banner.
- **Footer (`Footer.qml`):** adapted verbatim from `GladOCR` for a single task — `llama-server` status dot, active model & quant/VRAM label, Start/Stop/Restart control, server log button (`ServerLogWindow.qml`), and diagnostic error banner.
- **Settings Window (`SettingsWindow.qml`):** left navigation rail (`SettingsSectionNav.qml`) with 5 sections:
  1. **Среда выполнения** (Managed `llama.cpp` install/releases + Launch tab + External endpoint & OS-store API key)
  2. **Модели** (single-task `translate` model/quant picker + HF downloads + installed files on disk)
  3. **Словари терминов** (glossary manager described in §5.5)
  4. **Параметры запроса** (`RequestProfileStore` / `ParamsTableEditor` for the `translate` task)
  5. **Интерфейс** (Theme: System/Light/Dark, Language: System/English/Русский, re-run Setup Wizard button)
- **Setup Wizard (`SetupWizard.qml`):** adapted from `GladOCR`'s 4 steps (`Welcome` → `Hardware / Managed auto-pick` or `External endpoint` → `Download & Self-Test`). Auto-selects `hy-mt3-7b` if it fits `0.9 × (VRAM ‖ RAM)`, otherwise falls back cleanly to `hy-mt3-1.8b`.
- **Language selection persistence:** remembers last chosen `(sourceLang, targetLang, styleId, glossaryId)` in `QSettings`. When switching models, if the saved pair/style is unsupported by the new model, falls back to the closest valid choice (preserving target if valid, else first valid pair + default style).

### 5.7 `Yandex-8B-WMT26` GGUF Conversion, Licensing, and Stage 4 Handoff — *Builder-check call*

- The `YandexGPT-5-Lite-8B License` explicitly permits commercial and non-commercial redistribution of derivative works (including GGUF quantizations) provided the full license text and copyright notice are distributed with the weights.
- `scripts/convert-hf-gguf.py` will be ported from `GladOCR` into `GladTranslate/scripts/` along with a model manual (`docs/12-model-yandex-8b-wmt26.md` + `.ru.md`) documenting exact conversion, quantization (`Q8_0`, `Q6_K`, `Q5_K_M`, `Q4_K_M`), and license/attribution requirements.
- **Unblocked MVP completion & handoff:** Stages 1–3 implement and fully unit-test `CompletionTranslationModel`, `pairs`-mode language constraints, Yandex's 4 domain styles (`news`, `social`, `speech`, `software`), and the conversion script against `mock_llama_server` using a test-fixture profile — without blocking on Hugging Face write credentials.
- In Stage 4, `hy-mt3-1.8b.json` (`defaultRank: 2`) and `hy-mt3-7b.json` (`default: true, defaultRank: 1`) are pinned directly from official `tencent/Hy-MT3-*-GGUF` repositories. `yandex-8b-wmt26.json` stays as a ready template (not registered in the built-in download catalog with zero/placeholder hashes) until the repo owner runs `scripts/convert-hf-gguf.py`, publishes `gladskikh/Yandex-8B-WMT26-GGUF` (with original `LICENSE` + attribution), and pins the resulting commit SHA, `sizeBytes`, and `sha256` values — at which point it is activated in `resources/profiles/models/yandex-8b-wmt26.json`.

### 5.8 Documentation Plan (Executed First)

Before writing product code, establish the core documentation set in `GladTranslate` (bilingual EN primary + `*.ru.md` mirror, following `GladOCR` convention):
- `README.md` / `README.ru.md`
- `AGENTS.md`
- `docs/01-overview.md` / `docs/01-overview.ru.md`
- `docs/03-architecture.md` / `docs/03-architecture.ru.md`
- `docs/05-roadmap.md` / `docs/05-roadmap.ru.md`
- `docs/07-glossary.md` / `docs/07-glossary.ru.md` (ADR log)

## 6. What's Left to the Builder

- Exact C++ helper decomposition inside each layer (e.g., SSE line parser class vs internal helper in `LlamaClient.cpp`, exact token-estimation heuristic in `TextChunker`).
- Exact QML layout margins/spacings within `Theme.qml` tokens and exact keyboard shortcuts beyond `Ctrl/Cmd+Enter` (Translate), `Ctrl/Cmd+O` (Open), `Ctrl/Cmd+S` (Save).
- Placeholder vector icon artwork (simple monochrome SVG/PNG placeholder matching `GladOCR`'s build-time icon wiring).
- Exact calibration of `Hy-MT3-1.8B`, `Hy-MT3-7B`, and `Yandex-8B-WMT26` GGUF hashes, file sizes, and `memory` card fields from live Hugging Face metadata / `convert-hf-gguf.py` output during Stage 4.
- Exact `SelfTestController` test phrase and timeout defaults.
