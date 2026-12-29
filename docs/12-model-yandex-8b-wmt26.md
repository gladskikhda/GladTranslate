# 12. Model Manual: `Yandex-8B-WMT26`

[`yandex/Yandex-8B-WMT26`](https://huggingface.co/yandex/Yandex-8B-WMT26) is Yandex's WMT26 constrained submission (8B Llama-architecture model fine-tuned from `yandex/YandexGPT-5-Lite-8B-pretrain`). It translates **English → Russian, Belarusian, Kazakh, and Armenian** using raw completion prompts (`/v1/completions`) and greedy decoding (`temperature: 0.0`).

Because the upstream repository ships `safetensors` weights without curated GGUF files, GladTranslate converts `yandex/Yandex-8B-WMT26` with [`scripts/convert-hf-gguf.py`](../scripts/convert-hf-gguf.py) and ships the activated profile at `resources/profiles/models/yandex-8b-wmt26.json` (with the template retained at [`docs/profiles/yandex-8b-wmt26.template.json`](profiles/yandex-8b-wmt26.template.json)).

## Licensing & Redistribution Requirements

`Yandex-8B-WMT26` is distributed under the **`YandexGPT-5-Lite-8B License`** (see `LICENSE` in the upstream repository). It permits research, non-commercial, and commercial use (commercial usage above 10 million output tokens/month requires contacting `cloud-sales@yandex-team.ru` within 30 days).

Before publishing converted GGUF weights to Hugging Face (e.g. `gladskikh/Yandex-8B-WMT26-GGUF`), you **must**:

1. Include the full verbatim **`LICENSE`** file from `yandex/Yandex-8B-WMT26` in the published repository.
2. Include the exact required copyright notice from Section III:
   `“YandexGPT-5-Lite-8B распространяется на условиях Лицензионного соглашения YandexGPT-5-Lite-8B. Copyright (c) 2025, ООО «ЯНДЕКС». Все права защищены”`
   and attribute the source model (`yandex/Yandex-8B-WMT26`, base model `yandex/YandexGPT-5-Lite-8B-pretrain`).
3. Clearly state that the GGUF files are quantized derivatives converted with `llama.cpp` (`b13368`) via `scripts/convert-hf-gguf.py`.

## Conversion Steps

Only `Q8_0` and `Q4_K_M` are built. Run from the repository root (pass `--model-dir` to reuse a local download and `--quantize-bin` to reuse an installed `llama-quantize`):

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

When converting without local overrides, omit `--model-dir` and `--quantize-bin` and pin `--revision ea92fe00929e1b8f46edb60eb89eeeb7b8983b33`.

The script:
1. Creates a cached Python virtual environment under `.hf-convert/venv`.
2. Reuses `--model-dir` (or downloads the pinned checkpoint from `yandex/Yandex-8B-WMT26`).
3. Clones `llama.cpp` at the pinned ref (`b13368`) and reuses `--quantize-bin` (or builds `llama-quantize`).
4. Converts the weights to an intermediate `bf16` GGUF, quantizes `Q4_K_M`, **deletes the intermediate `bf16` immediately** to minimize peak disk usage, then converts `Q8_0` directly as `Yandex-8B-WMT26.Q8_0.gguf`, and prints + writes the SHA-256/size fragment.

## Published Artifacts

The converted `Q8_0` and `Q4_K_M` weights are published publicly at [`gladskikh/Yandex-8B-WMT26-GGUF`](https://huggingface.co/gladskikh/Yandex-8B-WMT26-GGUF) and pinned to commit `b55f1ff98a0eac84f1ecb40878fea42b9f29c85c` in `resources/profiles/models/yandex-8b-wmt26.json` (`files.revision` and `provenance.published.revision`).

| File | Size (bytes) | SHA-256 |
|---|---:|---|
| `Yandex-8B-WMT26.Q8_0.gguf` | `8543111936` | `7d06beed52b3463694e0f27f0f90451645bf07e2d76a69f09b25ee04b7a186d2` |
| `Yandex-8B-WMT26.Q4_K_M.gguf` | `4920745760` | `b44c03048ea9e5dad111f007b0519e14a67eb434b098dadd2048a5cdcb8e9e5c` |
| `LICENSE` | `23003` | Verbatim `YandexGPT-5-Lite-8B License` from `yandex/Yandex-8B-WMT26` |
| `README.md` | `2395` | Model card with Section III attribution and conversion metadata |

## Supported Directions & Styles

- **Wire protocol:** `/v1/completions` (`wireProtocol: "completion"`), greedy decoding (`temperature: 0.0`, `max_tokens: 2048`, `repeat_penalty: 1.0`).
- **Pairs (`mode: "pairs"`):** `en → ru`, `en → be`, `en → kk`, `en → hy` (auto-detect disabled, swap disabled).
- **Styles (`default`, `news`, `social`, `speech`, `software`):** exact Russian domain directives taken from `yandex/Yandex-8B-WMT26/inference.py` joined with a single `\n`.
- **Glossaries / Vision:** not supported (`glossary.supported: false`, `vision.supported: false`).
