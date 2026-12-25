# GladTranslate MVP Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the GladTranslate cross-platform offline LLM desktop translator (Qt 6 / C++20 / QML) backed by `GladLLM v0.2.0` (SSE streaming + ranked wizard fallback), with Variant A two-pane UI, `.txt`/`.md` I/O, native Markdown preview, terminology glossaries, Settings/SetupWizard adapted from `GladOCR`, and calibrated starter model profiles (`hy-mt3-7b`, `hy-mt3-1.8b`, `external-universal`, plus `yandex-8b-wmt26` completion support and conversion tooling).

**Architecture:** `GladLLM` is extended backward-compatibly (`v0.2.0`) with SSE streaming (`LlamaClient::postJsonStream`) and ranked multi-model fallback (`ModelTaskBinding::defaultRank` + `vramBytes`-aware `defaultTaskChoices`) without breaking `GladOCR`. `GladTranslate` links `extern/gladllm` as a git submodule and mirrors `GladOCR`'s strict CMake layer hierarchy (`gladllm` → `gladtranslate_core` → `gladtranslate_config` → `gladtranslate_models` → `gladtranslate_runtime` → `gladtranslate_app` → `gladtranslate`), registering a single task `"translate"` and driving all language, style, glossary, protocol, and prompt behavior from declarative JSON model profiles.

**Tech Stack:** Qt 6.10.3 (`Core`, `Gui`, `Network`, `Concurrent`, `Quick`, `QuickControls2`, `Qml`, `Test`, `LinguistTools`), C++20, CMake ≥ 3.21 (`Unix Makefiles` on macOS, `Ninja` + MSVC 2022 + vcpkg ZLIB on Windows), `gladllm` (`llama.cpp` server manager), OS secret stores (`Security.framework` / Win32 CredUI / libsecret). No `QtWebEngine`, no KaTeX, no Pandoc.

**Spec:** `docs/superpowers/specs/2026-12-25-gladtranslate-design.md`

## Global Constraints

- Base stack is strictly Qt 6.10.3 + C++20 + QML (`qt_add_qml_module`) + CMake; **never** add `QtWebEngine`, KaTeX, or Pandoc.
- `gladllm` links only `Qt6::Core`, `Qt6::Gui`, `Qt6::Network`, `Qt6::Concurrent`, and `ZLIB::ZLIB`; never `Qt6::Qml`, `Qt6::Quick`, or host headers.
- Every change in `GladLLM` must be backward-compatible and pass all `GladLLM` and `GladOCR` unit tests before tagging `v0.2.0`.
- Strict layered CMake target boundaries: a layer may only include headers from targets it links; QML UI never accesses network, processes, or files directly.
- All model capabilities (languages/pairs, auto-detect, styles, glossary format, wire protocol, prompts, memory card, `defaultRank`) live in JSON profiles (`:/profiles/models` + `<AppDataLocation>/profiles/models/*.json`); never hardcode model IDs, language lists, or prompts in C++ or QML.
- Translation starts **only** on explicit user action (Translate button or `Ctrl/Cmd+Enter`); never auto-trigger inference on typing or paste.
- All QML font and icon sizes use `Theme.*Size` / `Theme.*` from `src/qml/Theme.qml`; never hardcode font or icon sizes.
- API keys and Hugging Face tokens live strictly in `SecretStore` (OS secret store), never in `QSettings`, logs, or CLI args.
- Every unit test touching `SettingsStore` must declare `TestSettingsIsolation m_settingsIsolation;` as its **first** member; all unit tests run headless with `TIMEOUT` and zero live network.
- Comments explain *why* only (invariants, workarounds, ADR refs); never narrate *what* or leave commented-out code.
- Verification gate: `scripts/check.sh` (build → `ctest` → `clang-format` → `qmllint`) must pass cleanly.

## Review Focus

1. **Fragmented UTF-8 or SSE lines split across arbitrary TCP reads:** a multi-byte UTF-8 character (Cyrillic) or SSE `data: {...}\n` line arriving across two TCP packets must reassemble without UTF-8 corruption or dropped deltas → pinned in Task 1 (`test_llama_client::streamSplitAcrossTcpChunks`).
2. **Oversized Markdown paragraph or unclosed fenced code block:** a 10,000-char paragraph or an unclosed ` ``` ` fence in a `.md` file must split safely within the chunk budget without infinite loops or dropped text → pinned in Task 4 (`test_text_chunker::oversizedParagraphAndUnclosedFence`).
3. **Corrupt user JSON profile & glossary word-boundary collisions:** a malformed file in `<AppDataLocation>/profiles/models/` must be skipped with a warning without breaking built-in profiles, and a Latin/Cyrillic glossary term (`"art"`) must not match inside `"article"` while CJK terms match as substrings → pinned in Task 4 (`test_model_profiles::corruptUserProfileDoesNotBreakBuiltIn`, `test_glossary::wordBoundaryAndCjkMatching`).
4. **Switching active model to a narrower capability set:** switching from `hy-mt3-7b` (`auto → de`, `formal`, glossary active) to `yandex-8b-wmt26` (`EN → RU/BE/KK/HY`, no `auto`, no glossary) must coerce source→`en`, target→`ru`, style→`default`, disable swap, and clear invalid options cleanly → pinned in Task 8 (`test_app_controller::switchModelCoercesUnsupportedPairAndOptions`).
5. **Stopping mid-stream on a multi-chunk translation:** clicking Stop mid-chunk-2 must abort the active HTTP stream immediately, never start chunk 3, preserve all already-streamed output in `targetText`, and reset `busy` to `false` → pinned in Task 8 (`test_app_controller::stopMidStreamPreservesPartialOutput`).

---

## File Structure Map

### Repository 1: `GladLLM` (`/Users/gladskikh/Documents/GitHub/GladLLM`)
- Modify: `gladllm/LlamaClient.h`, `gladllm/LlamaClient.cpp` — add `StreamChunkCallback` and `postJsonStream(...)`.
- Modify: `gladllm/ModelDescriptor.h`, `gladllm/KnownModels.h`, `gladllm/KnownModels.cpp`, `gladllm/ModelInstaller.cpp` — add `ModelTaskBinding::defaultRank`, `KnownModels::defaultIdsForTask()`, and `vramBytes`-aware ranked fallback in `defaultTaskChoices()`.
- Modify: `tests/mock_llama_server.cpp`, `tests/test_llama_client.cpp`, `tests/test_model_installer.cpp` (or `tests/test_model_quant_model.cpp`) — SSE streaming + ranked fallback tests.

### Repository 2: `GladTranslate` (`/Users/gladskikh/Documents/GitHub/GladTranslate`)
- Build & tooling: `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `.clang-format`, `.qmllint.ini`, `scripts/check.sh`, `scripts/convert-hf-gguf.py`, `src/CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/testsettings.h`.
- Submodule: `extern/gladllm` (pinned at `v0.2.0`).
- `src/core/`: `ValueParsing.{h,cpp}`, `RequestProfile.{h,cpp}`, `LanguageCatalog.{h,cpp}`, `Glossary.{h,cpp}`, `TextChunker.{h,cpp}`, `ModelProfiles.{h,cpp}`, `TranslationRequest.h`, `TranslationResult.h`.
- `src/config/`: `SettingsStore.{h,cpp}`, `RequestProfileStore.{h,cpp}`, `RequestParametersModel.{h,cpp}`, `SecretStore.{h,cpp}`, `SecretStore_{mac,win,linux}.cpp`, `GlossaryStore.{h,cpp}`, `GlossaryListModel.{h,cpp}`.
- `src/models/`: `TranslationModel.{h,cpp}`, `ChatTranslationModel.{h,cpp}`, `CompletionTranslationModel.{h,cpp}`.
- `src/runtime/`: `RuntimeSettingsAdapter.{h,cpp}`, `ModelDescriptors.{h,cpp}`, `RuntimeHost.{h,cpp}`, `SelfTestController.{h,cpp}`, `RuntimeLog.{h,cpp}`, `LogDocumentSync.{h,cpp}`.
- `src/app/`: `TranslationController.{h,cpp}`, `AppController.{h,cpp}`, `UiController.{h,cpp}`, `I18n.{h,cpp}`, `WindowPlacement.{h,cpp}`.
- `src/qml/` & `src/main.cpp`: `Theme.qml`, `Common/*`, `WindowSettings.qml`, `ServerLogWindow.qml`, `Main.qml`, `MainWindow/{Header,SourcePane,TargetPane,Footer}.qml`, `Settings/{SettingsWindow,SettingsSectionNav,RuntimeSection,RuntimeTab,RuntimeTabInternal,RuntimeTabExternal,ModelsSection,GlossariesSection,RequestTab,LaunchTab,InterfaceSection,UpdateVersionMenu}.qml`, `Setup/{SetupWizard,StepWelcome,StepHardware,StepExternal,StepCheck}.qml`.
- `resources/`: `resources.qrc`, `icons/placeholder.svg`, `profiles/models/{hy-mt3-1.8b,hy-mt3-7b,external-universal}.json`, `profiles/requests/translate-requests.json`, `i18n/gladtranslate_{en,ru}.ts`.
- `docs/`: `12-model-yandex-8b-wmt26.md`, `12-model-yandex-8b-wmt26.ru.md` (+ template profile in `docs/profiles/yandex-8b-wmt26.template.json` until HF upload is pinned).

