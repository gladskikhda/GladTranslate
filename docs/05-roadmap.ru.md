# 05. Дорожная карта разработки

Обозначения: ✅ готово · 🟡 в работе · ⬜ запланировано · ⏸ отложено (после MVP)

## Этап 0 — Документация и проектирование — ✅ ГОТОВО
- [x] Проектирование и утверждённая спецификация MVP (`docs/superpowers/specs/2026-12-25-gladtranslate-design.md`). ✅
- [x] Базовая документация: `README.md` / `README.ru.md`, `AGENTS.md`, `docs/01-overview.md`, `docs/03-architecture.md`, `docs/05-roadmap.md`, `docs/07-glossary.md`. ✅
- [x] Утверждение детального плана реализации MVP (`docs/superpowers/plans/2026-12-25-gladtranslate-mvp.md`). ✅

## Этап 1 — Расширение `GladLLM` до `v0.2.0` — ✅ ГОТОВО
- [x] Добавить обратно совместимый SSE-стриминг (`LlamaClient::postJsonStream`) со сбросом таймера неактивности, обработкой `[DONE]`, возвратом ошибок non-SSE, отменой (`abort`) и записью в `RequestJournal`. ✅
- [x] Добавить опциональный приоритет `ModelTaskBinding::defaultRank`, `KnownModels::defaultIdsForTask()` и проверку по `vramBytes` в `ModelInstaller::defaultTaskChoices()` для отката на более лёгкую модель. ✅
- [x] Расширить `mock_llama_server` и модульные тесты `GladLLM`; убедиться, что все тесты `GladLLM` и `GladOCR` зелёные; выпустить тег `v0.2.0`. ✅

## Этап 2 — Слои ядра, конфигурации, моделей, рантайма и логики `GladTranslate` — ✅ ГОТОВО
- [x] Каркас CMake (`CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `.clang-format`, `.qmllint.ini`, `scripts/check.sh`) и подключение подмодуля `extern/gladllm` (`v0.2.0`). ✅
- [x] `gladtranslate_core`: `ModelProfiles` (встроенные и пользовательские JSON-профили), `LanguageCatalog`, `Glossary` (подбор терминов для чанка), `TextChunker` (разбиение текста и Markdown без разрыва блоков кода), `TranslationRequest` / `TranslationResult`, `RequestProfile`, `ValueParsing` + тесты. ✅
- [x] `gladtranslate_config`: `SettingsStore` (одна задача `translate`, запоминание языков/стиля/словаря), `RequestProfileStore`, `RequestParametersModel`, `SecretStore` (macOS/Win/Linux), `GlossaryStore` (JSON-файлы + импорт/экспорт TSV/CSV) + тесты. ✅
- [x] `gladtranslate_models`: базовый `TranslationModel` и фабрика, `ChatTranslationModel` (`/v1/chat/completions` + парсер SSE delta), `CompletionTranslationModel` (`/v1/completions` + парсер SSE text для `Yandex-8B-WMT26`) + тесты. ✅
- [x] `gladtranslate_runtime`: `RuntimeHost`, `RuntimeSettingsAdapter`, `ModelDescriptors` (включая `defaultRank`), `SelfTestController`, `RuntimeLog`, `LogDocumentSync` + тесты. ✅
- [x] `gladtranslate_app`: `AppController`, `TranslationController` (поблочный потоковый запуск + Стоп), `UiController`, `I18n`, `WindowPlacement` + интеграционные тесты через `mock_llama_server`. ✅

## Этап 3 — Двухоконный UI, словари, настройки и мастер настройки — ✅ ГОТОВО
- [x] Перенос `Theme.qml`, `Common/*`, `WindowSettings.qml` и `ServerLogWindow.qml` из `GladOCR` (под модуль `GladTranslate`) + иконка-заглушка. ✅
- [x] Главное окно (Вариант А): `Header.qml` (Файл, модель, динамические Стиль и Словарь, Перевести/Стоп, Настройки), `SourcePane.qml` и `TargetPane.qml` (выбор языков в шапках панелей, обмен `⇄`, Вставить/Очистить/Копировать/Сохранить `.txt`/`.md`, `Текст (MD) | Просмотр` через `TextEdit.MarkdownText`, строка метаданных), drag-and-drop `.txt`/`.md`, `Footer.qml`. ✅
- [x] Адаптация `SettingsWindow.qml` (5 разделов: Среда выполнения, Модели, Словари терминов, Параметры запроса, Интерфейс) и `SetupWizard.qml` (4 шага с автоподбором `hy-mt3-7b` → `hy-mt3-1.8b`). ✅
- [x] Переводы интерфейса EN/RU (Qt Linguist `.ts` → `.qm`) + полная проверка `scripts/check.sh` (`clang-format` + `qmllint` + `ctest`). ✅

## Этап 4 — Стартовые профили моделей, калибровка и `Yandex-8B-WMT26` — 🟡 В РАБОТЕ
- [x] Фиксация ревизий/хешей и калибровка памяти для `hy-mt3-1.8b.json` (`defaultRank: 2`), `hy-mt3-7b.json` (`default: true, defaultRank: 1`) и `external-universal.json`. ✅
- [x] Перенос `scripts/convert-hf-gguf.py` и инструкция `docs/12-model-yandex-8b-wmt26.md` (+ `.ru.md`) с командами конвертации и требованиями `YandexGPT-5-Lite-8B License`. ✅
- [x] Конвертация `Yandex-8B-WMT26` (`Q8_0` и `Q4_K_M`) через `scripts/convert-hf-gguf.py`, локальная установка в `<AppDataLocation>/models/gladskikh__Yandex-8B-WMT26-GGUF/`, smoke-test через `llama-server /v1/completions` и активация `resources/profiles/models/yandex-8b-wmt26.json`. ✅
- [x] Проверка в приложении GladTranslate, публикация [`gladskikh/Yandex-8B-WMT26-GGUF`](https://huggingface.co/gladskikh/Yandex-8B-WMT26-GGUF) (с `LICENSE` и атрибуцией из раздела III) и фиксация `files.revision` / `provenance.published.revision` (`b55f1ff98a0eac84f1ecb40878fea42b9f29c85c`). ✅
- [ ] Живая проверка переводов (сырой текст, длинный `.md`, словари, стили, кнопка Стоп) на macOS.

## Этап 5 — Развитие после MVP — 🟡 В РАБОТЕ
- [x] **Прямой перевод с изображений (`mmproj` и external):** вставка/перетаскивание/открытие одного изображения в левой панели при активной модели с `vision.supported: true` (без промежуточного OCR); включено для `external-universal` и профилей `Index-Translate-2B/9B` (вместе с исправлением сброса проектора в `GladLLM v0.3.1`). ✅
- [x] **Дополнительные модели перевода (`PLaMo-3-Translate`):** добавлены закреплённые профили `plamo-3-translate-{0.8b,2b,8b}` (PFML3 через `/v1/completions`, нативный глоссарий и японские стили `polite`/`plain`). ✅
- [ ] **Другие vision-профили перевода:** проверить и добавить `TranslateGemma-4B/12B`, `Qwen3.5-4B/9B` и `Gemma 4 E4B/12B`.
- [ ] **Крупные модели (>8B):** проверка и добавление `Hy-MT3-30B-A3B` (MoE) и `ATH-MaaS/Qwen-MT-Lumen` (14.8B) при наличии подходящего железа.
- [ ] **Финальная иконка приложения** (замена заглушки на Windows/macOS/Linux).
- [ ] **Дистрибуция и CI:** установщики Windows/macOS/Linux, подпись бинарников, GitHub Actions.
