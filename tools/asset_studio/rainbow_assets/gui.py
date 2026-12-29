"""Interface local (PySide6). Toda a lógica está nos módulos sem interface."""
import sys
import tempfile
from pathlib import Path

from PIL import Image
from PySide6.QtCore import Qt, QTimer
from PySide6.QtGui import QColor, QImage, QPainter, QPen, QPixmap
from PySide6.QtWidgets import (QApplication, QCheckBox, QComboBox, QDoubleSpinBox, QFileDialog, QFormLayout,
                               QHBoxLayout, QLabel, QListWidget, QListWidgetItem, QMainWindow, QMessageBox,
                               QPlainTextEdit, QPushButton, QSpinBox, QSplitter, QTabWidget, QTreeWidget,
                               QTreeWidgetItem, QVBoxLayout, QWidget)

from . import audit, demo, export, hd, importers, taxonomy as tx
from .compose import render_frame
from .model import Archive

STYLE = """
QWidget { background:#141225; color:#efeaff; font-size:13px; }
QTreeWidget, QListWidget, QPlainTextEdit, QComboBox, QSpinBox, QDoubleSpinBox {
  background:#1d1a33; border:1px solid #37305e; border-radius:6px; padding:3px; }
QPushButton { background:#2a2550; border:1px solid #4b417f; border-radius:8px; padding:5px 10px; }
QPushButton:hover { border-color:#06d6a0; }
QTabBar::tab { padding:6px 12px; }
QTabBar::tab:selected { border-bottom:3px solid #ffd166; }
QTreeWidget::item:selected, QListWidget::item:selected { background:#4a2f86; }
"""
RAINBOW = ("background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #ff5d73,stop:.25 #ffd166,stop:.5 #06d6a0,"
           "stop:.75 #3a86ff,stop:1 #a259ff); min-height:5px; max-height:5px;")
BACKGROUNDS = ["transparente", "magenta", "preto", "branco", "grade", "imagem..."]


def pixmap(im):
    im = im.convert("RGBA")
    data = im.tobytes()
    return QPixmap.fromImage(QImage(data, im.width, im.height, im.width * 4, QImage.Format_RGBA8888).copy())


class Stage(QWidget):
    """Desenha uma imagem ampliada sem suavização, com a âncora num ponto fixo da tela."""

    def __init__(self):
        super().__init__()
        self.image, self.anchor, self.background, self.custom = None, None, "transparente", None
        self.zoom, self.show_anchor, self.title = 8, True, ""
        self.setMinimumSize(260, 300)

    def show_image(self, image, anchor):
        self.image = pixmap(image) if image is not None else None
        self.anchor = anchor
        self.update()

    def paintEvent(self, _):
        p = QPainter(self)
        p.setRenderHint(QPainter.SmoothPixmapTransform, False)
        flat = {"magenta": "#ff00ff", "preto": "#000000", "branco": "#ffffff", "grade": "#1d1a33"}
        if self.background in flat:
            p.fillRect(self.rect(), QColor(flat[self.background]))
        elif self.background == "imagem..." and self.custom:
            p.drawTiledPixmap(self.rect(), self.custom)
        else:
            for y in range(0, self.height(), 12):
                for x in range(0, self.width(), 12):
                    p.fillRect(x, y, 12, 12, QColor("#55536a" if (x + y) % 24 else "#3b394f"))
        cx, cy = self.width() // 2, int(self.height() * 0.68)
        if self.background == "grade":
            p.setPen(QColor("#37305e"))
            for x in range(int(cx % (8 * self.zoom)), self.width(), int(8 * self.zoom)):
                p.drawLine(x, 0, x, self.height())
            for y in range(int(cy % (8 * self.zoom)), self.height(), int(8 * self.zoom)):
                p.drawLine(0, y, self.width(), y)
        if self.image:
            w, h = self.image.width(), self.image.height()
            ax, ay = self.anchor if self.anchor is not None else (w / 2, h / 2)
            z = self.zoom
            p.drawPixmap(int(cx - ax * z), int(cy - ay * z), int(w * z), int(h * z), self.image)
        if self.show_anchor and self.anchor is not None and self.image:
            p.setPen(QPen(QColor("#06d6a0"), 1))
            p.drawLine(cx - 10, cy, cx + 10, cy)
            p.drawLine(cx, cy - 10, cx, cy + 10)
        p.fillRect(0, 0, self.width(), 20, QColor(20, 18, 37, 210))
        p.setPen(QColor("#efeaff"))
        p.drawText(8, 14, self.title)