---

### Task 1: Add SSE Streaming (`LlamaClient::postJsonStream`) to `GladLLM`

**Files:**
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/gladllm/LlamaClient.h`
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/gladllm/LlamaClient.cpp`
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/tests/mock_llama_server.cpp`
- Test: `/Users/gladskikh/Documents/GitHub/GladLLM/tests/test_llama_client.cpp`

**Interfaces:**
- Consumes: existing `gladllm::LlamaClient`, `gladllm::HttpResponse`, `gladllm::RequestJournal`.
- Produces:
  ```cpp
  namespace gladllm {
  using StreamChunkCallback = std::function<void(const QByteArray &dataPayload)>;
  // On LlamaClient:
  QFuture<HttpResponse> postJsonStream(const QUrl &url,
                                       const QByteArray &body,
                                       const QString &apiKey,
                                       const QString &modelId,
                                       int connectionTimeoutMs,
                                       int idleTimeoutMs,
                                       StreamChunkCallback onData);
  }
  ```

- [ ] **Step 1: Write failing streaming tests in `GladLLM/tests/test_llama_client.cpp`**

Add an in-process `SseTestServer` helper and five test slots covering:
- `streamReceivesAllChunksAndDone`: streams 3 `data: {"delta":"..."}` events + `data: [DONE]`; asserts `resp.success == true`, 3 payloads delivered in order, `[DONE]` not passed to `onData`, and `RequestJournal` records non-zero bytes and empty error.
- `streamSplitAcrossTcpChunks`: writes a multi-byte UTF-8 Cyrillic SSE line (`"Привет"`) split mid-character and mid-`"data: "` across 4 timed TCP writes; asserts exact UTF-8 payload delivered once without corruption.
- `streamIdleTimeoutResetsOnChunk`: server sends 3 chunks spaced 120 ms apart with `idleTimeoutMs = 250` (total 360 ms > 250 ms) → asserts `resp.success == true`; then server stalls 300 ms with `idleTimeoutMs = 150` → asserts `resp.success == false` with timeout error.
- `streamNon2xxJsonError`: HTTP 400 `application/json` `{"error":{"message":"bad model"}}` → asserts `resp.success == false`, `resp.error.contains("bad model")`, `onData` never called.
- `streamAbortCancelsActiveReply`: calls `client.abort()` after first chunk arrives → asserts `resp.success == false`, future finishes promptly (< 500 ms), second chunk never delivered.

- [ ] **Step 2: Run `test_llama_client` to verify failure**

Run: `cmake --build /Users/gladskikh/Documents/GitHub/GladLLM/build --target test_llama_client -j 8`
Expected: FAIL to compile (`postJsonStream` not declared on `LlamaClient`).

- [ ] **Step 3: Implement `LlamaClient::postJsonStream` in `GladLLM/gladllm/LlamaClient.{h,cpp}`**

- Declare `using StreamChunkCallback = std::function<void(const QByteArray &dataPayload)>;` and `postJsonStream(...)` in `LlamaClient.h`; keep `postJson(...)` untouched.
- Reuse the same two-phase connect (`QTcpSocket` connect probe → `startPostStream`) so `connectionTimeoutMs` and `abort()` behave identically to `postJson`.
- In `startPostStream`: set `Content-Type: application/json`, `Accept: text/event-stream`, optional `Authorization: Bearer`. On `readyRead`, enforce `kMaxResponseBytes`, reset the single-shot `idleTimeoutMs` timer, and if status is 2xx and `Content-Type` starts with `text/event-stream`, append to a per-request `QByteArray lineBuffer`, extract complete `\n`-terminated lines (stripping trailing `\r`), ignore empty lines and `:` comments, and for lines starting with `"data:"` strip `"data:"` + optional single space: if `"[DONE]"` set `doneSeen = true`, else invoke `onData(payload)`. For non-2xx or non-SSE responses, accumulate into `errorBody` and resolve with `extractServerError(errorBody)` on `finished`.
- Also add optional SSE response routes to `GladLLM/tests/mock_llama_server.cpp` (`/v1/chat/completions` and `/v1/completions` when request body contains `"stream":true`, honoring optional `--stream-chunks` / `--stream-delay-ms` flags) so host apps (`GladTranslate`) can integration-test streaming without writing a second mock server.

- [ ] **Step 4: Build and run `GladLLM` tests**

Run: `cmake --build /Users/gladskikh/Documents/GitHub/GladLLM/build -j 8 && ctest --test-dir /Users/gladskikh/Documents/GitHub/GladLLM/build -R test_llama_client --output-on-failure`
Expected: PASS (all existing + 5 new streaming tests).

- [ ] **Step 5: Commit in `GladLLM`**

```bash
git -C /Users/gladskikh/Documents/GitHub/GladLLM add gladllm/LlamaClient.h gladllm/LlamaClient.cpp tests/mock_llama_server.cpp tests/test_llama_client.cpp
git -C /Users/gladskikh/Documents/GitHub/GladLLM commit -m "feat(client): add SSE streaming via LlamaClient::postJsonStream"
```

---

### Task 2: Add Ranked Multi-Model Wizard Fallback to `GladLLM` and Release `v0.2.0`

**Files:**
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/gladllm/ModelDescriptor.h`
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/gladllm/KnownModels.h`
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/gladllm/KnownModels.cpp`
- Modify: `/Users/gladskikh/Documents/GitHub/GladLLM/gladllm/ModelInstaller.cpp`
- Test: `/Users/gladskikh/Documents/GitHub/GladLLM/tests/test_model_installer.cpp` (or dedicated test slot in existing installer/quant test file)

