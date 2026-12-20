"""Run using the Unreal Editor's ExecutePythonScript command line or Tools menu."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Content" / "Python"))

from yunque.build import run
run()

