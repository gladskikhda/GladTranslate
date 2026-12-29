# 12. Руководство по модели: `Yandex-8B-WMT26`

[`yandex/Yandex-8B-WMT26`](https://huggingface.co/yandex/Yandex-8B-WMT26) — модель Яндекса для WMT26 (8B, архитектура Llama, дообучена из `yandex/YandexGPT-5-Lite-8B-pretrain`). Переводит с **английского на русский, белорусский, казахский и армянский** через сырой completion-протокол (`/v1/completions`) с жадным декодированием (`temperature: 0.0`).

Поскольку в официальном репозитории нет готовых GGUF-весов, GladTranslate конвертирует `yandex/Yandex-8B-WMT26` с помощью [`scripts/convert-hf-gguf.py`](../scripts/convert-hf-gguf.py) и подключает профиль `resources/profiles/models/yandex-8b-wmt26.json` (шаблон сохранён в [`docs/profiles/yandex-8b-wmt26.template.json`](profiles/yandex-8b-wmt26.template.json)).

## Лицензия и требования к распространению

`Yandex-8B-WMT26` распространяется по лицензии **`YandexGPT-5-Lite-8B License`** (файл `LICENSE` в исходном репозитории). Она разрешает исследовательское, некоммерческое и коммерческое использование (при коммерческом использовании свыше 10 млн выходных токенов в месяц необходимо обратиться в `cloud-sales@yandex-team.ru` в течение 30 календарных дней).

Перед публикацией сконвертированных GGUF-весов на Hugging Face (например, `gladskikh/Yandex-8B-WMT26-GGUF`) **обязательно**:

1. Включить полный текст исходного файла **`LICENSE`** из `yandex/Yandex-8B-WMT26` в опубликованный репозиторий.
2. Указать обязательное уведомление об авторских правах из раздела III:
   `“YandexGPT-5-Lite-8B распространяется на условиях Лицензионного соглашения YandexGPT-5-Lite-8B. Copyright (c) 2025, ООО «ЯНДЕКС». Все права защищены”`
   и указать исходную модель (`yandex/Yandex-8B-WMT26`, базовая модель `yandex/YandexGPT-5-Lite-8B-pretrain`).
3. Явно отметить, что GGUF-файлы являются квантованными производными, сконвертированными с помощью `llama.cpp` (`b13368`) через `scripts/convert-hf-gguf.py`.

## Конвертация

Собираются только кванты `Q8_0` и `Q4_K_M`. Запуск из корня репозитория (через `--model-dir` можно переиспользовать локально скачанную модель, а через `--quantize-bin` — установленный `llama-quantize`):

```sh
scripts/convert-hf-gguf.py yandex/Yandex-8B-WMT26 \
  --model-dir /path/to/yandex \
  --quants q8_0,q4_k_m \
  --outtype bf16 \
  --file-separator . \
  --llamacpp-ref b13368 \
  --quantize-bin /path/to/llama-quantize \
  --fragment-out .hf-convert/yandex-8b-wmt26.files.json
```

Без локальных файлов опустите `--model-dir` и `--quantize-bin` и зафиксируйте `--revision ea92fe00929e1b8f46edb60eb89eeeb7b8983b33`.

Скрипт:
1. Создаёт кешируемое Python-окружение в `.hf-convert/venv`.
2. Берёт веса из `--model-dir` (или скачивает зафиксированную ревизию `yandex/Yandex-8B-WMT26`).
3. Клонирует `llama.cpp` по тегу `b13368` и использует `--quantize-bin` (или собирает `llama-quantize`).
4. Конвертирует веса в промежуточный `bf16` GGUF, квантует `Q4_K_M`, **сразу удаляет промежуточный `bf16`** для экономии места на диске, затем напрямую конвертирует `Q8_0` в `Yandex-8B-WMT26.Q8_0.gguf`, и выводит + записывает фрагмент с SHA-256 и размерами.

## Опубликованные артефакты

Сконвертированные кванты `Q8_0` и `Q4_K_M` опубликованы в открытом репозитории [`gladskikh/Yandex-8B-WMT26-GGUF`](https://huggingface.co/gladskikh/Yandex-8B-WMT26-GGUF) и зафиксированы на коммите `b55f1ff98a0eac84f1ecb40878fea42b9f29c85c` в `resources/profiles/models/yandex-8b-wmt26.json` (`files.revision` и `provenance.published.revision`).

| Файл | Размер (байт) | SHA-256 |
|---|---:|---|
| `Yandex-8B-WMT26.Q8_0.gguf` | `8543111936` | `7d06beed52b3463694e0f27f0f90451645bf07e2d76a69f09b25ee04b7a186d2` |
| `Yandex-8B-WMT26.Q4_K_M.gguf` | `4920745760` | `b44c03048ea9e5dad111f007b0519e14a67eb434b098dadd2048a5cdcb8e9e5c` |
| `LICENSE` | `23003` | Оригинальный текст `YandexGPT-5-Lite-8B License` из `yandex/Yandex-8B-WMT26` |
| `README.md` | `2395` | Карточка модели с атрибуцией из раздела III и метаданными конвертации |

## Поддерживаемые направления и стили

- **Протокол:** `/v1/completions` (`wireProtocol: "completion"`), жадное декодирование (`temperature: 0.0`, `max_tokens: 2048`, `repeat_penalty: 1.0`).
- **Пары (`mode: "pairs"`):** `en → ru`, `en → be`, `en → kk`, `en → hy` (автоопределение и обмен языков отключены).
- **Стили (`default`, `news`, `social`, `speech`, `software`):** оригинальные русскоязычные директивы из `yandex/Yandex-8B-WMT26/inference.py`, разделённые одиночным `\n`.
- **Словари / изображения:** не поддерживаются (`glossary.supported: false`, `vision.supported: false`).
