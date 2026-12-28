"""P2-08F. Cópias locais verificáveis, sem escrita em Content."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
LIVE = ROOT / "experiments/unreal/RpgEngineProbe/Content/Characters"
STORE = ROOT / "build/qa-p2/pve08/protecao"


def inventory(folder):
    files = {}
    def visit(directory):
        for path in directory.iterdir():
            if path.is_symlink() or getattr(path.stat(), 'st_file_attributes', 0) & 1024:
                raise ValueError(f"Vínculo inesperado: {path}")
            if path.is_dir():
                visit(path)
                continue
            with path.open("rb") as stream:
                if stream.read(42).startswith(b"version https://git-lfs.github.com/spec/"):
                    raise ValueError(f"Baixe o conteúdo LFS de {path}")
                stream.seek(0)
                digest = hashlib.sha256()
                for chunk in iter(lambda: stream.read(1048576), b""):
                    digest.update(chunk)
            files[path.relative_to(folder).as_posix()] = digest.hexdigest()
    visit(folder)
    return files


def key(files):
    return hashlib.sha256(json.dumps(files, sort_keys=True).encode()).hexdigest()[:24]


def verified(store, ref):
    if not re.fullmatch("[a-f0-9]{24}", ref):
        raise ValueError("Referência inválida")
    folder = store / ref
    files = json.loads((folder / "manifesto.json").read_text(encoding="utf8"))
    if not files or key(files) != ref or inventory(folder / "Characters") != files:
        raise ValueError("Cópia ou manifesto divergente. Interrompa a reimportação.")
    return files


def save(source, store):
    files = inventory(source)
    if not files:
        raise ValueError("Origem vazia")
    ref = key(files)
    store.mkdir(parents=True, exist_ok=True)
    if not (store / ref).exists():
        with tempfile.TemporaryDirectory(dir=store) as tmp:
            pending = Path(tmp) / ref
            shutil.copytree(source, pending / "Characters", symlinks=True)
            (pending / "manifesto.json").write_text(
                json.dumps(files, sort_keys=True, indent=2), encoding="utf8")
            verified(Path(tmp), ref)
            pending.rename(store / ref)
    if verified(store, ref) != inventory(source):
        raise ValueError("Origem modificada durante a cópia. Refaça a conferência.")
    return ref


def changes(before, after):
    return {path: "ausente" if path not in after else
            "novo" if path not in before else "alterado"
            for path in sorted(before.keys() | after.keys())
            if before.get(path) != after.get(path)}


def control():
    with tempfile.TemporaryDirectory() as tmp:
        source, store = Path(tmp) / "origem", Path(tmp) / "copias"
        source.mkdir()
        (source / "malha").write_bytes(b"A")
        (source / "gesto").write_bytes(b"B")
        ref = save(source, store)
        if save(source, store) != ref:
            raise ValueError("Cópia repetida")
        (source / "malha").write_bytes(b"C")
        (source / "gesto").unlink()
        (source / "novo").touch()
        if changes(verified(store, ref), inventory(source)) != {
                "malha": "alterado", "gesto": "ausente", "novo": "novo"}:
            raise ValueError("Falha na comparação")
        (store / ref / "Characters/malha").write_bytes(b"C")
        try:
            verified(store, ref)
        except ValueError:
            return
        raise ValueError("Cópia corrompida aceita")


def main():
    parser = argparse.ArgumentParser()
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--gravar", action="store_true")
    mode.add_argument("--referencia")
    parser.add_argument("--candidato", type=Path)
    args = parser.parse_args()
    control()
    if args.gravar:
        if args.candidato:
            parser.error("A referência deve vir do projeto.")
        print("Cópia verificada:", save(LIVE, STORE))
        return 0
    before = verified(STORE, args.referencia)
    after = inventory(args.candidato or LIVE)
    diff = changes(before, after)
    report = STORE / f"{args.referencia}-{key(after)}.json"
    report.write_text(json.dumps(dict(referencia=args.referencia, arquivos=len(after),
                                     diferencas=diff, hashes=after), indent=2), encoding="utf8")
    print(f"{len(before)} originais, {len(diff)} diferenças. {report.name}")
    for path, status in list(diff.items())[:10]:
        print(status, path)
    return 2 if diff else 0


if __name__ == "__main__":
    sys.exit(main())
