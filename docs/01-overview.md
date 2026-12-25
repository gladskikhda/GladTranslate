# 01. Overview

> Русская версия: [01-overview.ru.md](01-overview.ru.md).

## Purpose

**GladTranslate** is an everyday, offline-first desktop translator for Windows,
macOS, and Linux powered by local Large Language Models (`llama.cpp`) or
user-configured OpenAI-compatible endpoints. It targets daily translation of
raw text snippets and plain/Markdown documents when internet access is
unavailable, restricted, or undesired.

## Key Requirements

1. **Two-pane desktop workflow:** source text on the left, editable translation
   on the right, with language pickers in each pane's header and a quick swap
   button (`⇄`) whenever the active model supports the reversed pair.
2. **Explicit execution:** translation starts only on clicking **Translate**
   (`Ctrl/Cmd+Enter`) and cancels cleanly on clicking **Stop**, keeping partial
   output intact.
3. **File I/O (MVP):** open or drag-and-drop `.txt` and `.md` files into the
   left pane; copy or save the right pane as `.txt` or `.md`; toggle either
   pane between raw Markdown text and native Qt Quick Markdown preview.
4. **Model-driven capabilities:** every model's language list (or fixed pairs),
   auto-detection capability, style presets, glossary support, wire protocol
   (`chat` vs `completion`), and prompt templates live in declarative JSON
   profiles (`resources/profiles/models/<id>.json` + user profiles).
5. **Terminology glossaries:** named glossaries managed in Settings and
   optionally selected in the main window; only terms appearing in the current
   chunk are injected into the prompt.
6. **Shared LLM runtime:** reuse `gladllm` (`extern/gladllm`) for `llama.cpp`
   installation, Hugging Face GGUF downloads, server lifecycle, and HTTP/SSE
   transport without breaking `GladOCR`.
7. **Security & privacy:** API keys and Hugging Face tokens stay in the OS
   secret store (`SecretStore`), never in `QSettings` or logs.

## Explicit Non-Goals (MVP)

- Direct image translation via multimodal `mmproj` models (`TranslateGemma`,
  `Qwen3.5`, `Gemma 4`) — planned for Stage 5 (never an intermediate OCR step).
- Models larger than 8B (`Hy-MT3-30B-A3B`, `Qwen-MT-Lumen`) — deferred to Stage 5.
- Binary/rich document formats (PDF, DOCX, DjVu, HTML, SRT), `QtWebEngine`,
  KaTeX, Pandoc, project containers, and RAG.
