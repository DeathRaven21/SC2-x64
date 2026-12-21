"""Inputs shared by the port tools. Resolve from this checkout, independent of cwd."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
RE = str(ROOT / "re")
STARTS = str(ROOT / "re" / "starts.tsv")
CORPUS = str(ROOT / "re" / "corpus.c")
IDX = str(ROOT / "re" / "corpus.idx")
OUT = str(ROOT / "re" / "inventory.tsv")
EXE = str(ROOT / "SC2 Game Copy" / "bin" / "SupremeCommander2.exe")
OBJDUMP = str(ROOT / "toolchain" / "llvm-mingw-20261117-ucrt-x86_64" / "bin" / "llvm-objdump.exe")
GIT_EXE = str(ROOT / "tools" / "mingit" / "cmd" / "git.exe")