**Interfaces:**
- Consumes: `ModelQuantModel::rowFor()` (`vramBytes`, `size`, `installed`, `id`).
- Produces:
  - `ModelTaskBinding::defaultRank` (`int defaultRank = 0;`)
  - `QStringList KnownModels::defaultIdsForTask(const QString &task) const`
  - Updated `ModelInstaller::defaultTaskChoices(qint64 budgetBytes = -1)` using `defaultIdsForTask(task)` and `vramBytes > 0 ? vramBytes : size`.

- [ ] **Step 1: Write failing tests for ranked multi-model fallback in `GladLLM`**

Add test cases verifying:
- `defaultIdsForTaskOrdersByRankAndPreservesLegacyIsDefault`: model A (`isDefault=true, defaultRank=0`) returns `["A"]`; model B (`defaultRank=2`) + model C (`defaultRank=1`) returns `["C", "B"]`.
- `defaultTaskChoicesFallsBackToLighterModelWhenVramExceedsBudget`: `big` (`defaultRank=1`, Q4 file 5 GB, `vramBytes` 7.2 GB via `memory` card) and `small` (`defaultRank=2`, Q4 file 1.5 GB, `vramBytes` 2.2 GB):
  - With `budgetBytes = 8 GiB` → picks `big`.
  - With `budgetBytes = 6 GiB` (file fits, `vramBytes` does not) → falls back to `small`.
  - With `budgetBytes = 1 GiB` (nothing fits) → picks smallest quant of `small`.
  - When `small` is already installed and fits `budgetBytes = 6 GiB` → picks installed `small`.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build /Users/gladskikh/Documents/GitHub/GladLLM/build -j 8 && ctest --test-dir /Users/gladskikh/Documents/GitHub/GladLLM/build -R "test_model_installer|test_known_models" --output-on-failure`
Expected: FAIL to compile (`defaultRank` / `defaultIdsForTask` missing).

- [ ] **Step 3: Implement `defaultRank`, `defaultIdsForTask`, and `vramBytes`-aware `defaultTaskChoices`**

- Add `int defaultRank = 0;` to `ModelTaskBinding` in `ModelDescriptor.h`.
- Implement `KnownModels::defaultIdsForTask(const QString &task) const`: collect models with binding for `task` where `defaultRank > 0` or `isDefault == true` (treating `isDefault && defaultRank == 0` as effective rank `1`), sort stably by effective rank ascending; if empty, fall back to `{defaultIdForTask(task)}` if non-empty.
- In `ModelInstaller::defaultTaskChoices(qint64 budgetBytes)`: define `footprint(q) = q.vramBytes > 0 ? q.vramBytes : q.size`; walk `candidates = m_models.defaultIdsForTask(task)`:
  1. First installed quant across candidates where `footprint <= budget`.
  2. First installed quant across candidates (any size).
  3. First downloadable quant across candidates where `footprint <= budget`.
  4. Last quant of the last candidate in `candidates`.

- [ ] **Step 4: Run full `GladLLM` verification AND `GladOCR` regression verification**

Run:
```bash
/Users/gladskikh/Documents/GitHub/GladLLM/scripts/check.sh
cmake --build /Users/gladskikh/Documents/GitHub/GladOCR/build -j 8 && ctest --test-dir /Users/gladskikh/Documents/GitHub/GladOCR/build --output-on-failure
```
Expected: ALL `GladLLM` tests (32+ targets) pass, clang-format clean, AND all 104 `GladOCR` tests remain green.

- [ ] **Step 5: Commit and tag `v0.2.0` in `GladLLM`**

```bash
git -C /Users/gladskikh/Documents/GitHub/GladLLM add gladllm/ModelDescriptor.h gladllm/KnownModels.h gladllm/KnownModels.cpp gladllm/ModelInstaller.cpp tests/
git -C /Users/gladskikh/Documents/GitHub/GladLLM commit -m "feat(models): add defaultRank multi-model fallback and vramBytes budget check"
git -C /Users/gladskikh/Documents/GitHub/GladLLM tag -a v0.2.0 -m "GladLLM v0.2.0: SSE streaming and ranked wizard fallback"
```

---

### Task 3: Initialize `GladTranslate` CMake Skeleton, `extern/gladllm` Submodule, and Tooling

**Files:**
- Create: `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `.clang-format`, `.qmllint.ini`, `scripts/check.sh`
- Create: `src/CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/testsettings.h`
- Create: `resources/resources.qrc`, `resources/icons/placeholder.svg`
- Submodule: `extern/gladllm` (pinned to `v0.2.0` from `GladLLM`)

**Interfaces:**
- Produces: top-level CMake project `GladTranslate` (C++20, `-Wall -Wextra` / `/W4`), Qt 6.10 (`Core Gui Widgets Network Concurrent Quick QuickControls2 Qml Test LinguistTools`, **no** `WebEngineQuick`), `gladllm` target via `add_subdirectory(extern/gladllm)`, directory-wide headless CTest `TIMEOUT` wrapper, and `TestSettingsIsolation` guard (`tests/testsettings.h`).

- [ ] **Step 1: Add `extern/gladllm` submodule and copy baseline build configs from `GladOCR`**

Add `extern/gladllm` submodule (pointing to `https://github.com/gladskikhda/GladLLM` or local repo checked out at `v0.2.0` — note: ensure `git submodule status` resolves to the exact `v0.2.0` commit). Copy `.clang-format`, `.qmllint.ini`, and `vcpkg.json` (zlib manifest for Windows) from `GladOCR`; adapt `CMakePresets.json` (`dev` macOS Unix Makefiles + `dev-win` MSVC 2022 Ninja), `CMakeLists.txt` (strip DjVu, PDF, WebEngine, Pandoc), `tests/testsettings.h`, and `scripts/check.sh` (configure/build/`ctest`/`clang-format`/`qmllint` + `gladllm` boundary check). Create a clean monochrome SVG placeholder icon at `resources/icons/placeholder.svg`.

- [ ] **Step 2: Add minimal smoke test `tests/test_smoke.cpp` and configure/build**

Create a 10-line `QTest` smoke target in `tests/CMakeLists.txt` linking `gladllm` (verifying `gladllm::TaskRegistry` links cleanly and `extern/gladllm` tests are registered in CTest).
Run:
```bash
cmake --preset dev
cmake --build build -j 8
ctest --test-dir build --output-on-failure
```
Expected: Configures cleanly with Qt 6.10.3 on macOS, builds `gladllm` + tests, and `ctest` passes (32+ `gladllm` tests + `test_smoke`).

