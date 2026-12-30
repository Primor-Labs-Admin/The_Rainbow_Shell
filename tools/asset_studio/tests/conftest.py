import os
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from rainbow_assets import demo, importers  # noqa: E402
from rainbow_assets.model import Archive  # noqa: E402


@pytest.fixture
def source(tmp_path):
    return demo.build(tmp_path / "fonte")


@pytest.fixture
def archive(tmp_path, source):
    a = Archive(tmp_path / "catalogo")
    importers.import_path(a, source, authorized=True)
    a.save()
    return a
