# Design: PLaMo-3-Translate, Index-Translate & Direct Image Translation

**Date:** 2026-12-29
**Status:** Approved

## Intent & Why
Add built-in support for five translation models — `pfnet/plamo-3-translate-{0.8b,2b,8b}-GGUF` and `IndexTeam/Index-Translate-{2B,9B}-GGUF` — and implement direct single-image-to-text translation (Stage 5 roadmap) for vision-capable models (`Index-Translate-2B/9B` via `mmproj`, plus `External OpenAI-compatible`).

## Goals
1. Add pinned, SHA-256-verified JSON model profiles for:
   - `plamo-3-translate-0.8b`, `plamo-3-translate-2b`, `plamo-3-translate-8b` (PFML3 over `/v1/completions`, 53 languages, glossary, Japanese plain/polite style).
   - `index-translate-2b`, `index-translate-9b` (Qwen3.5 chat + `mmproj-Q8_0.gguf`, `vision.supported: true`, greedy decoding with thinking disabled).
2. Enable `vision.supported: true` on `external-universal` with multimodal image prompts.
3. Implement direct single-image translation in `SourcePane` (PNG/JPEG/WebP/BMP via Open, drag-and-drop, Paste button, or `Ctrl/Cmd+V` clipboard image) without any intermediate OCR stage.
4. Fix `GladLLM` so switching from a vision (`mmproj`) model to a text-only model on the same task clears `projectorPathForTask` (`GladLLM v0.3.1`), keeping `GladLLM` and `GladOCR` tests green.

## Non-Goals & Anti-Goals
- Multi-image batches or mixed text+image prompts in one request.
- Intermediate OCR pipeline (ADR 10).
- Auto-translating immediately on paste/drop of an image (ADR 5).
- Hardcoding model IDs or prompt formats in C++/QML (Rule 4 / ADR 6).
- Changing Setup Wizard defaults (`hy-mt3-7b` rank 1 → `hy-mt3-1.8b` rank 2 remain defaults).
- Adding `QtWebEngine`.

## Constraints
- Qt 6.10 / C++20 / QML / CMake layered architecture (`gladllm` → `gladtranslate_core` → `gladtranslate_config` → `gladtranslate_models` → `gladtranslate_runtime` → `gladtranslate_app` → `gladtranslate`).
- Keep `gladllm` free of `Qt6::Qml`/`Qt6::Quick`/host headers; keep `SourceImageProvider` in the `gladtranslate` executable target so `gladtranslate_app` stays free of `Qt6::Quick`.
- Use `Theme.*` tokens for all QML sizes, fonts, and colors.
- Isolate `QSettings` in tests via `TestSettingsIsolation`.
- Maintain backward compatibility for `GladLLM` consumers (`GladOCR`).