- [ ] **Step 3: Commit skeleton**

```bash
git add CMakeLists.txt CMakePresets.json vcpkg.json .clang-format .qmllint.ini .gitmodules extern/gladllm scripts/check.sh src/CMakeLists.txt tests/ resources/
git commit -m "build: initialize GladTranslate CMake skeleton and gladllm v0.2.0 submodule"
```

---

### Task 4: Implement `gladtranslate_core` (Profiles, Languages, Glossary Matcher, TextChunker)

**Files:**
- Create: `src/core/ValueParsing.{h,cpp}`, `src/core/RequestProfile.{h,cpp}` (ported from `GladOCR`, namespace `gladtranslate`)
- Create: `src/core/LanguageCatalog.{h,cpp}`
- Create: `src/core/Glossary.{h,cpp}`
- Create: `src/core/TextChunker.{h,cpp}`
- Create: `src/core/ModelProfiles.{h,cpp}`
- Create: `src/core/TranslationRequest.h`, `src/core/TranslationResult.h`
- Modify: `src/CMakeLists.txt`, `tests/CMakeLists.txt`
- Test: `tests/test_text_chunker.cpp`, `tests/test_glossary.cpp`, `tests/test_model_profiles.cpp`

**Interfaces:**
- Consumes: `gladllm::LaunchParameter`.
- Produces (all in `namespace gladtranslate`):
  - `struct TextChunk { QString text; QString trailingSeparator; };`
    `QList<TextChunk> TextChunker::split(const QString &input, int maxChunkChars);`
    `int TextChunker::estimateTokens(const QString &text);`
  - `struct GlossaryEntry { QString source; QString target; QString note; };`
    `struct Glossary { QString id; QString name; QList<GlossaryEntry> entries; QList<GlossaryEntry> matchForText(const QString &text) const; static QList<GlossaryEntry> parseDelimited(const QString &content, QChar sep); static QString toDelimited(const QList<GlossaryEntry> &entries, QChar sep); };`
  - `struct LanguageInfo { QString code; QString englishName; QString russianName; };`
    `LanguageCatalog::nameFor(const QString &code, const QString &uiLang)`, `englishNameFor(code)`.
  - `ModelProfiles::Profile` (envelope matching `GladOCR`: `files`, `memory`, `provenance`, `externalOnly`, `roles["translate"]`) where `ModelProfiles::TranslateRole` exposes: `alias`, `isDefault`, `defaultRank`, `wireProtocol` (`"chat"` | `"completion"`), `endpoint`, `maxOutput`, `maxContextTokens`, `visionSupported`, `autoDetectSource`, `languageMode` (`"list"` | `"pairs"`), `languageCodes`, `languagePairs` (`QList<QPair<QString,QString>>`), `targetHeaders` (`QHash<QString,QString>`), `stylesSupported`, `styles` (`QList<StylePreset>`), `glossarySupported`, `glossaryHeader`/`entryTemplate`/`separator`/`footer`, `systemPrompt`, `userPrompt`, `userPromptWithSource`, `completionPrompt`, `launch`, `request`.
  - `ModelProfiles::loadMerged(const QString &builtInDir, const QString &userDir, QStringList &warnings)` + capability helpers (`sourceLanguagesFor`, `targetLanguagesFor(sourceCode)`, `canSwap(sourceCode, targetCode)`).
  - `struct TranslationRequest { QString sourceText; QString sourceLang; QString targetLang; QString styleId; QList<GlossaryEntry> matchedGlossary; QString modelId; QList<RequestParameter> parameters; };`
  - `struct TranslationResult { bool ok = false; bool cancelled = false; QString text; QString error; };`

- [ ] **Step 1: Write failing unit tests (`test_text_chunker`, `test_glossary`, `test_model_profiles`)**

