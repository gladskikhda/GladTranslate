# 12. Model Manual: `Yandex-8B-WMT26`

[`yandex/Yandex-8B-WMT26`](https://huggingface.co/yandex/Yandex-8B-WMT26) is Yandex's WMT26 constrained submission (8B Llama-architecture model fine-tuned from `yandex/YandexGPT-5-Lite-8B-pretrain`). It translates **English → Russian, Belarusian, Kazakh, and Armenian** using raw completion prompts (`/v1/completions`) and greedy decoding (`temperature: 0.0`).

Because the upstream repository ships `safetensors` weights without curated GGUF files, GladTranslate keeps the ready-to-activate profile template at [`docs/profiles/yandex-8b-wmt26.template.json`](profiles/yandex-8b-wmt26.template.json) rather than registering an unpinned zero-hash profile in `resources/profiles/models/`.

## Licensing & Redistribution Requirements

`Yandex-8B-WMT26` is distributed under the **`YandexGPT-5-Lite-8B License`** (see `LICENSE` in the upstream repository).

Before publishing converted GGUF weights to Hugging Face (e.g. `gladskikh/Yandex-8B-WMT26-GGUF`), you **must**:

1. Include the full verbatim **`LICENSE`** file from `yandex/Yandex-8B-WMT26` in the published repository.
2. Preserve the original copyright notice and attribute the source model (`yandex/Yandex-8B-WMT26`, base model `yandex/YandexGPT-5-Lite-8B-pretrain`).
3. Clearly state that the GGUF files are quantized derivatives converted with `llama.cpp` via `scripts/convert-hf-gguf.py`.

## Conversion Steps

Run from the repository root:

```sh
scripts/convert-hf-gguf.py yandex/Yandex-8B-WMT26 \
  --revision ea92fe00929e1b8f46edb60eb89eeeb7b8983b33 \
  --quants q8_0,q6_k,q5_k_m,q4_k_m \
  --file-separator . \
  --fragment-out yandex-8b-wmt26.files.json
```

The script:
1. Creates a cached Python virtual environment under `.hf-convert/venv`.
2. Downloads the pinned checkpoint from `yandex/Yandex-8B-WMT26`.
3. Clones `llama.cpp` (pin a release tag with `--llamacpp-ref <tag>` for reproducibility) and builds `llama-quantize`.
4. Converts the weights to an intermediate F16 GGUF, quantizes `Q8_0`, `Q6_K`, `Q5_K_M`, and `Q4_K_M` as `Yandex-8B-WMT26.<QUANT>.gguf`, removes the intermediate F16 file, and prints + writes the SHA-256/size fragment to `yandex-8b-wmt26.files.json`.

## Publishing to Hugging Face

1. Create or open `gladskikh/Yandex-8B-WMT26-GGUF` on Hugging Face.
2. Upload:
   - `Yandex-8B-WMT26.Q8_0.gguf`
   - `Yandex-8B-WMT26.Q6_K.gguf`
   - `Yandex-8B-WMT26.Q5_K_M.gguf`
   - `Yandex-8B-WMT26.Q4_K_M.gguf`
   - Original `LICENSE` file from `yandex/Yandex-8B-WMT26`
   - A `README.md` with the attribution, copyright notice, license link, and `llama.cpp` conversion ref.
3. Record the resulting Hugging Face commit SHA (`sha`) of the upload.

## Activating the Built-In Profile

1. Copy `docs/profiles/yandex-8b-wmt26.template.json` to `resources/profiles/models/yandex-8b-wmt26.json`.
2. Add the `"files"` block from `yandex-8b-wmt26.files.json` with:
   - `"repo": "gladskikh/Yandex-8B-WMT26-GGUF"`
   - `"revision": "<published-commit-sha>"`
   - `"quants": [...]` (exact SHA-256 and `sizeBytes` printed by the script).
3. Update `provenance.converter.ref` and `provenance.published.revision`.
4. Add a `"memory"` block calibrated from the upstream `config.json` (`nLayer`, `nKvLayers`, `nHead`, `nKvHead`, `headDim`, `nEmbd`, `nFf`).
5. Run `./scripts/check.sh` to verify the built-in profile parses and validates cleanly.

## Supported Directions & Styles

- **Wire protocol:** `/v1/completions` (`wireProtocol: "completion"`), greedy decoding (`temperature: 0.0`).
- **Pairs (`mode: "pairs"`):** `en → ru`, `en → be`, `en → kk`, `en → hy` (auto-detect disabled, swap disabled).
- **Styles (`default`, `news`, `social`, `speech`, `software`):** exact Russian domain directives taken from `yandex/Yandex-8B-WMT26/inference.py`.
- **Glossaries / Vision:** not supported (`glossary.supported: false`, `vision.supported: false`).
