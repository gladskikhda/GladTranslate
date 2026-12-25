# 12. Руководство по модели: `Yandex-8B-WMT26`

[`yandex/Yandex-8B-WMT26`](https://huggingface.co/yandex/Yandex-8B-WMT26) — модель Яндекса для WMT26 (8B, архитектура Llama, дообучена из `yandex/YandexGPT-5-Lite-8B-pretrain`). Переводит с **английского на русский, белорусский, казахский и армянский** через сырой completion-протокол (`/v1/completions`) с жадным декодированием (`temperature: 0.0`).

Поскольку в официальном репозитории нет готовых GGUF-весов, в GladTranslate хранится шаблон профиля [`docs/profiles/yandex-8b-wmt26.template.json`](profiles/yandex-8b-wmt26.template.json), а не невалидный профиль с нулевыми хешами в `resources/profiles/models/`.

## Лицензия и требования к распространению

`Yandex-8B-WMT26` распространяется по лицензии **`YandexGPT-5-Lite-8B License`** (файл `LICENSE` в исходном репозитории).

Перед публикацией сконвертированных GGUF-весов на Hugging Face (например, `gladskikh/Yandex-8B-WMT26-GGUF`) **обязательно**:

1. Включить полный текст исходного файла **`LICENSE`** из `yandex/Yandex-8B-WMT26` в опубликованный репозиторий.
2. Сохранить уведомление об авторских правах и указать исходную модель (`yandex/Yandex-8B-WMT26`, базовая модель `yandex/YandexGPT-5-Lite-8B-pretrain`).
3. Явно отметить, что GGUF-файлы являются квантованными производными, сконвертированными с помощью `llama.cpp` через `scripts/convert-hf-gguf.py`.

## Конвертация

Запуск из корня репозитория:

```sh
scripts/convert-hf-gguf.py yandex/Yandex-8B-WMT26 \
  --revision ea92fe00929e1b8f46edb60eb89eeeb7b8983b33 \
  --quants q8_0,q6_k,q5_k_m,q4_k_m \
  --file-separator . \
  --fragment-out yandex-8b-wmt26.files.json
```

Скрипт:
1. Создаёт кешируемое Python-окружение в `.hf-convert/venv`.
2. Скачивает зафиксированную ревизию `yandex/Yandex-8B-WMT26`.
3. Клонирует `llama.cpp` (для воспроизводимости укажите тег через `--llamacpp-ref <tag>`) и собирает `llama-quantize`.
4. Конвертирует веса в промежуточный F16 GGUF, квантует `Q8_0`, `Q6_K`, `Q5_K_M` и `Q4_K_M` под именами `Yandex-8B-WMT26.<QUANT>.gguf`, удаляет промежуточный F16 и выводит + записывает фрагмент с SHA-256 и размерами в `yandex-8b-wmt26.files.json`.

## Публикация на Hugging Face

1. Создайте или откройте репозиторий `gladskikh/Yandex-8B-WMT26-GGUF` на Hugging Face.
2. Загрузите:
   - `Yandex-8B-WMT26.Q8_0.gguf`
   - `Yandex-8B-WMT26.Q6_K.gguf`
   - `Yandex-8B-WMT26.Q5_K_M.gguf`
   - `Yandex-8B-WMT26.Q4_K_M.gguf`
   - Оригинальный файл `LICENSE` из `yandex/Yandex-8B-WMT26`
   - `README.md` с атрибуцией, уведомлением об авторских правах, ссылкой на лицензию и ревизией `llama.cpp`.
3. Сохраните SHA коммита (`sha`) опубликованного репозитория.

## Активация встроенного профиля

1. Скопируйте `docs/profiles/yandex-8b-wmt26.template.json` в `resources/profiles/models/yandex-8b-wmt26.json`.
2. Добавьте блок `"files"` из `yandex-8b-wmt26.files.json`:
   - `"repo": "gladskikh/Yandex-8B-WMT26-GGUF"`
   - `"revision": "<published-commit-sha>"`
   - `"quants": [...]` (точные SHA-256 и `sizeBytes` из вывода скрипта).
3. Обновите `provenance.converter.ref` и `provenance.published.revision`.
4. Добавьте блок `"memory"` из `config.json` исходной модели (`nLayer`, `nKvLayers`, `nHead`, `nKvHead`, `headDim`, `nEmbd`, `nFf`).
5. Запустите `./scripts/check.sh`, чтобы проверить валидность встроенного профиля.

## Поддерживаемые направления и стили

- **Протокол:** `/v1/completions` (`wireProtocol: "completion"`), жадное декодирование (`temperature: 0.0`).
- **Пары (`mode: "pairs"`):** `en → ru`, `en → be`, `en → kk`, `en → hy` (автоопределение и обмен языков отключены).
- **Стили (`default`, `news`, `social`, `speech`, `software`):** оригинальные русскоязычные директивы из `yandex/Yandex-8B-WMT26/inference.py`.
- **Словари / изображения:** не поддерживаются (`glossary.supported: false`, `vision.supported: false`).
