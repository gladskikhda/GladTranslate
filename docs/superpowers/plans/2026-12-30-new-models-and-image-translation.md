# PLaMo-3-Translate, Index-Translate & Direct Image Translation Implementation Plan

> **For agentic workers:** Implement this plan task-by-task following TDD (write failing test → verify fail → implement → verify pass → commit). Keep both `GladLLM` and `GladTranslate` formatted with `clang-format` and verified with `scripts/check.sh`.

**Goal:** Add built-in support for 5 new translation models (`pfnet/plamo-3-translate-{0.8b,2b,8b}-GGUF` and `IndexTeam/Index-Translate-{2B,9B}-GGUF`) and implement direct single-image-to-text translation (Stage 5 roadmap) for vision-capable models (`Index-Translate-2B/9B` via `mmproj` and `External OpenAI-compatible`), including the root-cause `mmprojPath` reset fix in `GladLLM v0.3.1`.

**Architecture:** Extend `ModelProfiles` / `TranslationModel` declaratively (no per-model C++ subclasses): `PLaMo-3-Translate` uses PFML3 directly on `/v1/completions`, while `Index-Translate` and `external-universal` use OpenAI multimodal `/v1/chat/completions` (`image_url` base64). `AppController` manages single-image state (`ImageEncoder` for loading/EXIF-orienting/downscaling/encoding), `SourceImageProvider` (`QQuickImageProvider` in the executable layer, keeping `gladtranslate_app` free of `Qt6::Quick`) serves previews to `SourcePane.qml`, and `GladLLM v0.3.1` clears `projectorPathForTask` when switching to a text-only model.

**Tech Stack:** Qt 6.10, C++20, QML (`qt_add_qml_module`), CMake (`Unix Makefiles` on macOS with Qt at `~/Qt/6.10.3/macos`), `gladllm` submodule, QtTest + `mock_llama_server`.

**Spec:** `docs/superpowers/specs/2026-12-29-new-models-and-image-translation-design.md`

## Global Constraints
- Base stack stays Qt 6 / C++20 / QML / CMake. Never introduce `QtWebEngine`.
- Strict layered CMake boundaries (`gladllm` → `gladtranslate_core` → `gladtranslate_config` → `gladtranslate_models` → `gladtranslate_runtime` → `gladtranslate_app` → `gladtranslate`). Keep `gladllm` free of `Qt6::Qml`/`Qt6::Quick`/host headers, and keep `SourceImageProvider` in the `gladtranslate` executable target so `gladtranslate_app` stays free of `Qt6::Quick`.
- All model capabilities belong in JSON profiles (`resources/profiles/models/*.json`); never hardcode model IDs or prompt formats in C++/QML.
- Translation starts only on explicit user action (Translate button / `Ctrl/Cmd+Enter`), never automatically on paste/drop of text or images (ADR 5).
- UI sizes/colors/fonts in QML must use `Theme.*` from `src/qml/Theme.qml` (never hardcoded pixel sizes).
- Comments only when strictly necessary (explain *why*, never narrate *what*, no section banners).
- Any test constructing `SettingsStore` must declare `TestSettingsIsolation m_settingsIsolation;` as its first member.
- Do NOT push commits or tags to remote repositories (local commits/tags only unless user asks).
- Do NOT modify `mock_llama_server.cpp`'s default build string `b11928` (`GladLLM` tests assert `b11928`).

## Review Focus
1. **Vision → Text model switch with image loaded:** switching from `Index-Translate` to a text-only model (`Hy-MT3` / `PLaMo-3`) clears `projectorPathForTask` in `GladLLM`, keeps the image visible in `SourcePane`, sets `imageUnsupportedByActiveModel == true` and `hasTranslatableSource == false`, and refuses `translate()` with a clear error. (Pinned in Tasks 2 & 6.)
2. **`targetLangs`-scoped styles on `PLaMo-3` vs unscoped models:** switching `targetLang` from `ja` (`polite`) to `en` hides the style selector (`stylesSupported == false`) and omits `<|plamo:key|>form`; changing `targetLang` on a model without `targetLangs` constraints (like `Hy-MT3`) must NOT emit `modelCapabilitiesChanged` (existing test invariant). (Pinned in Tasks 3 & 6.)
3. **Corrupt, oversized (>20 MB), or EXIF-rotated images:** `ImageEncoder` honors EXIF orientation (`QImageReader::setAutoTransform(true)`), rejects files >20 MB or corrupt payloads without clearing existing source text/image, and smoothly downscales images with `max(w, h) > 2048` while falling back from PNG to JPEG q=90 when PNG exceeds 2 MB. (Pinned in Task 5 & 6.)
4. **Clipboard paste on text-only vs vision models:** `pasteSource()` loads clipboard images when `visionSupported`; on `!visionSupported`, falls back to clipboard text if both exist, or shows a clear error without clearing current source if clipboard contains only an image. (Pinned in Task 6.)
5. **Image translation with glossary & Stop:** image jobs bypass `TextChunker` (single chunk), pass up to 50 entries from the selected glossary if `glossarySupported`, and `stop()` aborts cleanly mid-stream. (Pinned in Task 6.)