Assertions to include:
- `test_text_chunker`:
  - `shortTextStaysSingleChunk`: input under budget returns 1 chunk with exact text.
  - `splitsAtParagraphsPreservingSeparators`: concatenating `c.text + c.trailingSeparator` equals original input verbatim.
  - `neverSplitsInsideFencedCodeBlock`: ` ```cpp\n...\n\n...\n``` ` stays in one chunk even with blank lines inside the fence.
  - `oversizedParagraphAndUnclosedFence` *(Review Focus #2)*: a 10,000-char single paragraph splits at sentence boundaries under budget without hanging; an unclosed ` ``` ` fence terminates cleanly and loses zero characters on reconstruction.
- `test_glossary`:
  - `wordBoundaryAndCjkMatching` *(Review Focus #3)*: `"art" -> "искусство"` does NOT match `"The article is ready"` but DOES match `"Modern Art."` (case-insensitive); `"API"` matches `"call API,"`; CJK term `"大模型"` matches inside `"本地大模型翻译"` as substring.
  - `parseDelimitedHandlesUtf8BomQuotesAndEmptyLines`: TSV and CSV round-trip with 2 and 3 columns.
- `test_model_profiles`:
  - `loadsChatListAndCompletionPairsProfiles`: parses both `hy-mt3` style (`mode: "list"`, `autoDetectSource: true`, styles + glossary) and `yandex-8b-wmt26` style (`mode: "pairs"`, `pairs: [["en","ru"],["en","be"]]`, `autoDetectSource: false`, `canSwap("en","ru") == false`, `targetHeaders`).
  - `corruptUserProfileDoesNotBreakBuiltIn` *(Review Focus #3)*: invalid JSON file in `userDir` appends a non-empty warning to `warnings` while valid built-in profiles still load; a valid user JSON with matching `id` overrides built-in.

- [ ] **Step 2: Run new core tests to verify failure**

Run: `cmake --build build --target test_text_chunker test_glossary test_model_profiles -j 8`
Expected: FAIL (headers/sources do not exist yet).

- [ ] **Step 3: Implement `gladtranslate_core` target and classes**

- Wire `gladtranslate_core` static library in `src/CMakeLists.txt` linking `gladllm` + `Qt6::Core`.
- Implement `TextChunker`: scan lines tracking active fence (` ``` ` or `~~~`, matching length/char), group into atomic blocks (paragraphs outside fences, whole fenced blocks inside fences), pack blocks into chunks up to `maxChunkChars` (derived by callers from `min(maxOutput, maxContextTokens / 3) * 3` chars), falling back to sentence-boundary split (then hard split) only for single blocks exceeding `maxChunkChars`.
- Implement `Glossary::matchForText`: for entries containing CJK codepoints use case-insensitive substring check; otherwise compile/check Unicode letter/digit boundary (`\b`-equivalent using `QChar::isLetterOrNumber()`).
- Implement `ModelProfiles` JSON parser supporting both `roles.translate` schema and `GladOCR`-compatible `files`/`memory`/`provenance` sections.

- [ ] **Step 4: Build and run core unit tests**

Run: `cmake --build build -j 8 && ctest --test-dir build -R "test_text_chunker|test_glossary|test_model_profiles" --output-on-failure`
Expected: PASS (all 3 test binaries green).

- [ ] **Step 5: Commit `gladtranslate_core`**

```bash
git add src/CMakeLists.txt src/core/ tests/CMakeLists.txt tests/test_text_chunker.cpp tests/test_glossary.cpp tests/test_model_profiles.cpp
git commit -m "feat(core): add ModelProfiles, LanguageCatalog, Glossary, and Markdown-safe TextChunker"
```

---

### Task 5: Implement `gladtranslate_config` (Settings, Secrets, Request Profiles, Glossaries)

**Files:**
- Create: `src/config/SecretStore.{h,cpp}`, `src/config/SecretStore_{mac,win,linux}.cpp` (ported from `GladOCR`, service name `"GladTranslate"`)
- Create: `src/config/SettingsStore.{h,cpp}`
- Create: `src/config/RequestProfileStore.{h,cpp}`, `src/config/RequestParametersModel.{h,cpp}`, `src/config/RequestProfileListModel.{h,cpp}` (ported & simplified for single task `translate`)
- Create: `src/config/GlossaryStore.{h,cpp}`, `src/config/GlossaryListModel.{h,cpp}`
- Modify: `src/CMakeLists.txt`, `tests/CMakeLists.txt`
- Test: `tests/test_settings_store.cpp`, `tests/test_glossary_store.cpp`

**Interfaces:**
- Consumes: `gladtranslate_core` (`ModelProfiles`, `Glossary`, `RequestProfile`).
- Produces (`namespace gladtranslate`):
  - `SecretStore`: `read(kind, account) -> ReadResult{Status, QString}`, `write(...)`, `remove(...)`.
  - `SettingsStore` (`QObject`, exposed to QML as `Settings`): single-task `"translate"` getters/setters (`runtimeMode`, `modelPath`, `modelId`, `externalUrl`, `externalModel`), runtime/launch/hf/ui keys mirroring `GladOCR`, plus translation UI persistence (`sourceLang`, `targetLang`, `styleId`, `glossaryId`), and `setApiKey` / `setHfToken` writing strictly through `SecretStore` (with in-memory fallback + status signal if OS store refuses).
  - `GlossaryStore` (`QObject`, exposed to QML as `Glossaries`): `createGlossary(name)`, `renameGlossary(id, name)`, `deleteGlossary(id)`, `updateEntries(id, entries)`, `importFile(id, fileUrl)`, `exportFile(id, fileUrl)`, `findById(id) -> std::optional<Glossary>`, `listModel() -> GlossaryListModel*`. Persists UTF-8 JSON under `<storageDir>/<id>.json` (default `QStandardPaths::AppDataLocation/glossaries`).

- [ ] **Step 1: Write failing tests (`test_settings_store`, `test_glossary_store`)**

Assertions:
- `test_settings_store` (with `TestSettingsIsolation m_settingsIsolation;` as **first** member!):
  - Persists and reloads `runtimeMode`, `modelId`, `sourceLang`, `targetLang`, `styleId`, `glossaryId`, `themeMode`, `language`.
  - Writing an API key never writes any key material into the underlying `QSettings` INI file (`!iniContent.contains("sk-secret-test")`).
- `test_glossary_store` (using `QTemporaryDir`):
  - Creates, updates entries, reloads from disk in a fresh `GlossaryStore`, renames, deletes, and imports/exports TSV and CSV cleanly.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --target test_settings_store test_glossary_store -j 8`
Expected: FAIL (target/files missing).

- [ ] **Step 3: Implement `gladtranslate_config` target**

- Wire `gladtranslate_config` static library in `src/CMakeLists.txt` linking `gladtranslate_core` + OS secret libraries (`-framework Security` on macOS, `advapi32` on Windows, `libsecret` / fallback on Linux, matching `GladOCR/src/CMakeLists.txt`).
- Port `SecretStore*` with GladTranslate Keychain/Credential service identity.
- Implement `SettingsStore` (`org: "gladtranslate"`, `app: "GladTranslate"`), `RequestProfileStore`, and `GlossaryStore` + `GlossaryListModel`.

- [ ] **Step 4: Build and run config tests**

Run: `cmake --build build -j 8 && ctest --test-dir build -R "test_settings_store|test_glossary_store" --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Commit `gladtranslate_config`**

```bash
git add src/CMakeLists.txt src/config/ tests/CMakeLists.txt tests/test_settings_store.cpp tests/test_glossary_store.cpp
git commit -m "feat(config): add SettingsStore, OS SecretStore, RequestProfileStore, and GlossaryStore"
```

---

### Task 6: Implement `gladtranslate_models` (`ChatTranslationModel` & `CompletionTranslationModel`)

**Files:**
- Create: `src/models/TranslationModel.{h,cpp}`
- Create: `src/models/ChatTranslationModel.{h,cpp}`
- Create: `src/models/CompletionTranslationModel.{h,cpp}`
- Modify: `src/CMakeLists.txt`, `tests/CMakeLists.txt`
- Test: `tests/test_translation_models.cpp`

**Interfaces:**
- Consumes: `gladllm::LlamaClient`, `gladllm::ConnectionConfig`, `gladtranslate_core` (`ModelProfiles`, `LanguageCatalog`, `TranslationRequest`, `TranslationResult`).
- Produces (`namespace gladtranslate`):
  - `class TranslationModel`:
    - `static std::unique_ptr<TranslationModel> create(const ModelProfiles::Profile &profile);`
    - `using DeltaCallback = std::function<void(const QString &delta)>;`
    - `QFuture<TranslationResult> translateStream(const TranslationRequest &req, const gladllm::ConnectionConfig &conn, DeltaCallback onDelta);`
    - `void abort();`
    - `virtual QByteArray buildRequestBody(const TranslationRequest &req, bool stream) const = 0;`
    - `virtual QString parseStreamDelta(const QByteArray &sseData) const = 0;`
    - `virtual QString endpointPath() const = 0;`

- [ ] **Step 1: Write failing tests in `tests/test_translation_models.cpp`**

Assertions:
- `chatModelRendersHyMt3PromptWithGlossaryAndStyle`: verifies `buildRequestBody(req, true)` targets `/v1/chat/completions`, omits `system` message when profile `systemPrompt` is empty, renders `Refer to the following translation:\n...`, style line, and `Translate the following text into Russian...`, sets `"stream": true`, and merges request parameters.
- `chatModelStreamsDeltasAndStripsThinkTags`: against a local SSE `QTcpServer`, streams `<think>plan</think>Привет, мир!` across multiple `choices[0].delta.content` chunks → asserts `onDelta` and final `result.text` yield `"Привет, мир!"` with zero `<think>` leak.
- `completionModelRendersYandexWmt26PromptAndStreams`: for a `yandex-8b-wmt26` fixture profile (`wireProtocol: "completion"`, `endpoint: "/v1/completions"`, `styleId: "software"`), asserts `buildRequestBody` sends `"prompt": "<software_directive>\nТекст для перевода на русский:\n<source>"`, `"stream": true`, no `messages` array, and parses `choices[0].text` SSE chunks cleanly.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --target test_translation_models -j 8`
Expected: FAIL.

- [ ] **Step 3: Implement `gladtranslate_models`**

- Wire `gladtranslate_models` static library linking `gladtranslate_config` (`gladtranslate_core` + `gladllm`).
- Implement `TranslationModel::translateStream` using `gladllm::LlamaClient::postJsonStream(...)`, routing each SSE payload through `parseStreamDelta` and a small stateful `<think>...</think>` filter before invoking `onDelta` and accumulating `result.text`.
- Implement `ChatTranslationModel` (formats `{glossary_block}`, `{style_block}`, `{source_lang}`, `{target_lang}`, `{source_text}` into OpenAI `messages`) and `CompletionTranslationModel` (formats `{style_block}`, `{target_header}`, `{source_text}` into `/v1/completions` `prompt`).

- [ ] **Step 4: Build and run model tests**

Run: `cmake --build build -j 8 && ctest --test-dir build -R test_translation_models --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Commit `gladtranslate_models`**

```bash
git add src/CMakeLists.txt src/models/ tests/CMakeLists.txt tests/test_translation_models.cpp
git commit -m "feat(models): add ChatTranslationModel and CompletionTranslationModel with SSE streaming"
```

---

### Task 7: Implement `gladtranslate_runtime` (Wiring `GladLLM` for Task `"translate"`)

**Files:**
- Create: `src/runtime/RuntimeSettingsAdapter.{h,cpp}`
- Create: `src/runtime/ModelDescriptors.{h,cpp}`
- Create: `src/runtime/RuntimeHost.{h,cpp}`
- Create: `src/runtime/SelfTestController.{h,cpp}`
- Create: `src/runtime/RuntimeLog.{h,cpp}`
- Create: `src/runtime/LogDocumentSync.{h,cpp}`
- Modify: `src/CMakeLists.txt`, `tests/CMakeLists.txt`
- Test: `tests/test_runtime_host.cpp`

**Interfaces:**
- Consumes: `gladllm` (`RuntimeSettings`, `TaskRegistry`, `KnownModels`, `InstalledState`, `LaunchProfileStore`, `RuntimeController`, `RuntimeInstaller`, `ModelInstaller`, `ConnectionProbe`, `HardwareInfo`, `SingleInstanceGuard`), `gladtranslate_config` (`SettingsStore`, `SecretStore`), `gladtranslate_models` (`TranslationModel`).
- Produces (`namespace gladtranslate`):
  - `RuntimeHost` owning all `gladllm` services wired to single task `"translate"`, `SecretProvider` hooked to `SecretStore`, `ModelDescriptors` mapping `defaultRank`, `files`, `memory`, and `provenance`.
  - `SelfTestController` (QML singleton `SelfTest`): resolves connection via `ensureConnectionReady("translate")` and executes a single short `"Hello"` → Russian smoke translation via `TranslationModel`.
  - `RuntimeLog` & `LogDocumentSync` (ported from `GladOCR` for `ServerLogWindow.qml`).

- [ ] **Step 1: Write failing tests in `tests/test_runtime_host.cpp`**

With `TestSettingsIsolation m_settingsIsolation;` as first member:
- `registersSingleTranslateTaskAndMapsDefaultRank`: verifies `tasks.taskIds() == {"translate"}`, `tasks.defaultTask() == "translate"`, and `knownModels.defaultIdsForTask("translate")` returns `{"hy-mt3-7b", "hy-mt3-1.8b"}` from fixture profiles.
- `selfTestSucceedsAgainstMockServer`: points `RuntimeHost` at `mock_llama_server` (external/managed loopback), triggers `SelfTestController::run()`, asserts `state == Passed` and non-empty translated smoke output.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --target test_runtime_host -j 8`
Expected: FAIL.

- [ ] **Step 3: Implement `gladtranslate_runtime`**

- Wire `gladtranslate_runtime` linking `gladtranslate_models` + `gladtranslate_config` + `gladllm`.
- Port `RuntimeHost`, `RuntimeSettingsAdapter`, `ModelDescriptors` (explicitly forwarding `binding.defaultRank = role.defaultRank`), `SelfTestController`, `RuntimeLog`, `LogDocumentSync` from `GladOCR`, stripping multi-role OCR logic down to the single `"translate"` task.

- [ ] **Step 4: Build and run runtime tests**

Run: `cmake --build build -j 8 && ctest --test-dir build -R test_runtime_host --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Commit `gladtranslate_runtime`**

```bash
git add src/CMakeLists.txt src/runtime/ tests/CMakeLists.txt tests/test_runtime_host.cpp
git commit -m "feat(runtime): wire GladLLM services and SelfTestController for translate task"
```

---

### Task 8: Implement `gladtranslate_app` (`TranslationController`, `AppController`, `UiController`, `I18n`, `WindowPlacement`)

**Files:**
- Create: `src/app/TranslationController.{h,cpp}`
- Create: `src/app/AppController.{h,cpp}`
- Create: `src/app/UiController.{h,cpp}`, `src/app/I18n.{h,cpp}`, `src/app/WindowPlacement.{h,cpp}` (ported from `GladOCR`, loading `gladtranslate_ru.qm` + `:/gladllm/i18n/gladllm_ru.qm`)
- Modify: `src/CMakeLists.txt`, `tests/CMakeLists.txt`
- Test: `tests/test_app_controller.cpp`

**Interfaces:**
- Consumes: `gladtranslate_runtime` (`RuntimeHost`), `gladtranslate_models` (`TranslationModel`), `gladtranslate_config` (`SettingsStore`, `GlossaryStore`, `RequestProfileStore`), `gladtranslate_core` (`ModelProfiles`, `TextChunker`, `Glossary`, `LanguageCatalog`).
- Produces (`namespace gladtranslate`):
  - `AppController` (QML singleton `Controller`) with `Q_PROPERTY`s:
    - `sourceText`, `targetText`, `sourceFileName`, `busy`, `currentChunk`, `totalChunks`, `statusMessage`, `errorMessage`, `elapsedMs`
    - `sourceCharCount`, `sourceEstimatedTokens`
    - `activeModelId`, `activeModelTitle`, `sourceLanguages` (`QVariantList` of `{code, label}`), `targetLanguages`, `sourceLang`, `targetLang`, `canSwapLanguages`
    - `stylesSupported`, `styles` (`QVariantList` of `{id, label}`), `styleId`
    - `glossarySupported`, `glossaryId`
  - `Q_INVOKABLE` methods: `translate()`, `stop()`, `swapLanguages()`, `openFile(QUrl)`, `saveTranslation(QUrl)`, `clearSource()`, `copyTranslation()`, `pasteSource()`.

- [ ] **Step 1: Write failing tests in `tests/test_app_controller.cpp`**

With `TestSettingsIsolation m_settingsIsolation;` as first member:
- `doesNotAutoTranslateOnSourceChangeOrFileOpen`: setting `sourceText` or calling `openFile()` on a `.md` file loads text & `sourceFileName`, leaves `busy == false` and `targetText` empty; dropping unsupported `.pdf` sets non-blocking `errorMessage` and keeps existing `sourceText`.
- `switchModelCoercesUnsupportedPairAndOptions` *(Review Focus #4)*: starts on `hy-mt3-7b` (`auto → de`, `formal`, glossary `"g1"`), switches active model to `yandex-8b-wmt26` fixture → asserts `sourceLang == "en"`, `targetLang == "ru"`, `styleId == "default"`, `canSwapLanguages == false`, `glossarySupported == false`.
- `multiChunkStreamingAppendsAndReportsProgress`: sends a 2-paragraph document exceeding chunk budget to `mock_llama_server` (SSE mode) → asserts chunks run sequentially, `targetText` preserves paragraph separator between chunk 1 and chunk 2, `currentChunk == 2`, `totalChunks == 2`, `busy == false`, and `saveTranslation()` writes exact UTF-8 `.md`/`.txt`.
- `stopMidStreamPreservesPartialOutput` *(Review Focus #5)*: triggers 3-chunk translation against delayed SSE server, calls `stop()` after chunk 1 completes and first delta of chunk 2 arrives → asserts `busy` becomes `false` quickly, chunk 3 never starts, and `targetText` still contains chunk 1 + received prefix of chunk 2.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --target test_app_controller -j 8`
Expected: FAIL.

- [ ] **Step 3: Implement `gladtranslate_app`**

- Wire `gladtranslate_app` linking `gladtranslate_runtime` + `Qt6::Gui` (for clipboard/screen geometry).
- Implement `TranslationController`: splits text via `TextChunker::split(sourceText, chunkCharBudget(profile))`, calls `runtime.ensureConnectionReady("translate", ...)`, loops sequentially over chunks calling `Glossary::matchForText` and `TranslationModel::translateStream`, emits `chunkProgress(index, total)`, `deltaReceived(text)`, `chunkFinished(trailingSeparator)`, `finished(ok, cancelled, error)`. `stop()` cancels pending server start or aborts active model stream.
- Implement `AppController` binding active model changes to capability recomputation and clean language/style/glossary coercion.

- [ ] **Step 4: Build and run app tests**

Run: `cmake --build build -j 8 && ctest --test-dir build -R test_app_controller --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Commit `gladtranslate_app`**

```bash
git add src/CMakeLists.txt src/app/ tests/CMakeLists.txt tests/test_app_controller.cpp
git commit -m "feat(app): add TranslationController, AppController, UiController, and I18n"
```

---

### Task 9: Build Two-Pane Main Window UI (Variant A), `Theme.qml`, `Common/*`, and `main.cpp`

**Files:**
- Create: `src/main.cpp`
- Create: `src/qml/Theme.qml`, `src/qml/WindowSettings.qml`, `src/qml/ServerLogWindow.qml`
- Create: `src/qml/Common/*.qml` (ported from `GladOCR`, stripping OCR-only controls, module import `GladTranslate`)
- Create: `src/qml/Main.qml`
- Create: `src/qml/MainWindow/Header.qml`
- Create: `src/qml/MainWindow/SourcePane.qml`
- Create: `src/qml/MainWindow/TargetPane.qml`
- Create: `src/qml/MainWindow/Footer.qml`
- Create: `resources/profiles/models/external-universal.json`, `resources/profiles/requests/translate-requests.json`
- Modify: `src/CMakeLists.txt` (`qt_add_qml_module(gladtranslate URI GladTranslate ...)`), `resources/resources.qrc`

**Interfaces:**
- Consumes: QML singletons registered in `main.cpp` (`Controller`, `Settings`, `Glossaries`, `Runtime`, `RuntimeInstaller`, `ModelInstaller`, `SelfTest`, `RuntimeLog`, `UiController`, `I18n`, `RequestProfiles`).
- Produces: runnable `gladtranslate` desktop executable with Variant A layout matching approved mockup (`main-window-mockups.html`).

- [ ] **Step 1: Wire `gladtranslate` executable + QML module and port shared chrome**

- In `src/main.cpp`: call `gladllmInitResources()`, `gladllm::setApplicationName("GladTranslate")`, `gladllm::setManagedAlias("gladtranslate-local")`, set system font stack (per `GladOCR` ADR 293), set placeholder window icon (`:/icons/placeholder.svg`), instantiate `SettingsStore`, `GlossaryStore`, `RequestProfileStore`, `RuntimeHost`, `AppController`, `UiController`, `I18n`, register QML singletons, connect `aboutToQuit` to `RuntimeHost::shutdown()`, and load `qrc:/qt/qml/GladTranslate/Main.qml`.
- Port `Theme.qml` (dropping OCR overlay color tokens, keeping surface/text/status/spacing/px-ladder tokens), `Common/*`, `WindowSettings.qml`, `ServerLogWindow.qml`.
- Add weights-less `resources/profiles/models/external-universal.json` and `resources/profiles/requests/translate-requests.json` into `resources/resources.qrc` so the executable launches with a valid built-in profile immediately.

- [ ] **Step 2: Implement Variant A `Main.qml` and `MainWindow/{Header,SourcePane,TargetPane,Footer}.qml`**

- `Header.qml`: `File` group (`Open`, `Save translation`), model-driven group (active model indicator, `Style` `LLOComboBox` visible iff `Controller.stylesSupported`, `Glossary` `LLOComboBox` visible iff `Controller.glossarySupported` with `"No glossary"` at index 0), primary `Translate` / `Stop` button (`Ctrl+Return` / `Cmd+Return` shortcut), `Settings` button.
- `SourcePane.qml`: header strip (`Theme.panelMenuHeight`) with `From:` language `LLOComboBox` (disabled when only 1 source language), `Paste`, `Clear`, `SegmentedControl` (`Text (MD)` | `Preview`); body switches between editable `TextArea` (`PlainText`) and read-only `TextArea` (`TextEdit.MarkdownText`); bottom strip shows filename + char/token counts.
- `TargetPane.qml`: header strip (`Theme.panelMenuHeight`) with conditional swap button `⇄` (`visible: Controller.canSwapLanguages`), `To:` language `LLOComboBox`, `Copy`, `Save`, `SegmentedControl` (`Text (MD)` | `Preview`); body `TextArea` (`readOnly: Controller.busy`, editable immediately after finish/stop) or `TextEdit.MarkdownText` preview; bottom strip shows chunk progress / elapsed time.
- `Main.qml`: horizontal `SplitView` (`SourcePane` | `TargetPane`), full-window `DropArea` forwarding dropped `.txt`/`.md` URLs to `Controller.openFile(url)`, file open/save dialogs (`.txt`, `.md`), lazy `Loader`s for `SettingsWindow`, `SetupWizard`, and `ServerLogWindow`.
- `Footer.qml`: adapted from `GladOCR` for single task `"translate"` (server status dot, active model/VRAM readout, Start/Stop/Restart button, Server Log button, non-blocking error banner).

- [ ] **Step 3: Build executable and run `qmllint` + `ctest`**

Run:
```bash
cmake --build build -j 8
scripts/check.sh
```
Expected: `gladtranslate` compiles cleanly with zero warnings, `qmllint` reports zero errors on all QML files, and all CTest suites pass.

- [ ] **Step 4: Commit Main Window UI**

```bash
git add src/CMakeLists.txt src/main.cpp src/qml/
git commit -m "feat(ui): implement Variant A two-pane MainWindow, native Markdown preview, and Footer"
```

---

### Task 10: Port & Adapt Settings Window, Glossaries Editor, Setup Wizard, and i18n (EN/RU)

**Files:**
- Create: `src/qml/Settings/{SettingsWindow,SettingsSectionNav,RuntimeSection,RuntimeTab,RuntimeTabInternal,RuntimeTabExternal,ModelsSection,GlossariesSection,RequestTab,LaunchTab,InterfaceSection,UpdateVersionMenu}.qml`
- Create: `src/qml/Setup/{SetupWizard,StepWelcome,StepHardware,StepExternal,StepCheck}.qml`
- Create: `resources/i18n/gladtranslate_en.ts`, `resources/i18n/gladtranslate_ru.ts`
- Modify: `src/CMakeLists.txt` (`qt_add_lrelease` / translation resources), `src/qml/Main.qml` (wire first-run wizard trigger)

**Interfaces:**
- Consumes: `Settings`, `Glossaries`, `Runtime`, `RuntimeInstaller`, `ModelInstaller`, `SelfTest`, `RequestProfiles`, `UiController`, `I18n`.
- Produces: complete Settings window (5 sections, zero OCR sections), Glossaries CRUD/TSV/CSV UI, 4-step SetupWizard (calling `ModelInstaller.defaultTaskChoices()` for `hy-mt3-7b` → `hy-mt3-1.8b`), and complete Russian + English UI translations.

- [ ] **Step 1: Port Settings & SetupWizard QML from `GladOCR` and remove OCR tabs**

- Adapt `SettingsWindow.qml` + `SettingsSectionNav.qml` to 5 sections: Runtime (`RuntimeSection`), Models (`ModelsSection` for single task `"translate"` + installed files), Glossaries (`GlossariesSection`), Request Parameters (`RequestTab`), Interface (`InterfaceSection` + "Run Setup Wizard").
- Implement `GlossariesSection.qml`: glossary selector dropdown, `+ New` / `Rename` / `Import TSV/CSV` / `Export` / `Delete` actions, editable `ListView`/`TableView` of `(source, target, note)` rows with `+ Add row` and row delete.
- Adapt `SetupWizard.qml` and its 4 steps (`StepWelcome`, `StepHardware`, `StepExternal`, `StepCheck`) to `"translate"` and auto-launch on first run (`!Settings.setupCompleted`).

- [ ] **Step 2: Generate and populate English & Russian `.ts` translations**

Add `resources/i18n/gladtranslate_en.ts` and `resources/i18n/gladtranslate_ru.ts` covering all `qsTr`/`tr` strings in `GladTranslate`, compile via `qt_add_lrelease` into `:/i18n/gladtranslate_*.qm`, and verify `I18n` installs `:/gladllm/i18n/gladllm_ru.qm` alongside `:/i18n/gladtranslate_ru.qm`.

- [ ] **Step 3: Run full `scripts/check.sh` verification**

Run: `scripts/check.sh`
Expected: Build green, all unit tests pass, `clang-format` clean, `qmllint` zero errors across `Settings/` and `Setup/`.

- [ ] **Step 4: Commit Settings, Glossaries UI, SetupWizard, and i18n**

```bash
git add src/CMakeLists.txt src/qml/ resources/i18n/
git commit -m "feat(ui): add SettingsWindow, GlossariesSection, SetupWizard, and EN/RU translations"
```

---

### Task 11: Calibrate Starter Model Profiles, Add `Yandex-8B-WMT26` Conversion Tooling, and Run Live Smoke Test

**Files:**
- Create: `resources/profiles/models/hy-mt3-1.8b.json`
- Create: `resources/profiles/models/hy-mt3-7b.json`
- Create: `scripts/convert-hf-gguf.py` (ported from `GladOCR/scripts/convert-hf-gguf.py`)
- Create: `docs/12-model-yandex-8b-wmt26.md`, `docs/12-model-yandex-8b-wmt26.ru.md`
- Create: `docs/profiles/yandex-8b-wmt26.template.json` (ready template until owner publishes `gladskikh/Yandex-8B-WMT26-GGUF`)
- Modify: `resources/resources.qrc`, `docs/05-roadmap.md`, `docs/05-roadmap.ru.md`, `tests/test_model_profiles.cpp`

**Interfaces:**
- Produces: pinned built-in profiles loaded by `ModelProfiles::loadBuiltIn()` and validated by `test_model_profiles`.

- [ ] **Step 1: Add built-in profile validation test in `tests/test_model_profiles.cpp`**

Assert `ModelProfiles::loadBuiltIn()` loads `hy-mt3-7b` (`isDefault == true`, `defaultRank == 1`, non-empty pinned `revision`, every quant has 64-hex `sha256` and `sizeBytes > 0`, `memory.valid == true`), `hy-mt3-1.8b` (`defaultRank == 2`, pinned quants, `memory.valid == true`), and `external-universal` (`externalOnly == true`), and also parses `docs/profiles/yandex-8b-wmt26.template.json` with 4 exact `EN -> {ru,be,kk,hy}` pairs and 5 style options (`default`, `news`, `social`, `speech`, `software`).

- [ ] **Step 2: Fetch real HF commit SHAs, file sizes, SHA-256 hashes, and architecture `memory` cards for `tencent/Hy-MT3-1.8B-GGUF` and `tencent/Hy-MT3-7B-GGUF`**

Query the Hugging Face tree API for both official repos, populate `hy-mt3-1.8b.json`, `hy-mt3-7b.json`, `external-universal.json`, and `translate-requests.json` with accurate 102-language codes, prompt templates, sampling params (`temperature: 0.7`, `top_p: 0.6`, `top_k: 20`, `repeat_penalty: 1.05`, `ctx-size: 8192`), and architecture memory dimensions.

- [ ] **Step 3: Port `scripts/convert-hf-gguf.py` and write `Yandex-8B-WMT26` manual & template**

Port `GladOCR/scripts/convert-hf-gguf.py` into `scripts/convert-hf-gguf.py`; write `docs/12-model-yandex-8b-wmt26.md` + `.ru.md` documenting conversion (`scripts/convert-hf-gguf.py yandex/Yandex-8B-WMT26 --quants q8_0,q6_k,q5_k_m,q4_k_m --file-separator .`), mandatory `YandexGPT-5-Lite-8B License` + copyright notice redistribution requirements, uploading to `gladskikh/Yandex-8B-WMT26-GGUF`, and copying the pinned fragment into `resources/profiles/models/yandex-8b-wmt26.json`.

- [ ] **Step 4: Run full verification (`scripts/check.sh`) and update roadmap statuses**

Run: `scripts/check.sh`
Expected: ALL unit tests (including built-in profile integrity check), `clang-format`, and `qmllint` pass cleanly. Update `docs/05-roadmap.md` and `docs/05-roadmap.ru.md` with completed Stage 1–4 checkboxes (leaving the owner HF upload step clearly marked).

- [ ] **Step 5: Commit profiles and conversion tooling**

```bash
git add resources/ scripts/convert-hf-gguf.py docs/ tests/test_model_profiles.cpp
git commit -m "feat(profiles): add pinned Hy-MT3 profiles, external-universal, and Yandex-8B-WMT26 conversion guide"
```