## Approaches Considered & Chosen
1. **Model protocols:**
   - *Option A (Chosen):* Extend the declarative `ModelProfiles` schema + `ChatTranslationModel` / `CompletionTranslationModel` generically (no per-model C++ subclasses). PLaMo-3 uses PFML3 directly over `/v1/completions` (matching PFN's production recommendation and ADR 6); Index-Translate and `external-universal` use OpenAI multimodal `chat` (`image_url` base64).
   - *Option B (Rejected):* Route PLaMo-3 through `/v1/chat/completions` + embedded `chat_template.jinja`. Contradicts PFN's recommendation for app integration and relies on brittle Jinja validation.
2. **Stale `mmprojPath` reset:**
   - *Option 1 (Chosen):* Fix the root cause in `GladLLM v0.3.1` by calling `setProjectorPathForTask(task, e.mmprojPath)` unconditionally in `ModelInstaller::setActiveModel` and `ModelInstallTransaction::finishInstall`, then bump `extern/gladllm`.
   - *Option 2 (Rejected):* Work around it only inside `RuntimeSettingsAdapter::projectorPathForTask`, leaving stale paths in `QSettings` and `GladLLM` memory estimation.
3. **Image storage & preview:**
   - `AppController` owns the current `QImage` and serves it to `SourcePane.qml` through a mutex-protected `QQuickImageProvider` (`image://source/current?<rev>`), avoiding large base64 strings crossing QML.

## Component Design

### 1. `GladLLM v0.3.1`
- `gladllm/ModelInstaller.cpp::setActiveModel`: call `m_settings.setProjectorPathForTask(task, e.mmprojPath);` unconditionally (removing `if (!e.mmprojPath.isEmpty())`).
- `gladllm/ModelInstallTransaction.cpp::finishInstall`: call `m_settings.setProjectorPathForTask(m_pendingRole, e.mmprojPath);` unconditionally.
- Add unit test in `GladLLM/tests/test_model_installer.cpp` covering vision → text → vision switching on the same task.
- Verify `GladLLM` tests, tag `v0.3.1`, update `extern/gladllm` in `GladTranslate`.

### 2. Core, Models & Runtime (`gladtranslate_core`, `gladtranslate_models`, `gladtranslate_runtime`)
- `ModelProfiles::StylePreset`: optional `QStringList targetLangs` (`"targetLangs"` in JSON). When non-empty, preset applies only if `targetLang` matches case-insensitively.
- `ModelProfiles::TranslateRole`:
  - `QString completionPromptWithSource` (`prompts.completionWithSource`)
  - `QString imageUserPrompt` (`prompts.imageUser`)
  - `QString imageUserPromptWithSource` (`prompts.imageUserWithSource`)
  - `bool trimsLeadingWhitespace` (JSON `trimsLeadingWhitespace`; defaults to `wireProtocol == "completion"` when omitted).
- `TranslationRequest`: add `QString imageDataUrl`.
- `TranslationModel`:
  - `renderTemplate`: add `{source_code}` (lowercase `req.sourceLang`, empty if empty or `"auto"`) and `{target_code}` (lowercase `req.targetLang`).
  - `formatStyleBlock(styleId, targetLang)`: skip preset when non-empty `targetLangs` does not match `targetLang`.
- `CompletionTranslationModel`:
  - Select `completionPromptWithSource` when explicit non-`"auto"` `req.sourceLang` is given and template is non-empty.
  - `trimsLeadingWhitespace()` returns `m_role.trimsLeadingWhitespace`.
- `ChatTranslationModel`:
  - When `!req.imageDataUrl.isEmpty()`: select `imageUserPromptWithSource` / `imageUserPrompt` (fallback `userPrompt`), send `content` as `[{"type":"text","text":rendered},{"type":"image_url","image_url":{"url":req.imageDataUrl}}]`.
  - Treat `req.sourceLang == "auto"` same as empty when choosing `*WithSource` templates.
- `ModelDescriptors.cpp`: set `binding.wholePage = it.value().visionSupported;` so `gladllm::KnownModels::visionTokensFor()` honors `memory.visionTokens` for vision translation models.

### 3. Model Profiles (`resources/profiles/models/*.json`)
- `plamo-3-translate-{0.8b,2b,8b}.json`: `minBuild: "b11960"`, `PLaMo Community License`, pinned HF revisions, all GGUF quants with SHA-256 and sizes, architecture `memory` cards from HF `config.json`, `wireProtocol: "completion"`, `trimsLeadingWhitespace: false`, 53 languages (`autoDetectSource: true`), PFML3 glossary and prompts, `polite`/`plain` styles scoped to `targetLangs: ["ja"]`, `launch`: `ctx-size: 16384`, `parallel: 1`, `request`: `temperature: 0.0`, `max_tokens: 4096`, `stop: ["<|plamo:tag|>", "<|plamo:bos|>"]`.
- `index-translate-{2b,9b}.json`: `minBuild: "b8200"`, `Apache-2.0`, pinned HF revisions, quants `q8_0`, `q6_k`, `q4_k_m`, `q3_k_m` + `files.mmproj` (`mmproj-Q8_0.gguf`), Qwen3.5 `memory` cards (`nKvLayers = nLayer / 4`, `visionTokens: 2048`, `visionBytesPerToken: 110600`), `wireProtocol: "chat"`, `vision.supported: true`, `instTrans`-style glossary/styles, `imageUser`/`imageUserWithSource`, `launch`: `ctx-size: 16384`, `parallel: 1`, `jinja: null`, `reasoning-budget: 0`, `request`: `temperature: 0.0`, `max_tokens: 4096`.
- `external-universal.json`: `vision.supported: true` with `imageUser`/`imageUserWithSource`.
- `yandex-8b-wmt26.json`: explicit `"trimsLeadingWhitespace": true`.

### 4. App & UI (`gladtranslate_app`, `gladtranslate`, `qml`)
- `ImageEncoder`: `.png`/`.jpg`/`.jpeg`/`.webp`/`.bmp` (max 20 MB), EXIF auto-transform, smooth downscale if `max(w, h) > 2048`, PNG data URL with JPEG q=90 fallback when PNG > 2 MB.
- `SourceImageProvider`: `QQuickImageProvider(Image)` registered as `"source"` in `main.cpp`.
- `TranslationController::Job`: `imageDataUrl` bypasses `TextChunker` (single chunk) and passes up to 50 glossary entries when `glossarySupported`.
- `AppController`: image properties (`visionSupported`, `hasSourceImage`, `sourceImageUrl`, `sourceImageWidth`, `sourceImageHeight`, `sourceImageLabel`, `imageUnsupportedByActiveModel`), `clipboardHasImage()`, `pasteImageFromClipboard()`, `openFile` / `pasteSource` / `clearSource` / `translate`, and `targetLangs`-filtered styles (preserving the invariant that changing `targetLang` on unscoped models does not emit `modelCapabilitiesChanged`).
- `SourcePane.qml`, `Main.qml`, `Header.qml`: single-image preview (`PreserveAspectFit`, `cache: false`), hidden `Text (MD) | Preview` toggle in image mode, metadata strip (`label` + `W × H px`), inline warning banner when `imageUnsupportedByActiveModel`, `Ctrl/Cmd+V` image interception, adaptive `FileDialog`/`DropArea`/tooltips/window title.
- EN/RU `.ts` translations, ADR 10 update + ADR 12, roadmap, README.

## Default Engineering Calls
1. Reuse `GladLLM`'s calibrated Qwen3.5 vision constant (`visionBytesPerToken: 110600`, `visionTokens: 2048`) with `binding.wholePage = role.visionSupported` instead of downloading multi-GB weights for live calibration in this task.
2. Ship `q8_0`, `q6_k`, `q4_k_m`, `q3_k_m` (+ `mmproj-Q8_0.gguf`) for `Index-Translate-2B/9B`.
3. Downscale images > 2048 px on the long edge; PNG by default, JPEG q=90 if PNG > 2 MB.
4. Cap glossary entries passed with image jobs at 50.
5. Filter PLaMo-3 `polite`/`plain` styles by `targetLangs: ["ja"]` and hide the style combobox when only `default` applies.