---

### Task 1: Write and Commit Spec & Plan Documents
- [x] Create `docs/superpowers/specs/2026-12-29-new-models-and-image-translation-design.md`
- [x] Create `docs/superpowers/plans/2026-12-30-new-models-and-image-translation.md`
- [ ] Commit both docs.

### Task 2: Fix `mmprojPath` Reset in `GladLLM v0.3.1` and Update Submodule
- [ ] Write failing test `switchingFromVisionToTextModelClearsProjectorPath()` in `/Users/gladskikh/Documents/GitHub/GladLLM/tests/test_model_installer.cpp`.
- [ ] Build & run `test_model_installer` in `GladLLM` to verify failure.
- [ ] Fix `ModelInstaller.cpp` (`setActiveModel`) and `ModelInstallTransaction.cpp` (`finishInstall`) to call `setProjectorPathForTask` unconditionally.
- [ ] Format, build, and run full `GladLLM` verification suite.
- [ ] Commit & tag `v0.3.1` in `GladLLM`, fetch & checkout in `extern/gladllm`, commit submodule bump.

### Task 3: Extend `ModelProfiles`, `TranslationModel`, and `ModelDescriptors`
- [ ] Write failing tests in `tests/test_model_profiles.cpp`, `tests/test_translation_models.cpp`, `tests/test_runtime_host.cpp`.
- [ ] Build & verify failure.
- [ ] Implement extensions in `src/core/ModelProfiles.{h,cpp}`, `src/core/TranslationRequest.h`, `src/models/TranslationModel.{h,cpp}`, `src/models/ChatTranslationModel.cpp`, `src/models/CompletionTranslationModel.{h,cpp}`, `src/runtime/ModelDescriptors.cpp`.
- [ ] Format, build, run tests, commit.

### Task 4: Add the 5 New Model Profiles & Update `external-universal.json` / `yandex-8b-wmt26.json`
- [ ] Create `plamo-3-translate-{0.8b,2b,8b}.json` and `index-translate-{2b,9b}.json`.
- [ ] Update `external-universal.json` and `yandex-8b-wmt26.json`.
- [ ] Expand `tests/test_model_profiles.cpp` and `tests/test_translation_models.cpp`.
- [ ] Reconfigure CMake, build, run tests, commit.

### Task 5: `ImageEncoder` and `SourceImageProvider`
- [ ] Write failing tests in `tests/test_image_encoder.cpp` and register in `tests/CMakeLists.txt`.
- [ ] Implement `src/app/ImageEncoder.{h,cpp}`, `src/SourceImageProvider.{h,cpp}`, update `src/CMakeLists.txt` and `src/main.cpp`.
- [ ] Format, build, run `test_image_encoder`, commit.

### Task 6: `TranslationController` & `AppController` Image Translation & Target-Scoped Styles
- [ ] Write failing tests in `tests/test_app_controller.cpp`.
- [ ] Implement changes in `src/app/TranslationController.{h,cpp}` and `src/app/AppController.{h,cpp}`.
- [ ] Format, build, run `test_app_controller`, commit.

### Task 7: QML UI (`SourcePane.qml`, `Main.qml`, `Header.qml`) & EN/RU Translations
- [ ] Read `src/qml/Theme.qml`.
- [ ] Edit `SourcePane.qml`, `Main.qml`, `Header.qml`.
- [ ] Update `resources/i18n/gladtranslate_en.ts` and `gladtranslate_ru.ts`.
- [ ] Build & run `scripts/check.sh`, commit.

### Task 8: Documentation, ADR Updates & Final Full Verification
- [ ] Update `docs/07-glossary.md`/`.ru.md`, `docs/05-roadmap.md`/`.ru.md`, `README.md`/`.ru.md`.
- [ ] Run `scripts/check.sh` and inspect `git status` & `git log` in both repos.
- [ ] Commit docs.
