# 03. Architecture

> Русская версия: [03-architecture.ru.md](03-architecture.ru.md).

## CMake Layer Hierarchy

`GladTranslate` enforces strict layered CMake static-library boundaries
mirrored from `GladOCR`:

```
gladtranslate          (executable: main.cpp + resources + QML module GladTranslate)
  │
gladtranslate_app      AppController · TranslationController · UiController ·
  │                    I18n · WindowPlacement
gladtranslate_runtime  RuntimeHost · RuntimeSettingsAdapter · ModelDescriptors ·
  │                    SelfTestController · RuntimeLog · LogDocumentSync
gladtranslate_models   TranslationModel (base/factory) · ChatTranslationModel ·
  │                    CompletionTranslationModel
gladtranslate_config   SettingsStore · RequestProfileStore · RequestParametersModel ·
  │                    SecretStore · GlossaryStore · GlossaryListModel
gladtranslate_core     ModelProfiles · LanguageCatalog · Glossary · TextChunker ·
  │                    TranslationRequest · TranslationResult · RequestProfile ·
  │                    ValueParsing
gladllm                shared runtime submodule (extern/gladllm/, v0.2.0):
                       RuntimeController · RuntimeInstaller · ModelInstaller ·
                       LlamaClient (postJson + postJsonStream) · LlamaServerProcess ·
                       DownloadManager · ModelRegistry · ModelMemoryEstimator · ...
```

A layer may include headers only from the targets it links. `gladllm` links
only `Qt6::Core`, `Qt6::Gui`, `Qt6::Network`, `Qt6::Concurrent`, and
`ZLIB::ZLIB` — never `Qt6::Qml`, `Qt6::Quick`, or host headers.

## Key Abstractions

- **Single registered task (`"translate"`):** `RuntimeHost` registers one task
  with `gladllm::TaskRegistry` (`"translate"`, set as default). Settings live
  under `tasks/translate/*` (`runtimeMode`, `modelPath`, `modelId`,
  `externalUrl`, `externalModel`), while runtime/launch/UI groups follow
  `GladOCR` (`runtime/*`, `launch/*`, `hf/*`, `ui/*`, `translation/*`).
- **Declarative `ModelProfiles`:** loads built-in `:/profiles/models/*.json`
  and overlays `<AppDataLocation>/profiles/models/*.json`. Each profile
  declares `wireProtocol` (`chat` | `completion`), `languages` (`list` | `pairs`,
  `autoDetectSource`), `styles` presets, `glossary` formatting template,
  `prompts`, `launch`/`request` parameters, `memory` card, and `defaultRank`
  (`hy-mt3-7b` = 1 → `hy-mt3-1.8b` = 2).
- **`TranslationModel` adapters:**
  - `ChatTranslationModel` — builds OpenAI `/v1/chat/completions` JSON bodies
    with `stream: true` and parses `choices[0].delta.content` chunks.
  - `CompletionTranslationModel` — builds `/v1/completions` JSON bodies with
    `stream: true` (for raw-prompt models such as `Yandex-8B-WMT26`) and parses
    `choices[0].text` chunks.
- **`TextChunker` & `Glossary`:** splits long `.txt`/`.md` text along paragraph
  boundaries without breaking fenced code blocks (` ``` ` / `~~~`), preserving
  exact whitespace separators; `Glossary::matchForText()` injects only terms
  found in the current chunk.
- **Data flow:**

```
UI (Translate button / Ctrl+Enter)
  → AppController::translate()
    → TextChunker::split(sourceText, chunkBudget)
    → TranslationController
      → RuntimeController::ensureConnectionReady("translate")
      → for each chunk:
          Glossary::matchForText(chunk)
          → TranslationModel::translateStream(request, connection, onDelta)
            → gladllm::LlamaClient::postJsonStream(...)
      → streaming deltas appended to AppController::targetText
  → TargetPane updates live; Stop aborts connect or active SSE reply
```