def button(text, slot):
    b = QPushButton(text)
    b.clicked.connect(lambda _=False: slot())
    return b


class Window(QMainWindow):
    def __init__(self, catalog):
        super().__init__()
        self.archive = Archive(catalog)
        self.steps, self.pos, self.anim, self.entity_id = [], 0, None, None
        self.timer = QTimer(self)
        self.timer.setSingleShot(True)
        self.timer.timeout.connect(self.tick)
        self.setWindowTitle("Rainbow Shell Asset Studio")
        self.resize(1400, 860)
        self._build()
        self.fill_tree()

    def _build(self):
        root = QWidget()
        outer = QVBoxLayout(root)
        bar = QLabel()
        bar.setStyleSheet(RAINBOW)
        outer.addWidget(bar)
        top = QHBoxLayout()
        title = QLabel("RAINBOW SHELL · ASSET STUDIO")
        title.setStyleSheet("font-size:18px; font-weight:bold; letter-spacing:2px;")
        top.addWidget(title)
        top.addStretch()
        top.addWidget(button("✎ Editor de malhas X2/X4/X8", self.open_editor))
        top.addWidget(button("📊 Produção", self.open_dashboard))
        top.addWidget(button("Importar pasta…", self.import_folder))
        top.addWidget(button("Importar minha ROM…", self.import_rom))
        top.addWidget(button("Demonstração", self.load_demo))
        top.addWidget(button("Exportar seleção…", self.export_selection))
        top.addWidget(button("Exportar ZIPs…", self.export_zips))
        outer.addLayout(top)
        split = QSplitter()
        outer.addWidget(split, 1)

        self.tree = QTreeWidget()
        self.tree.setHeaderLabel("Categorias · entidades · animações")
        self.tree.currentItemChanged.connect(lambda item, _: self.select(item))
        split.addWidget(self.tree)

        mid = QWidget()
        col = QVBoxLayout(mid)
        stages = QHBoxLayout()
        self.original, self.alternative = Stage(), Stage()
        stages.addWidget(self.original)
        stages.addWidget(self.alternative)
        col.addLayout(stages, 1)
        row = QHBoxLayout()
        row.addWidget(button("◀", lambda: self.step(-1)))
        self.play_button = button("▶ Reproduzir", self.toggle)
        row.addWidget(self.play_button)
        row.addWidget(button("▶|", lambda: self.step(1)))
        self.speed = QDoubleSpinBox()
        self.speed.setRange(0.1, 8)
        self.speed.setSingleStep(0.25)
        self.speed.setValue(1)
        self.speed.setPrefix("vel. ")
        row.addWidget(self.speed)
        self.zoom = QSpinBox()
        self.zoom.setRange(1, 16)
        self.zoom.setValue(8)
        self.zoom.setPrefix("zoom ")
        self.zoom.valueChanged.connect(self.redraw)
        row.addWidget(self.zoom)
        self.background = QComboBox()
        self.background.addItems(BACKGROUNDS)
        self.background.textActivated.connect(self.set_background)
        row.addWidget(self.background)
        self.anchor_box = QCheckBox("âncora")
        self.anchor_box.setChecked(True)
        self.anchor_box.toggled.connect(self.redraw)
        row.addWidget(self.anchor_box)
        col.addLayout(row)
        self.counter = QLabel()
        col.addWidget(self.counter)
        split.addWidget(mid)

        tabs = QTabWidget()
        self.tabs = tabs
        split.addWidget(tabs)
        split.setSizes([320, 720, 360])

        page = QWidget()
        form = QFormLayout(page)
        self.category, self.activity = QComboBox(), QComboBox()
        self.category.addItems(tx.CATEGORIES)
        self.activity.addItems(tx.ALL_ACTIVITIES)
        form.addRow("Categoria", self.category)
        form.addRow("Atividade", self.activity)
        form.addRow(button("Salvar classificação", self.classify))
        form.addRow(button("Marcar quadro como revisado", self.mark_reviewed))
        self.info = QPlainTextEdit()
        self.info.setReadOnly(True)
        form.addRow(self.info)
        tabs.addTab(page, "Quadro")

        page = QWidget()
        col = QVBoxLayout(page)
        col.addWidget(QLabel("Componentes (desmarque para ocultar)"))
        self.layers = QListWidget()
        self.layers.itemChanged.connect(lambda _: self.redraw())
        col.addWidget(self.layers, 1)
        col.addWidget(QLabel("Variação de paleta"))
        self.palette = QComboBox()
        self.palette.currentIndexChanged.connect(self.redraw)
        col.addWidget(self.palette)
        self.swatches = QHBoxLayout()
        col.addLayout(self.swatches)
        tabs.addTab(page, "Composição")

        page = QWidget()
        col = QVBoxLayout(page)
        col.addWidget(button("Anexar alternativa HD a este quadro…", self.attach_hd))
        self.anchor_x, self.anchor_y = QSpinBox(), QSpinBox()
        row = QHBoxLayout()
        for box, label in ((self.anchor_x, "x "), (self.anchor_y, "y ")):
            box.setRange(-20000, 20000)
            box.setPrefix("âncora " + label)
            row.addWidget(box)
        col.addLayout(row)
        col.addWidget(button("Aplicar âncora", self.apply_anchor))
        self.state = QComboBox()
        self.state.addItems(tx.APPROVAL)
        col.addWidget(self.state)
        col.addWidget(button("Registrar estado artístico", self.apply_state))
        col.addWidget(button("Exportar manifesto de substituição…", self.export_replacement))
        self.report = QPlainTextEdit()
        self.report.setReadOnly(True)
        col.addWidget(self.report, 1)
        tabs.addTab(page, "HD")

        self.coverage = QPlainTextEdit()
        self.coverage.setReadOnly(True)
        self.coverage.setLineWrapMode(QPlainTextEdit.NoWrap)
        self.coverage.setStyleSheet("font-family:monospace;")
        tabs.addTab(self.coverage, "Cobertura")
        self.setCentralWidget(root)

    # árvore -------------------------------------------------------------
    def fill_tree(self):
        self.tree.clear()
        cats = {}
        for eid in sorted(self.archive.data["entities"]):
            e = self.archive.entity(eid)
            if e["category"] not in cats:
                cats[e["category"]] = QTreeWidgetItem([e["category"]])
            item = QTreeWidgetItem(cats[e["category"]], [e["name"]])
            item.setData(0, Qt.UserRole, ("entity", eid))
            for a in self.archive.animations_of(eid):
                leaf = QTreeWidgetItem(item, [f"{a['name']}  ·  {a['activity']}"])
                leaf.setData(0, Qt.UserRole, ("animation", a["id"]))
        for name in sorted(cats):
            self.tree.addTopLevelItem(cats[name])
            cats[name].setExpanded(True)
        self.coverage.setPlainText(audit.as_text(audit.coverage(self.archive)))

    def select(self, item):
        data = item.data(0, Qt.UserRole) if item else None
        if not data:
            return
        self.stop()
        kind, key = data
        if kind == "animation":
            a = self.archive.animation(key)
            self.anim, self.entity_id, self.steps = key, a["entity"], a["frames"]
            self.activity.setCurrentText(a["activity"])
        else:
            self.anim, self.entity_id = None, key
            self.steps = [{"frame": f["id"], "duration_ms": None} for f in self.archive.frames_of(key)]
            self.activity.setCurrentText(tx.UNKNOWN_ACTIVITY)
        e = self.archive.entity(self.entity_id)
        self.category.setCurrentText(e["category"])
        self.palette.blockSignals(True)
        self.palette.clear()
        self.palette.addItems(["original"] + sorted(e.get("palettes", {})))
        self.palette.blockSignals(False)
        self.pos = 0
        self.load_frame()

    def select_first(self):
        top = self.tree.topLevelItem(0)
        if top and top.childCount():
            child = top.child(0)
            child.setExpanded(True)
            self.tree.setCurrentItem(child.child(0) if child.childCount() else child)

    # quadro -------------------------------------------------------------
    def fid(self):
        return self.steps[self.pos]["frame"] if self.steps else None

    def load_frame(self):
        if not self.steps:
            return
        f = self.archive.frame(self.fid())
        hidden = self.hidden()
        self.layers.blockSignals(True)
        self.layers.clear()
        for i, l in enumerate(f["layers"]):
            flips = ("H" if l["flip_h"] else "") + ("V" if l["flip_v"] else "")
            item = QListWidgetItem(f"{l['name']}  ({l['x']},{l['y']}) z={l['z']} {flips}")
            item.setData(Qt.UserRole, i)
            item.setCheckState(Qt.Unchecked if i in hidden else Qt.Checked)
            self.layers.addItem(item)
        self.layers.blockSignals(False)
        meta = export.records(self.archive, [self.fid()])[0]
        meta["usado_em"] = self.archive.users_of_frame(self.fid())
        meta.pop("palette")
        self.info.setPlainText("\n".join(f"{k}: {v}" for k, v in meta.items()))
        self.fill_swatches(f)
        v = hd.latest(self.archive, self.fid())
        if v:
            if v["anchor"]:
                self.anchor_x.setValue(v["anchor"][0])
                self.anchor_y.setValue(v["anchor"][1])
            self.state.setCurrentText(v["state"])
            r = hd.validate(self.archive, self.fid())
            if self.anim:
                r.update({"sequencia": hd.jitter(self.archive, self.anim)})
            self.report.setPlainText("\n".join(f"{k}: {x}" for k, x in r.items()) +
                                     "\n\nMedição técnica; não é aprovação artística.")
        else:
            self.report.setPlainText("Sem alternativa HD para este quadro.")
        self.redraw()

    def fill_swatches(self, f):
        while self.swatches.count():
            w = self.swatches.takeAt(0).widget()
            if w:
                w.deleteLater()
        for c in (self.archive.images[f["image"]]["palette"] or [])[:16]:
            s = QLabel()
            s.setFixedSize(16, 16)
            s.setStyleSheet("background:#%02x%02x%02x;border:1px solid #888;" % tuple(c))
            self.swatches.addWidget(s)

    def hidden(self):
        return {self.layers.item(i).data(Qt.UserRole) for i in range(self.layers.count())
                if self.layers.item(i).checkState() == Qt.Unchecked}

    def redraw(self, *_):
        if not self.steps:
            return
        f = self.archive.frame(self.fid())
        name = self.palette.currentText()
        pal = self.archive.entity(self.entity_id).get("palettes", {}).get(name)
        try:
            im = render_frame(self.archive, self.fid(), self.hidden(), pal)
        except ValueError as exc:
            self.counter.setText(str(exc))
            return
        zoom = self.zoom.value()
        for stage in (self.original, self.alternative):
            stage.show_anchor = self.anchor_box.isChecked()
        self.original.zoom, self.original.title = zoom, f"Original {im.width}×{im.height}"
        self.original.show_image(im, f["anchor"])
        v = hd.latest(self.archive, self.fid())
        if v:
            alt = self.archive.open_image(v["image"])
            k = v["factor"] or max(1, round(alt.width / im.width))
            self.alternative.zoom = zoom / k
            self.alternative.title = f"HD {alt.width}×{alt.height} · v{v['version']} · {v['state']}"
            self.alternative.show_image(alt, v["anchor"])
        else:
            self.alternative.title = "HD: sem alternativa"
            self.alternative.show_image(None, None)
        d = self.steps[self.pos]["duration_ms"]
        self.counter.setText(f"Quadro {self.pos + 1}/{len(self.steps)} · {self.fid()} · "
                             f"{str(d) + ' ms' if d else 'duração não informada (usa 100 ms)'}")

    def step(self, delta):
        if self.steps:
            self.pos = (self.pos + delta) % len(self.steps)
            self.load_frame()

    def toggle(self):
        if self.timer.isActive():
            self.stop()
        elif self.anim:
            self.play_button.setText("⏸ Pausar")
            self.timer.start(self.delay())

    def stop(self):
        self.timer.stop()
        self.play_button.setText("▶ Reproduzir")

    def delay(self):
        return max(10, int((self.steps[self.pos]["duration_ms"] or 100) / self.speed.value()))

    def tick(self):
        self.step(1)
        self.timer.start(self.delay())

    def set_background(self, name):
        if name == "imagem...":
            path, _ = QFileDialog.getOpenFileName(self, "Fundo de teste", "", "Imagens (*.png *.jpg)")
            if not path:
                return
            self.original.custom = self.alternative.custom = QPixmap(path)
        self.original.background = self.alternative.background = name
        self.original.update()
        self.alternative.update()

    # ações --------------------------------------------------------------
    def open_editor(self):
        if not self.steps:
            return
        from .gridgui import Editor
        self.stop()
        self.editor = Editor(self.archive, self.anim or self.fid(), 0 if self.anim is None else self.pos)
        self.editor.show()
    def open_dashboard(self):
        from .dashboard import Dashboard
        from .gridgui import Editor

        def edit(archive, fid, scale):
            self.editor = Editor(archive, fid)
            self.editor.change_scale(f"X{scale}")
            self.editor.show()
        self.dashboard = Dashboard(self.archive, edit)
        self.dashboard.show()

    def guard(self, action):
        try:
            self.archive.reload()
            action()
            return True
        except (OSError, ValueError, KeyError, IndexError, ImportError) as exc:
            QMessageBox.warning(self, "Rainbow Shell Asset Studio", str(exc))
            return False

    def classify(self):
        if not self.entity_id:
            return

        def go():
            self.archive.override(self.entity_id, category=self.category.currentText())
            if self.anim:
                self.archive.override(self.anim, activity=self.activity.currentText())
            self.archive.save()
            self.fill_tree()
        self.guard(go)

    def mark_reviewed(self):
        if self.steps:
            self.guard(lambda: (self.archive.override(self.fid(), reviewed=True), self.archive.save(),
                                self.fill_tree()))

    def import_folder(self):
        path = QFileDialog.getExistingDirectory(self, "Pasta da fonte autorizada")
        if not path:
            return
        ok = QMessageBox.question(self, "Autorização", "Você tem autorização para usar este material?")
        if ok == QMessageBox.Yes:
            self.guard(lambda: (importers.import_path(self.archive, path, authorized=True), self.archive.save(),
                                self.fill_tree()))

    def import_rom(self):
        rom, _ = QFileDialog.getOpenFileName(self, "Sua ROM de Chrono Trigger (SNES USA)", "",
                                             "ROM (*.sfc *.smc)")
        if not rom:
            return
        motor = QFileDialog.getExistingDirectory(self, "Pasta motor/ do seu ctport")
        if not motor:
            return
        ask = "Você tem autorização para usar esta ROM? Os recursos extraídos ficam só neste computador."
        if QMessageBox.question(self, "Autorização", ask) != QMessageBox.Yes:
            return
        from .ct_adapter import import_ct

        def progress(i, total):
            self.setWindowTitle(f"Importando {i}/{total}…")
            QApplication.processEvents()

        def go():
            n = import_ct(self.archive, rom, motor, authorized=True, progress=progress)
            self.archive.save()
            self.fill_tree()
            QMessageBox.information(self, "Importação", f"{n} quadros importados. Veja a aba Cobertura.")
        QApplication.setOverrideCursor(Qt.WaitCursor)
        try:
            self.guard(go)
        finally:
            QApplication.restoreOverrideCursor()
            self.setWindowTitle("Rainbow Shell Asset Studio")

    def load_demo(self):
        def go():
            with tempfile.TemporaryDirectory() as tmp:
                importers.import_path(self.archive, demo.build(Path(tmp) / "demo"), authorized=True)
            self.archive.save()
            self.fill_tree()
            self.select_first()
        self.guard(go)

    def attach_hd(self):
        if not self.steps:
            return
        path, _ = QFileDialog.getOpenFileName(self, "Alternativa HD", "", "PNG (*.png)")
        if path:
            self.guard(lambda: (hd.attach(self.archive, self.fid(), path), self.archive.save(), self.load_frame()))

    def apply_anchor(self):
        self.guard(lambda: (hd.set_anchor(self.archive, self.fid(), (self.anchor_x.value(), self.anchor_y.value())),
                            self.archive.save(), self.load_frame()))

    def apply_state(self):
        self.guard(lambda: (hd.set_state(self.archive, self.fid(), self.state.currentText()), self.archive.save(),
                            self.load_frame(), self.fill_tree()))

    def export_selection(self):
        if not self.steps:
            return
        path = QFileDialog.getExistingDirectory(self, "Escolha uma pasta VAZIA")
        if path:
            ids = [s["frame"] for s in self.steps]
            self.guard(lambda: export.export_tree(self.archive, path, frame_ids=ids, animated=("gif", "webp")))

    def export_zips(self):
        path = QFileDialog.getExistingDirectory(self, "Escolha uma pasta VAZIA")
        if path:
            self.guard(lambda: export.export_all_zips(self.archive, path))

    def export_replacement(self):
        path, _ = QFileDialog.getSaveFileName(self, "Manifesto de substituição", "substituicao.zip", "ZIP (*.zip)")
        if path:
            self.guard(lambda: hd.replacement_manifest(self.archive, path))


def run(catalog=None):
    app = QApplication.instance() or QApplication(sys.argv[:1])
    app.setStyleSheet(STYLE)
    if not catalog:
        catalog = QFileDialog.getExistingDirectory(None, "Pasta do catálogo (nova ou existente)")
        if not catalog:
            return 0
    window = Window(Path(catalog))
    window.show()
    window.select_first()
    return app.exec()
