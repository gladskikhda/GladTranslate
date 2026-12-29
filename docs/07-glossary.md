# 07. Glossary and Architectural Decisions (ADR)

> Русская версия: [07-glossary.ru.md](07-glossary.ru.md).

## Glossary

- **Chunk:** a paragraph- or Markdown-block-aligned slice of source text sent as
  one streaming LLM request so long documents fit the model's context window.
- **Glossary (terminology dictionary):** a named list of `(source, target,
  note)` entries stored as JSON in `<AppDataLocation>/glossaries/`.
- **Managed runtime:** local `llama-server` installed and supervised by
  `gladllm`.
- **Model profile:** a JSON file describing a model's weights, memory card,
  capabilities (languages, styles, glossary, vision), wire protocol, and prompt
  templates.
- **SSE streaming:** Server-Sent Events (`stream: true`) delivering generated
  tokens incrementally over HTTP.

## Architectural Decision Records

- **ADR 1 — Layered CMake architecture mirroring `GladOCR`:** use explicit
  static-library layers (`gladllm` → `core` → `config` → `models` → `runtime` →
  `app` → executable) with `gladllm` integrated via git submodule
  `extern/gladllm`.
- **ADR 2 — Native Qt Quick Markdown preview (no `QtWebEngine`):** both panes
  use `TextEdit.MarkdownText` for Preview mode instead of bundling Chromium
  (~200 MB) and KaTeX/Pandoc, keeping GladTranslate lightweight and portable.
- **ADR 3 — Backward-compatible `GladLLM v0.2.0` SSE streaming:** add
  `LlamaClient::postJsonStream(...)` with per-chunk idle timeout reset while
  leaving `postJson(...)` untouched so `GladOCR` remains unaffected.
- **ADR 4 — Ranked multi-model wizard fallback in `GladLLM v0.2.0`:** add
  optional `ModelTaskBinding::defaultRank` and `vramBytes`-aware selection in
  `ModelInstaller::defaultTaskChoices()`, enabling `hy-mt3-7b` (`rank 1`) →
  `hy-mt3-1.8b` (`rank 2`) fallback without hardcoding model IDs or changing
  `GladOCR` behavior.
- **ADR 5 — Explicit translation trigger only:** translation runs exclusively on
  the Translate button (`Ctrl/Cmd+Enter`) and stops cleanly on Stop; typing or
  pasting never auto-triggers LLM inference.
- **ADR 6 — Declarative JSON model capability profiles:** language sets/pairs,
  auto-detect availability, style presets, glossary format, wire protocol
  (`chat` vs `completion`), and prompt templates are data in JSON profiles
  (built-in + `<AppDataLocation>/profiles/models/*.json`), driving main-window
  UI controls dynamically.
- **ADR 7 — Variant A two-pane UI layout:** language selectors sit in the left
  and right pane headers (`panelMenuHeight: 36`) with a conditional swap button
  (`⇄`); the top toolbar holds File, active model, Style, Glossary,
  Translate/Stop, and Settings.
- **ADR 8 — Per-chunk glossary filtering:** glossaries live as JSON files in
  `<AppDataLocation>/glossaries/`; only terms matching the current source chunk
  are injected into the prompt to preserve context budget and speed up prefill.
- **ADR 9 — `Yandex-8B-WMT26` conversion & activation:** `YandexGPT-5-Lite-8B
  License` permits redistributing GGUF derivatives with license and attribution.
  `Q8_0` and `Q4_K_M` are converted via `scripts/convert-hf-gguf.py` (`llama.cpp`
  `b13368`) and published in `gladskikh/Yandex-8B-WMT26-GGUF` (pinned to
  `b55f1ff98a0eac84f1ecb40878fea42b9f29c85c` with verbatim `LICENSE`, Section III
  attribution, and SHA-256 hashes in `resources/profiles/models/yandex-8b-wmt26.json`).
  `CompletionTranslationModel` trims leading SentencePiece whitespace before the
  first visible streamed token to match `inference.py`.
- **ADR 10 — Direct image translation deferred to Stage 5 (no intermediate OCR):**
  image input will be enabled only for multimodal models declaring
  `vision.supported: true` (`mmproj`); GladTranslate will never add a separate
  OCR stage.
- **ADR 11 — Resumable downloads with exit cleanup (`GladLLM v0.3.0`):**
  `ModelInstallTransaction` preserves the staging directory (`.part`,
  `.part.meta`, and already-verified shards/projectors) across transient
  connection drops and exposes `ModelInstaller::canResume` / `resumeInstall()`.
  `DownloadTask` retries dropped `206` responses with progress-aware backoff,
  allows `Range` resume without a strong HTTP validator when `sha256` is pinned,
  and handles `416` and already-complete `.part` files. On explicit cancel,
  application shutdown, or startup after a crash (when `install.lock` is free),
  incomplete staging/partial files are removed.
