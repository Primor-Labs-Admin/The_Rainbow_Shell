import pytest

pytest.importorskip("PySide6")
from PySide6.QtWidgets import QApplication  # noqa: E402

from rainbow_assets import gridgui, gui  # noqa: E402


@pytest.fixture(scope="module")
def app():
    return QApplication.instance() or QApplication([])


def test_windows_open_play_and_edit(app, archive):
    w = gui.Window(archive.root)
    w.show()
    w.select_first()
    w.step(1)
    w.toggle()
    w.tick()
    w.stop()
    for name in ("magenta", "preto", "branco", "grade", "transparente"):
        w.set_background(name)
        assert not w.grab().isNull()
    e = gridgui.Editor(w.archive, "demo:concha:caminhada")
    e.show()
    for scale in ("X2", "X4", "X8"):
        e.change_scale(scale)
        e.tool.setCurrentText("lapis")
        e.apply_tool([(0, 0), (1, 1)])
        e.go(1)
        e.onion.setChecked(True)
        assert not e.grab().isNull()
    e.toggle_play()
    e.tick()
    e.toggle_play()
    e.close()
    w.close()
def test_demo_button(app, tmp_path):
    w = gui.Window(tmp_path / "novo")
    w.load_demo()
    assert w.tree.topLevelItemCount() == 3
    w.close()


def test_dashboard_updates_alone_and_counters_open(archive):
    from PySide6.QtWidgets import QApplication
    from rainbow_assets import editor as ed, production as prod
    from rainbow_assets.dashboard import Dashboard
    app = QApplication.instance() or QApplication([])
    w = Dashboard(archive)
    total = len(w.board.eligible)
    assert w.states.item(0, 0).text() == str(total)
    w.open_cell(0, 0)
    assert w.list.count() == total
    fid = sorted(archive.frames)[0]
    d = ed.Document(archive, fid, 2)
    d.set_state("aprovado")
    w.poll()                                                        # o que o temporizador faz
    row = w.rows.index("aprovados")
    assert w.states.item(row, 0).text() == "1" and w.states.item(row, 1).text() == "0"
    w.open_cell(row, 0)
    assert w.list.count() == 1
    root = w.tree.topLevelItem(0)
    root.child(0).setExpanded(True)
    assert root.child(0).childCount() >= 1
    w.open_node(root, 1)
    assert w.list.count() == total
    prod.delete_alternative(archive, fid, 2)
    w.poll()
    assert w.states.item(row, 0).text() == "0"
    w.close()
    assert app
