# 07. Глоссарий и архитектурные решения (ADR)

> English version: [07-glossary.md](07-glossary.md).

## Глоссарий

- **Чанк (фрагмент):** часть исходного текста, выровненная по границам абзацев
  и блоков Markdown, отправляемая одним потоковым запросом к LLM в пределах окна
  контекста.
- **Словарь терминов:** именованный список пар `(исходный термин, перевод,
  примечание)`, хранящийся в JSON-файле в `<AppDataLocation>/glossaries/`.
- **Управляемый рантайм:** локальный `llama-server`, устанавливаемый и
  контролируемый через `gladllm`.
- **Профиль модели:** JSON-файл с описанием весов, карточки памяти, возможностей
  (языки, стили, словарь, зрение), протокола и шаблонов промптов.
- **SSE-стриминг:** потоковая передача сгенерированных токенов (`stream: true`)
  через Server-Sent Events.

## Журнал архитектурных решений (ADR)

- **ADR 1 — Слоистая CMake-архитектура по образцу `GladOCR`:** жёсткие
  статические таргеты (`gladllm` → `core` → `config` → `models` → `runtime` →
  `app` → исполняемый файл) и подключение `gladllm` как git-подмодуля
  `extern/gladllm`.
- **ADR 2 — Нативный предпросмотр Markdown без `QtWebEngine`:** обе панели
  используют `TextEdit.MarkdownText` вместо Chromium (~200 МБ), KaTeX и Pandoc,
  сохраняя приложение лёгким и простым в сборке.
- **ADR 3 — Обратно совместимый SSE-стриминг в `GladLLM v0.2.0`:** новый метод
  `LlamaClient::postJsonStream(...)` со сбросом таймера неактивности на каждом
  чанке; существующий `postJson(...)` не изменяется, `GladOCR` не затрагивается.
- **ADR 4 — Приоритетный откат моделей мастера в `GladLLM v0.2.0`:** опциональное
  поле `ModelTaskBinding::defaultRank` и проверка по `vramBytes` в
  `ModelInstaller::defaultTaskChoices()` дают автоматический переход
  `hy-mt3-7b` (`rank 1`) → `hy-mt3-1.8b` (`rank 2`) без хардкода ID и без
  изменения поведения `GladOCR`.
- **ADR 5 — Только явный запуск перевода:** перевод стартует строго по кнопке
  «Перевести» (`Ctrl/Cmd+Enter`) и отменяется по «Стоп»; ввод и вставка текста
  никогда не запускают модель автоматически.
- **ADR 6 — Декларативные JSON-профили возможностей моделей:** языки/пары,
  автоопределение, стили, формат словаря, протокол (`chat`/`completion`) и
  промпты задаются в JSON-профилях (встроенных и пользовательских) и управляют
  контролами главного окна.
- **ADR 7 — Компоновка главного окна Вариант А:** селекторы языков находятся в
  шапках левой и правой панелей (`panelMenuHeight: 36`) с кнопкой обмена `⇄`;
  верхний тулбар содержит Файл, модель, Стиль, Словарь, Перевести/Стоп и
  Настройки.
- **ADR 8 — Фильтрация словаря на каждый чанк:** словари хранятся в JSON в
  `<AppDataLocation>/glossaries/`; в промпт попадают только термины,
  встретившиеся в текущем чанке.
- **ADR 9 — Конвертация и активация `Yandex-8B-WMT26`:** лицензия
  `YandexGPT-5-Lite-8B` разрешает распространение GGUF-производных с текстом
  лицензии и атрибуцией. Кванты `Q8_0` и `Q4_K_M` сконвертированы через
  `scripts/convert-hf-gguf.py` (`llama.cpp` `b13368`) и опубликованы в
  `gladskikh/Yandex-8B-WMT26-GGUF` (ревизия зафиксирована на
  `b55f1ff98a0eac84f1ecb40878fea42b9f29c85c` вместе с оригинальным `LICENSE`,
  атрибуцией из раздела III и хешами SHA-256 в
  `resources/profiles/models/yandex-8b-wmt26.json`).
  `CompletionTranslationModel` обрезает ведущие пробелы SentencePiece до
  первого видимого токена стрима (как `inference.py`).
- **ADR 10 — Прямой перевод изображений (без промежуточного OCR):**
  поддерживается ввод одного изображения за раз (PNG, JPEG, WebP, BMP через
  «Открыть», drag-and-drop, кнопку «Вставить» или `Ctrl/Cmd+V`), когда у
  активной модели указано `vision.supported: true` (`Index-Translate-2B/9B` с
  `mmproj`, а также `external-universal`). `ImageEncoder` применяет
  EXIF-ориентацию, уменьшает длинную сторону свыше 2048 px и кодирует PNG data
  URL (переход на JPEG q=90 при размере PNG > 2 МБ); `SourceImageProvider`
  отдаёт превью в `SourcePane.qml` из исполняемого таргета, оставляя
  `gladtranslate_app` без зависимости от `Qt6::Quick`. Отдельный шаг OCR не
  используется.
