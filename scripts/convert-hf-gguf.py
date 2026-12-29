#!/usr/bin/env python3
"""Convert a Hugging Face checkpoint to GGUF quants and print the profile fragment.

The maintainer-side half of "a model with no curated GGUFs" (Yandex-8B-WMT26
was the first in GladTranslate): download the checkpoint, run llama.cpp's
convert_hf_to_gguf.py inside a venv, quantize with llama-quantize built from
the same checkout, then hash the artifacts — the sha256/sizeBytes a model
profile carries. Upload the outputs to a repository under your control; the
profile pins it by revision and hashes, and from there the app's own install
pipeline takes over.

Usage:
  scripts/convert-hf-gguf.py yandex/Yandex-8B-WMT26 --quants q8_0,q6_k,q5_k_m,q4_k_m --file-separator .
  scripts/convert-hf-gguf.py ORG/REPO --revision <sha> --quants q8_0,q4_k_m
  scripts/convert-hf-gguf.py ORG/REPO --mmproj --mmproj-quant q8_0 --fragment-out frag.json

The file names are what the model profile carries: the quants are
<name><separator><QUANT>.gguf and the projector is <name>.mmproj-<QUANT>.gguf.
A published profile carries <name>.QUANT.gguf, so a publishable set needs
--file-separator .; --mmproj-quant quantizes the projector instead of leaving
it f16, --fragment-out writes the profile fragment to a file. A projector quant
the converter writes itself comes out of the conversion in one pass; the
others are quantized from the f16 projector afterwards.

The download and the venv are cached under --work; every conversion re-runs.
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

VENV_PACKAGES = ("torch", "transformers", "huggingface_hub", "sentencepiece", "tqdm")
CONVERTER_QUANTS = ("q8_0",)


def run(cmd):
    print("+", " ".join(str(c) for c in cmd), flush=True)
    result = subprocess.run(cmd)
    if result.returncode != 0:
        sys.exit(f"command failed ({result.returncode}): {' '.join(str(c) for c in cmd)}")


def venv_python(work):
    venv = work / "venv"
    py = venv / ("Scripts" if os.name == "nt" else "bin") / ("python.exe" if os.name == "nt" else "python")
    marker = venv / ".deps-installed"
    if marker.exists() and marker.read_text(encoding="utf-8").split() == list(VENV_PACKAGES):
        return py
    run([sys.executable, "-m", "venv", str(venv)])
    run([str(py), "-m", "pip", "install", "-U", "pip"])
    run([str(py), "-m", "pip", "install", "-U", *VENV_PACKAGES])
    marker.write_text("\n".join(VENV_PACKAGES) + "\n", encoding="utf-8")
    return py


def download(py, repo, revision, excludes, model_dir):
    if (model_dir / ".downloaded").exists():
        return
    code = (
        "from huggingface_hub import snapshot_download; "
        f"snapshot_download(repo_id={repo!r}, "
        f"revision={revision!r} or None, "
        f"local_dir={str(model_dir)!r}, ignore_patterns={excludes!r})"
    )
    run([str(py), "-c", code])
    (model_dir / ".downloaded").touch()


def ensure_llamacpp(work, ref, override):
    if override:
        return Path(override)
    tree = work / "llama.cpp"
    if not tree.exists():
        cmd = ["git", "clone", "--depth", "1"]
        if ref != "master":
            cmd += ["--branch", ref]
        run(cmd + ["https://github.com/ggml-org/llama.cpp", str(tree)])
    return tree


def ensure_quantize(llamacpp):
    quantize = llamacpp / "build" / "bin" / "llama-quantize"
    if not quantize.exists():
        run(["cmake", "-S", str(llamacpp), "-B", str(llamacpp / "build")])
        run(["cmake", "--build", str(llamacpp / "build"), "--target", "llama-quantize",
             "-j", str(os.cpu_count() or 4)])
    return quantize


def quant_file_name(name, quant, separator="-"):
    return f"{name}{separator}{quant.upper()}.gguf"


def mmproj_file_name(name, quant=None):
    if not quant:
        return f"{name}.mmproj-f16.gguf"
    return f"{name}.mmproj-{quant.upper()}.gguf"


def produce(target, command):
    """Write `target` through a scratch file: the name it is published under appears only when the command succeeds."""
    scratch = target.with_name(target.name + ".part")
    if scratch.exists():
        scratch.unlink()
    try:
        run(command(scratch))
        scratch.replace(target)
    finally:
        if scratch.exists():
            scratch.unlink()


def intermediate(path):
    """The name an intermediate carries: no published artifact carries it, so a failed run may remove it."""
    return path.with_name(path.name + ".intermediate")


def discard_intermediates(out, name):
    """The intermediates of a failed run: they are no artifacts and must not be published."""
    for path in (intermediate(out / f"{name}-f16.gguf"),
                 intermediate(out / f"{name}-bf16.gguf"),
                 intermediate(out / mmproj_file_name(name))):
        if path.exists():
            path.unlink()


def convert(py, llamacpp, model_dir, out, name, with_mmproj, draft_dir, mmproj_quant="",
            convert_model=True, outtype="f16"):
    script = llamacpp / "convert_hf_to_gguf.py"
    made = {}
    if convert_model:
        model_inter = intermediate(out / f"{name}-{outtype}.gguf")
        produce(model_inter, lambda scratch: [str(py), str(script), "--outfile", str(scratch),
                                              "--outtype", outtype, str(model_dir)])
        made["model_intermediate"] = model_inter
    if with_mmproj:
        if mmproj_quant.lower() in CONVERTER_QUANTS:
            target = out / mmproj_file_name(name, mmproj_quant)
            produce(target, lambda scratch: [str(py), str(script), "--outfile", str(scratch),
                                             "--outtype", mmproj_quant.lower(),
                                             "--mmproj", str(model_dir)])
            stale = out / mmproj_file_name(name)
            if stale.exists():
                stale.unlink()
            made["mmproj"] = (mmproj_quant.lower(), target)
        else:
            mmproj = out / mmproj_file_name(name)
            if mmproj_quant:
                mmproj = intermediate(mmproj)
            produce(mmproj, lambda scratch: [str(py), str(script), "--outfile", str(scratch),
                                             "--outtype", "f16", "--mmproj", str(model_dir)])
            made["mmproj_f16"] = mmproj
    if draft_dir:
        draft = out / f"{name}-draft-bf16.gguf"
        produce(draft, lambda scratch: [str(py), str(script), "--outfile", str(scratch),
                                        "--outtype", "bf16", "--target-model-dir", str(model_dir),
                                        str(model_dir / draft_dir)])
        made["draft"] = draft
    return made


def convert_direct_quant(py, llamacpp, model_dir, out, name, quant, separator="-"):
    script = llamacpp / "convert_hf_to_gguf.py"
    target = out / quant_file_name(name, quant, separator)
    produce(target, lambda scratch: [str(py), str(script), "--outfile", str(scratch),
                                     "--outtype", quant.lower(), str(model_dir)])
    return target


def quantize(quantize_bin, model_f16, quants, out, name, separator="-"):
    files = []
    for quant in quants:
        target = out / quant_file_name(name, quant, separator)
        produce(target, lambda scratch, quant=quant: [str(quantize_bin), str(model_f16),
                                                      str(scratch), quant.upper()])
        files.append((quant, target))
    return files


def digest(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def fragment(quants, mmproj=None):
    doc = {"quants": [{"id": q, "file": p.name, "sha256": digest(p), "sizeBytes": p.stat().st_size}
                      for q, p in quants]}
    if mmproj is not None:
        quant_id, path = mmproj
        doc["mmproj"] = {"id": quant_id, "file": path.name, "sha256": digest(path),
                         "sizeBytes": path.stat().st_size,
                         "_note": "Mandatory: without the projector the model sees no image."}
    return json.dumps(doc, indent=2, ensure_ascii=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("repo", help="Hugging Face repo id, e.g. yandex/Yandex-8B-WMT26")
    parser.add_argument("--revision", default="", help="pin the checkpoint revision")
    parser.add_argument("--exclude", action="append", default=[],
                        help="checkpoint path pattern to skip, repeatable")
    parser.add_argument("--mmproj", action="store_true",
                        help="also convert the vision projector (f16 unless --mmproj-quant names a quant)")
    parser.add_argument("--mmproj-quant", default="",
                        help="quantize the projector to this quant (default: keep it f16)")
    parser.add_argument("--draft", help="checkpoint subfolder of a speculative-decoding draft (converted to bf16)")
    parser.add_argument("--quants", default="q8_0,q4_k_m", help="comma-separated quant ids for llama-quantize")
    parser.add_argument("--file-separator", default="-",
                        help="separator between the model name and the quant token; "
                             "the published names need '.' (default -)")
    parser.add_argument("--name", help="base name of the output files (default: last repo segment)")
    parser.add_argument("--work", default=".hf-convert", help="cache directory (default: ./.hf-convert)")
    parser.add_argument("--out", help="output directory (default: WORK/out)")
    parser.add_argument("--fragment-out", default="",
                        help="write the profile fragment to this file")
    parser.add_argument("--llamacpp-ref", default="master",
                        help="llama.cpp tag to clone for the converter (pin it for a reproducible conversion)")
    parser.add_argument("--llamacpp-dir", help="reuse this llama.cpp checkout instead of cloning")
    parser.add_argument("--model-dir", default="",
                        help="reuse an already-downloaded local checkpoint directory instead of downloading")
    parser.add_argument("--quantize-bin", default="",
                        help="reuse an existing llama-quantize executable instead of building it")
    parser.add_argument("--outtype", choices=("f16", "bf16"), default="f16",
                        help="intermediate GGUF dtype passed to llama-quantize (default: f16)")
    args = parser.parse_args()
    if args.mmproj_quant.lower() == "f16":
        parser.error("--mmproj-quant f16 is the no-quant default: the projector is already f16")
    requested = [quant.strip() for quant in args.quants.split(",") if quant.strip()]
    if not requested:
        parser.error("--quants is empty: a run must produce at least one quant")

    work = Path(args.work).resolve()
    out = Path(args.out).resolve() if args.out else work / "out"
    out.mkdir(parents=True, exist_ok=True)
    if args.model_dir:
        model_dir = Path(args.model_dir).resolve()
        if not model_dir.is_dir():
            sys.exit(f"model directory not found: {model_dir}")
    else:
        model_dir = work / "model"
    quantize_override = None
    if args.quantize_bin:
        quantize_override = Path(args.quantize_bin).resolve()
        if not quantize_override.is_file() or not os.access(quantize_override, os.X_OK):
            sys.exit(f"llama-quantize executable not found or not executable: {quantize_override}")
    name = args.name or args.repo.rsplit("/", 1)[-1]

    direct_quants = [q for q in requested if q.lower() in CONVERTER_QUANTS]
    quantize_quants = [q for q in requested if q.lower() not in CONVERTER_QUANTS]

    py = venv_python(work)
    if not args.model_dir:
        download(py, args.repo, args.revision, args.exclude, model_dir)
    llamacpp = ensure_llamacpp(work, args.llamacpp_ref, args.llamacpp_dir)
    try:
        made = convert(py, llamacpp, model_dir, out, name, args.mmproj, args.draft,
                       args.mmproj_quant, convert_model=bool(quantize_quants),
                       outtype=args.outtype)
        produced_by_id = {}
        quant_bin = None
        if quantize_quants:
            quant_bin = quantize_override or ensure_quantize(llamacpp)
            for q, path in quantize(quant_bin, made["model_intermediate"], quantize_quants,
                                    out, name, args.file_separator):
                produced_by_id[q] = path
            # Free the large intermediate GGUF before creating direct converter quants (e.g. q8_0).
            made["model_intermediate"].unlink()

        for q in direct_quants:
            produced_by_id[q] = convert_direct_quant(py, llamacpp, model_dir, out, name, q,
                                                     args.file_separator)

        quants = [(q, produced_by_id[q]) for q in requested]

        mmproj = None
        if "mmproj" in made:
            mmproj = made["mmproj"]
        elif "mmproj_f16" in made:
            if args.mmproj_quant:
                if quant_bin is None:
                    quant_bin = quantize_override or ensure_quantize(llamacpp)
                target = out / mmproj_file_name(name, args.mmproj_quant)
                produce(target, lambda scratch: [str(quant_bin), str(made["mmproj_f16"]),
                                                 str(scratch), args.mmproj_quant.upper()])
                made["mmproj_f16"].unlink()
                mmproj = (args.mmproj_quant.lower(), target)
            else:
                mmproj = ("f16", made["mmproj_f16"])
    except (Exception, SystemExit):
        discard_intermediates(out, name)
        raise

    print("\nProduced files:")
    produced = [path for _, path in quants]
    if mmproj is not None:
        produced.append(mmproj[1])
    if "draft" in made:
        produced.append(made["draft"])
    for path in produced:
        print(f"  {path}  ({path.stat().st_size:,} bytes)")

    text = fragment(quants, mmproj)
    print("\nProfile fragment (merge into resources/profiles/models/<id>.json → files):")
    print(text)
    if args.fragment_out:
        Path(args.fragment_out).write_text(text + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
