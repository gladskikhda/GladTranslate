# 03. Архитектура

> English version: [03-architecture.md](03-architecture.md).

## Иерархия CMake-слоёв

`GladTranslate` воспроизводит строгую слоистую архитектуру `GladOCR` на уровне
статических CMake-таргетов:

```
gladtranslate          (исполняемый файл: main.cpp + ресурсы + QML-модуль GladTranslate)
  │
gladtranslate_app      AppController · TranslationController · UiController ·
  │                    I18n · WindowPlacement
gladtranslate_runtime  RuntimeHost · RuntimeSettingsAdapter · ModelDescriptors ·
  │                    SelfTestController · RuntimeLog · LogDocumentSync
gladtranslate_models   TranslationModel (база/фабрика) · ChatTranslationModel ·
  │                    CompletionTranslationModel
gladtranslate_config   SettingsStore · RequestProfileStore · RequestParametersModel ·
  │                    SecretStore · GlossaryStore · GlossaryListModel
gladtranslate_core     ModelProfiles · LanguageCatalog · Glossary · TextChunker ·
  │                    TranslationRequest · TranslationResult · RequestProfile ·
  │                    ValueParsing
gladllm                общий подмодуль рантайма (extern/gladllm/, v0.2.0):
                       RuntimeController · RuntimeInstaller · ModelInstaller ·
                       LlamaClient (postJson + postJsonStream) · LlamaServerProcess ·
                       DownloadManager · ModelRegistry · ModelMemoryEstimator · ...
```

Каждый слой может подключать заголовки только тех таргетов, с которыми он
слинкован. `gladllm` линкует строго `Qt6::Core`, `Qt6::Gui`, `Qt6::Network`,
`Qt6::Concurrent` и `ZLIB::ZLIB` — без `Qt6::Qml`, `Qt6::Quick` и заголовков
приложения.

## Ключевые абстракции

- **Единственная задача (`"translate"`):** `RuntimeHost` регистрирует в
  `gladllm::TaskRegistry` одну задачу `translate` (по умолчанию). Настройки
  задачи хранятся в `tasks/translate/*`, остальные группы совпадают с
  `GladOCR` (`runtime/*`, `launch/*`, `hf/*`, `ui/*`, `translation/*`).
- **Декларативные `ModelProfiles`:** загружают встроенные
  `:profiles/models/*.json` и накладывают пользовательские
  `<AppDataLocation>/profiles/models/*.json`. Профиль задаёт `wireProtocol`
  (`chat` | `completion`), `languages` (`list` | `pairs`, `autoDetectSource`),
  пресеты `styles`, формат `glossary`, шаблоны `prompts`, параметры `launch` и
  `request`, карточку `memory` и `defaultRank` (`hy-mt3-7b` = 1 → `hy-mt3-1.8b`
  = 2).
- **Адаптеры `TranslationModel`:**
  - `ChatTranslationModel` — формирует запросы `/v1/chat/completions` с
    `stream: true` и разбирает SSE-фрагменты `choices[0].delta.content`.
  - `CompletionTranslationModel` — формирует `/v1/completions` с `stream: true`
    (для моделей без chat-шаблона вроде `Yandex-8B-WMT26`) и разбирает
    `choices[0].text`.
- **`TextChunker` и `Glossary`:** делят длинные `.txt`/`.md` по границам
  абзацев, не разрывая блоки кода (` ``` ` / `~~~`) и сохраняя точные
  разделители; `Glossary::matchForText()` передаёт в промпт только термины,
  встретившиеся в текущем чанке.
- **Поток данных:**

```
UI (кнопка «Перевести» / Ctrl+Enter)
  → AppController::translate()
    → TextChunker::split(sourceText, chunkBudget)
    → TranslationController
      → RuntimeController::ensureConnectionReady("translate")
      → для каждого чанка:
          Glossary::matchForText(chunk)
          → TranslationModel::translateStream(request, connection, onDelta)
            → gladllm::LlamaClient::postJsonStream(...)
      → приходящие токены сразу дописываются в AppController::targetText
  → TargetPane обновляется на лету; «Стоп» отменяет запуск или активный SSE-поток
```