- **ADR 11 — Возобновляемое скачивание и очистка при закрытии (`GladLLM v0.3.0`):**
  `ModelInstallTransaction` сохраняет staging-каталог (`.part`, `.part.meta` и
  уже проверенные части/проекторы) при обрыве соединения и предоставляет
  `ModelInstaller::canResume` / `resumeInstall()`. `DownloadTask` повторяет
  оборванные `206`-ответы со сбросом backoff при наличии прогресса, допускает
  докачку по `Range` без строгого HTTP-валидатора при заданном `sha256`, а
  также обрабатывает `416` и полностью докачанный `.part`. При явной отмене,
  закрытии приложения или запуске после аварийного завершения (если свободен
  `install.lock`) недокачанные файлы удаляются.
- **ADR 12 — `PLaMo-3-Translate`, `Index-Translate` и `GladLLM v0.3.1`:**
  в `ModelProfiles` и `TranslationModel` добавлены общие декларативные поля:
  `prompts.completionWithSource`, `prompts.imageUser`,
  `prompts.imageUserWithSource`, плейсхолдеры `{source_code}` / `{target_code}`,
  фильтр `targetLangs` на пресетах стилей (японские стили `polite`/`plain`
  скрываются для остальных целевых языков) и `trimsLeadingWhitespace` (по
  умолчанию `true` для `completion` в JSON; явно `true` в `yandex-8b-wmt26` и
  `false` в `plamo-3-translate-{0.8b,2b,8b}`). `PLaMo-3-Translate` использует
  PFML3 напрямую через `/v1/completions`; `Index-Translate-{2B,9B}` (Qwen3.5 +
  `mmproj-Q8_0.gguf`, `minBuild: b8200`, `reasoning-budget: 0`) и
  `external-universal` используют мультимодальный OpenAI `image_url`.
  `ModelDescriptors` теперь задаёт `binding.wholePage = role.visionSupported`,
  чтобы `KnownModels::visionTokensFor()` учитывал `memory.visionTokens`. В
  `GladLLM v0.3.1` методы `ModelInstaller::setActiveModel` и
  `ModelInstallTransaction::finishInstall` вызывают
  `setProjectorPathForTask(task, e.mmprojPath)` безусловно, очищая устаревший
  `--mmproj` при переключении с vision-модели на текстовую.
- **ADR 13 — Переход на `GladLLM v0.4.0` и `OpenAiStream`:**
  `SecretStore`, `RequestProfile`, `RequestParametersModel`, `RuntimeLog`,
  `LogDocumentSync` и `defaultSecretProvider` вынесены в `gladllm` без
  дублирования; подключён `SingleInstanceGuard` и копирование DLL `zlib` на
  Windows. `TranslationModel` переведён на `gladllm::streamOpenAiCompletion`
  (`OpenAiStream`) и `gladllm::ThinkTagFilter`, локальный дубликат
  `ThinkTagFilter` и SSE-обвязка удалены. В `RuntimeSettingsAdapter` удалён
  `modelRecipeId()` и выполнен переход с `activateRepository(repo, task)` на
  `activateModel(modelId, task)` через `SettingsStore::selectModelProfileById`.
  Также `GladLLM v0.4.0` приносит `RuntimeError` (с псевдонимом
  `CheckFailure`), передачу `LLAMA_API_KEY` через переменную окружения,
  декомпозицию `RuntimeController` (`ServerDiagnostics`,
  `ExternalEndpointResolver`, `MemoryEstimateReport`), `ManagedServerPool`
  (один сервер по умолчанию, round-robin `slotId` при `--parallel > 1`),
  опциональные `GLADLLM_WITH_GUI` / `GLADLLM_WITH_QML` (`GladLLM::qml`), учёт
  типов KV-квантизации (`q8_0`/`q5_*`/`q4_*`/`bf16`), фильтрацию аргументов по
  `ServerCapabilities`, блокировку `ModelRegistry::load()` и по-классовые
  контексты переводов `gladllm::*`.
- **ADR 14 — Переход на `GladUI v0.1.0`:**
  Общая дизайн-система и контролы QML (`Theme`, `GladButton`, `GladLabel`,
  `GladCheckBox`, `GladRadioButton`, `GladComboBox`, `GladSpinBox`, `Icon`,
  `IconToolButton`, `DialogButtons`, `SegmentedControl`, `SecretKeyField`,
  `ParamsTableEditor`, `SettingsSurface`, `SettingsFooter`, `SettingsTabBar`,
  `SettingsSectionNav`, `OptionCheck`, `SliderNumberField`), 44 UI SVG-иконки
  Lucide, русские переводы контролов (`gladui::createTranslator`),
  `VisualDefaults` и `WindowPlacement` подключаются из git submodule
  `extern/gladui` (`https://github.com/gladskikhda/GladUI`, `v0.1.0`).
  Локальные дубликаты удалены, в `Main.qml` добавлены `Binding` для
  `Theme.dark` и `Theme.language` к `UiController`, а в `AGENTS.md` закреплены
  инварианты по токенам `Theme.qml`, контролам и цветам `GladUI`.
