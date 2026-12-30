"""Janela do editor de malhas."""
from PIL import Image
from PySide6.QtCore import QPoint, Qt, QTimer
from PySide6.QtGui import QColor, QKeySequence, QPainter, QPen, QShortcut
from PySide6.QtWidgets import (QCheckBox, QColorDialog, QComboBox, QFileDialog, QHBoxLayout, QInputDialog, QLabel,
                               QListWidget, QMainWindow, QMessageBox, QPushButton, QSlider, QSpinBox, QVBoxLayout,
                               QWidget)

from . import assistant as ai, production, editor as ed, export, hd, taxonomy as tx
from .gui import RAINBOW, Stage, button, pixmap

TOOLS = ["lapis", "pincel", "borracha", "balde", "conta-gotas", "linha", "retangulo", "elipse",
         "selecao_retangular", "selecao_livre", "mover", "mao"]


class Canvas(QWidget):
    def __init__(self, owner):
        super().__init__()
        self.owner, self.cell, self.pan, self.points, self.drag = owner, 8, QPoint(20, 20), [], None
        self.grid = {"major": [True, QColor("#ffd166"), 200], "minor": [True, QColor("#8d86b8"), 90]}
        self.setMinimumSize(520, 420)

    def pos_cell(self, e):
        p = e.position()
        return (int((p.x() - self.pan.x()) // self.cell), int((p.y() - self.pan.y()) // self.cell))

    def paintEvent(self, _):
        o, p = self.owner, QPainter(self)
        p.setRenderHint(QPainter.SmoothPixmapTransform, False)
        p.fillRect(self.rect(), QColor("#0d0b18"))
        w, h = o.doc.size
        x0, y0, c = self.pan.x(), self.pan.y(), self.cell
        for y in range(0, h, o.scale):
            for x in range(0, w, o.scale):
                p.fillRect(x0 + x * c, y0 + y * c, o.scale * c, o.scale * c,
                           QColor("#55536a" if (x + y) // o.scale % 2 else "#3b394f"))
        if o.onion_image is not None:
            p.drawPixmap(x0, y0, w * c, h * c, o.onion_image)
        p.drawPixmap(x0, y0, w * c, h * c, o.image)
        for kind, step in (("minor", 1), ("major", o.scale)):
            visible, color, alpha = self.grid[kind]
            if not visible or (kind == "minor" and c < 4):
                continue
            color = QColor(color)
            color.setAlpha(alpha)
            p.setPen(QPen(color, 1))
            for x in range(0, w + 1, step):
                p.drawLine(x0 + x * c, y0, x0 + x * c, y0 + h * c)
            for y in range(0, h + 1, step):
                p.drawLine(x0, y0 + y * c, x0 + w * c, y0 + y * c)
        if o.doc.selection is not None and o.doc.selection.getbbox():
            a, b, d, e = o.doc.selection.getbbox()
            p.setPen(QPen(QColor("#ff5d73"), 2, Qt.DashLine))
            p.drawRect(x0 + a * c, y0 + b * c, (d - a) * c, (e - b) * c)
        if o.doc.anchor:
            ax, ay = x0 + o.doc.anchor[0] * c, y0 + o.doc.anchor[1] * c
            p.setPen(QPen(QColor("#06d6a0"), 2))
            p.drawLine(ax - 9, ay, ax + 9, ay)
            p.drawLine(ax, ay - 9, ax, ay + 9)
        if self.points:
            p.setPen(QPen(QColor("#ffffff"), 1, Qt.DotLine))
            pts = [QPoint(x0 + x * c + c // 2, y0 + y * c + c // 2) for x, y in self.points]
            for a, b in zip(pts, pts[1:]):
                p.drawLine(a, b)

    def wheelEvent(self, e):
        old, new = self.cell, max(1, min(64, self.cell + (1 if e.angleDelta().y() > 0 else -1)))
        at = e.position().toPoint()
        self.pan = at - (at - self.pan) * (new / old)
        self.cell = new
        self.update()

    def mousePressEvent(self, e):
        if e.button() == Qt.MiddleButton or self.owner.tool.currentText() == "mao":
            self.drag = e.position().toPoint()
            return
        if e.button() == Qt.LeftButton:
            self.points = [self.pos_cell(e)]

    def mouseMoveEvent(self, e):
        if self.drag is not None:
            now = e.position().toPoint()
            self.pan += now - self.drag
            self.drag = now
        elif self.points:
            self.points.append(self.pos_cell(e))
        self.update()

    def mouseReleaseEvent(self, e):
        if self.drag is not None:
            self.drag = None
            return
        if self.points:
            points, self.points = self.points + [self.pos_cell(e)], []
            self.owner.apply_tool(points)


class Editor(QMainWindow):
    def __init__(self, archive, key, index=0):
        super().__init__()
        self.archive, self.key, self.scale, self.index = archive, key, 4, index
        self.color, self.onion_image, self.clip = (255, 255, 255, 255), None, None
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.tick)
        self.play_index = 0
        self.setWindowTitle(f"Editor de malhas · {key}")
        self.resize(1300, 860)
        self._build()
        self.load()

    def _build(self):
        root = QWidget()
        outer = QVBoxLayout(root)
        bar = QLabel()
        bar.setStyleSheet(RAINBOW)
        outer.addWidget(bar)

        def row(*widgets):
            h = QHBoxLayout()
            for w in widgets:
                h.addWidget(w)
            h.addStretch()
            outer.addLayout(h)
            return h

        self.scale_box = QComboBox()
        self.scale_box.addItems(["X2", "X4", "X8"])
        self.scale_box.setCurrentText("X4")
        self.scale_box.textActivated.connect(self.change_scale)
        self.tool = QComboBox()
        self.tool.addItems(TOOLS)
        self.size_box = QSpinBox()
        self.size_box.setRange(1, 64)
        self.size_box.setValue(3)
        self.size_box.setPrefix("pincel ")
        self.filled, self.mirror = QCheckBox("preenchida"), QCheckBox("simetria")
        self.color_button = button("cor", self.choose_color)
        row(QLabel("Malha"), self.scale_box, self.tool, self.size_box, self.filled, self.mirror, self.color_button,
            button("↶ Desfazer", lambda: self.run(self.doc.undo)), button("↷ Refazer", lambda: self.run(self.doc.redo)),
            button("Espelhar ↔", lambda: self.run(lambda: self.doc.flip(True))),
            button("Espelhar ↕", lambda: self.run(lambda: self.doc.flip(False))),
            button("Copiar seleção", self.copy), button("Colar", self.paste),
            button("Apagar seleção", lambda: self.run(self.doc.clear_selection_pixels)),
            button("Desmarcar", lambda: self.run(self.doc.deselect)))

        self.transfer_box = QComboBox()
        self.transfer_box.addItems(["2 → 4", "2 → 8", "4 → 8", "8 → 4", "8 → 2", "4 → 2"])
        self.method = QComboBox()
        self.method.addItems(["maioria", "vizinho"])
        toggles = []
        for kind, label in (("major", "linhas do pixel original"), ("minor", "subdivisões")):
            check = QCheckBox(label)
            check.setChecked(True)
            check.toggled.connect(lambda on, k=kind: self.set_grid(k, 0, on))
            color = button("cor", lambda k=kind: self.grid_color(k))
            alpha = QSlider(Qt.Horizontal)
            alpha.setRange(0, 255)
            alpha.setValue(200 if kind == "major" else 90)
            alpha.setFixedWidth(80)
            alpha.valueChanged.connect(lambda v, k=kind: self.set_grid(k, 2, v))
            toggles += [check, color, alpha]
        row(self.transfer_box, self.method, button("Transferir (com prévia)…", self.do_transfer),
            button("Restaurar original", lambda: self.run(self.doc.restore_reference)), *toggles)

        middle = QHBoxLayout()
        outer.addLayout(middle, 1)
        self.canvas = Canvas(self)
        middle.addWidget(self.canvas, 1)
        side = QVBoxLayout()
        middle.addLayout(side)
        side.addWidget(QLabel("Camadas (topo = frente)"))
        self.layers = QListWidget()
        self.layers.setFixedWidth(250)
        self.layers.currentRowChanged.connect(self.pick_layer)
        side.addWidget(self.layers)
        for text, fn in (("+ camada", lambda: self.doc.add_layer()), ("− camada", lambda: self.doc.remove_layer()),
                         ("subir", lambda: self.doc.move_layer(1)), ("descer", lambda: self.doc.move_layer(-1)),
                         ("mostrar/ocultar", self.toggle_layer)):
            side.addWidget(button(text, lambda f=fn: self.run(f)))
        side.addWidget(button("opacidade da camada…", self.layer_opacity))
        side.addWidget(QLabel("Paleta"))
        self.palette = QComboBox()
        self.palette.activated.connect(lambda i: self.set_color(tuple(self.doc.palette[i])))
        side.addWidget(self.palette)
        side.addWidget(button("adicionar cor atual", lambda: self.run(lambda: self.doc.add_color(self.color))))
        self.state = QComboBox()
        self.state.addItems(tx.APPROVAL)
        self.state.textActivated.connect(lambda s: self.run(lambda: self.doc.set_state(s)))
        side.addWidget(QLabel("Estado desta resolução"))
        side.addWidget(self.state)
        side.addWidget(button("Enviar como alternativa HD", self.send_hd))
        side.addWidget(button("Exportar esta sequência (ZIP)…", lambda: self.export_zip([self.scale])))
        side.addWidget(button("Exportar X2+X4+X8 (ZIP)…", lambda: self.export_zip(ed.SCALES)))
        side.addStretch()

        self.compare = []
        compare = QHBoxLayout()
        for name in ("Original", "X2", "X4", "X8"):
            s = Stage()
            s.title, s.zoom = name, 1
            s.setMinimumSize(150, 150)
            s.setMaximumHeight(170)
            compare.addWidget(s)
            self.compare.append(s)
        outer.addLayout(compare)

        self.counter = QLabel()
        self.duration = QSpinBox()
        self.duration.setRange(10, 10000)
        self.duration.setValue(100)
        self.duration.setSuffix(" ms")
        self.duration.editingFinished.connect(self.set_duration)
        self.onion = QCheckBox("mesa de luz")
        self.onion.toggled.connect(lambda _: self.refresh())
        self.play = QPushButton("▶")
        self.play.clicked.connect(self.toggle_play)
        row(button("◀", lambda: self.go(-1)), self.play, button("▶|", lambda: self.go(1)), self.counter,
            self.duration, self.onion, button("Duplicar quadro", lambda: self.line_op(self.line.duplicate)),
            button("Remover da sequência", lambda: self.line_op(self.line.remove)),
            button("Desfazer sequência", lambda: self.line_op(lambda _: self.line.undo())))
        self.mode = QComboBox()
        self.mode.addItems(ai.MODES)
        self.provider = QComboBox()
        self.provider.addItems(["filtros", "comfyui"])
        self.intensity = QSlider(Qt.Horizontal)
        self.intensity.setRange(0, 100)
        self.intensity.setValue(100)
        self.intensity.setFixedWidth(90)
        self.keep_shape, self.keep_palette = QCheckBox("manter silhueta"), QCheckBox("manter paleta")
        self.keep_shape.setChecked(True)
        self.keep_palette.setChecked(True)
        self.options = QComboBox()
        self.options.setMinimumWidth(190)
        row(QLabel("Assistente"), self.mode, self.provider, QLabel("intensidade"), self.intensity, self.keep_shape,
            self.keep_palette, button("Gerar candidato", self.generate))
        row(QLabel("Candidatos"), self.options,
            button("Comparar/aplicar…", self.apply_candidate), button("Descartar", self.discard_candidate),
            button("Travar seleção", self.lock_selection), button("Destravar", lambda: self.run(
                lambda: ai.lock_region(self.doc, clear=True))),
            button("Revisar animação…", self.review), button("Excluir versão X…", self.delete_version))
        self.setCentralWidget(root)
        QShortcut(QKeySequence.Undo, self, lambda: self.run(self.doc.undo))
        QShortcut(QKeySequence.Redo, self, lambda: self.run(self.doc.redo))

    # estado --------------------------------------------------------------
    def load(self):
        self.line = ed.Timeline(self.archive, self.key, self.scale)
        self.index = min(self.index, len(self.line.steps) - 1)
        self.doc = self.line.document(self.index)
        self.fit()
        self.refresh()

    def fit(self):
        w, h = self.doc.size
        c = self.canvas
        c.cell = max(1, min(32, (max(c.width(), c.minimumWidth()) - 40) // w,
                            (max(c.height(), c.minimumHeight()) - 40) // h))
        c.pan = QPoint(20, 20)

    def refresh(self):
        self.image = pixmap(self.doc.flatten())
        self.onion_image = pixmap(ed.light_table(self.line, self.index)) if self.onion.isChecked() else None
        self.layers.blockSignals(True)
        self.layers.clear()
        for l in reversed(self.doc.layers):
            self.layers.addItem(f"{'●' if l['visible'] else '○'} {l['name']}  {round(l['opacity'] * 100)}%")
        self.layers.setCurrentRow(len(self.doc.layers) - 1 - self.doc.active)
        self.layers.blockSignals(False)
        self.palette.clear()
        for c in self.doc.palette:
            self.palette.addItem("#%02x%02x%02x" % tuple(c[:3]))
            self.palette.setItemData(self.palette.count() - 1, QColor(*c), Qt.DecorationRole)
        self.state.setCurrentText(self.doc.state)
        self.options.clear()
        for c in ai.candidates(self.doc):
            self.options.addItem(f"{c['mode']} · {c['provider']} · {c['when'][11:19]}", c["id"])
        step = self.line.steps[self.index]
        self.duration.setValue(step["duration_ms"] or 100)
        self.counter.setText(f"Quadro {self.index + 1}/{len(self.line.steps)} · X{self.scale} · "
                             f"{self.doc.logical_size[0]}×{self.doc.logical_size[1]} → "
                             f"{self.doc.size[0]}×{self.doc.size[1]}")
        self.show_compare(self.index)
        self.canvas.update()

    def show_compare(self, i):
        """As quatro versões do mesmo passo, no mesmo tamanho lógico."""
        step = self.line.steps[i % len(self.line.steps)]
        frame = self.archive.frame(step["frame"])
        base = self.archive.open_image(frame["image"])
        zoom = max(1, min(8, 104 // max(base.size)))
        images = [base] + [ed.Document(self.archive, step["frame"], s, step["cell"]).flatten() for s in ed.SCALES]
        for stage, im, k in zip(self.compare, images, (1,) + ed.SCALES):
            stage.zoom = zoom / k
            a = frame["anchor"]
            stage.show_image(im, None if a is None else [a[0] * k, a[1] * k])

    def run(self, action):
        try:
            self.archive.reload()
            action()
        except (OSError, ValueError, KeyError, IndexError) as exc:
            QMessageBox.warning(self, "Editor de malhas", str(exc))
        self.refresh()

    def apply_tool(self, pts):
        tool, color, d = self.tool.currentText(), self.color, self.doc
        a, b = pts[0], pts[-1]
        mirror = self.mirror.isChecked()
        if tool == "conta-gotas":
            if 0 <= b[0] < d.size[0] and 0 <= b[1] < d.size[1]:
                self.set_color(d.pick(*b))
            return
        actions = {
            "lapis": lambda: d.stroke(pts, color, 1, mirror),
            "pincel": lambda: d.stroke(pts, color, self.size_box.value(), mirror),
            "borracha": lambda: d.stroke(pts, ed.CLEAR, self.size_box.value(), mirror),
            "balde": lambda: d.fill(a[0], a[1], color),
            "linha": lambda: d.shape("linha", *a, *b, color),
            "retangulo": lambda: d.shape("retangulo", *a, *b, color, self.filled.isChecked()),
            "elipse": lambda: d.shape("elipse", *a, *b, color, self.filled.isChecked()),
            "selecao_retangular": lambda: d.select_rect(*a, *b),
            "selecao_livre": lambda: d.select_free(pts),
            "mover": lambda: d.move(b[0] - a[0], b[1] - a[1]),
        }
        if tool in actions:
            self.run(actions[tool])

    def set_color(self, c):
        self.color = tuple(c)
        self.color_button.setStyleSheet("background:rgba(%d,%d,%d,%d);" % self.color)

    def choose_color(self):
        c = QColorDialog.getColor(QColor(*self.color), self, "Cor", QColorDialog.ShowAlphaChannel)
        if c.isValid():
            self.set_color((c.red(), c.green(), c.blue(), c.alpha()))

    def copy(self):
        self.clip = self.doc.copy_selection()

    def paste(self):
        if self.clip is not None:
            self.run(lambda: self.doc.paste(self.clip))

    def set_grid(self, kind, slot, value):
        self.canvas.grid[kind][slot] = value
        self.canvas.update()

    def grid_color(self, kind):
        c = QColorDialog.getColor(self.canvas.grid[kind][1], self)
        if c.isValid():
            self.set_grid(kind, 1, c)

    def pick_layer(self, row):
        if row >= 0:
            self.doc.active = len(self.doc.layers) - 1 - row

    def toggle_layer(self):
        self.doc.set_layer(visible=not self.doc.layers[self.doc.active]["visible"])

    def layer_opacity(self):
        v, ok = QInputDialog.getInt(self, "Opacidade", "%", round(self.doc.layers[self.doc.active]["opacity"] * 100),
                                    0, 100)
        if ok:
            self.run(lambda: self.doc.set_layer(opacity=v / 100))

    def change_scale(self, text):
        self.scale = int(text[1:])
        self.scale_box.setCurrentText(text)
        self.load()

    def do_transfer(self):
        src, dst = (int(x) for x in self.transfer_box.currentText().split(" → "))
        step = self.line.steps[self.index]
        preview = ed.transfer_preview(self.archive, step["frame"], src, dst, step["cell"], self.method.currentText())
        box = QMessageBox(self)
        box.setWindowTitle("Prévia")
        box.setText(f"Substituir a versão X{dst} deste quadro pela X{src}? (dá para desfazer)")
        zoom = max(1, 320 // max(preview.size))
        box.setIconPixmap(pixmap(preview).scaled(preview.width * zoom, preview.height * zoom))
        box.setStandardButtons(QMessageBox.Yes | QMessageBox.Cancel)
        if box.exec() == QMessageBox.Yes:
            self.run(lambda: ed.transfer(self.archive, step["frame"], src, dst, step["cell"],
                                         self.method.currentText()))
            self.change_scale(f"X{dst}")

    def go(self, delta):
        self.index = (self.index + delta) % len(self.line.steps)
        self.doc = self.line.document(self.index)
        self.refresh()

    def line_op(self, op):
        self.run(lambda: op(self.index))
        self.index = min(self.index, len(self.line.steps) - 1)
        self.doc = self.line.document(self.index)
        self.refresh()

    def set_duration(self):
        if self.duration.value() != (self.line.steps[self.index]["duration_ms"] or 100):
            self.run(lambda: self.line.set_duration(self.index, self.duration.value()))

    def toggle_play(self):
        if self.timer.isActive():
            self.timer.stop()
            self.play.setText("▶")
            self.show_compare(self.index)
        else:
            self.play_index = self.index
            self.play.setText("⏸")
            self.timer.start(self.line.steps[self.index]["duration_ms"] or 100)

    def tick(self):
        self.play_index = (self.play_index + 1) % len(self.line.steps)
        self.show_compare(self.play_index)
        self.timer.setInterval(self.line.steps[self.play_index]["duration_ms"] or 100)

    def generate(self):
        params = ai.Params(intensity=self.intensity.value() / 100, keep_silhouette=self.keep_shape.isChecked(),
                           keep_palette=self.keep_palette.isChecked())
        kw = {}
        if self.provider.currentText() == "comfyui":
            flow, _ = QFileDialog.getOpenFileName(self, "Fluxo do ComfyUI (formato API)", "", "JSON (*.json)")
            if not flow:
                return
            kw = {"provider": "comfyui", "workflow": flow, "comfy": ai.Comfy()}
        QApplication.setOverrideCursor(Qt.WaitCursor)
        try:
            self.run(lambda: ai.generate(self.doc, self.mode.currentText(), params, **kw))
        finally:
            QApplication.restoreOverrideCursor()

    def apply_candidate(self):
        cid = self.options.currentData()
        if not cid:
            return
        now, new = self.doc.flatten(), ai.candidate_image(self.doc, cid)
        both = Image.new("RGBA", (now.width * 2 + self.doc.scale, now.height), (40, 40, 48, 255))
        both.alpha_composite(now, (0, 0))
        both.alpha_composite(new, (now.width + self.doc.scale, 0))
        zoom = max(1, 560 // both.width)
        box = QMessageBox(self)
        box.setWindowTitle("Atual × candidato")
        box.setText("Esquerda: atual. Direita: candidato. Aplicar? (dá para desfazer)"
                    + ("\nATENÇÃO: este recurso está APROVADO e perderá a aprovação." if self.doc.state == "aprovado"
                       else ""))
        box.setIconPixmap(pixmap(both).scaled(both.width * zoom, both.height * zoom))
        box.setStandardButtons(QMessageBox.Yes | QMessageBox.Cancel)
        if box.exec() == QMessageBox.Yes:
            self.run(lambda: ai.apply_candidate(self.doc, cid, over_approved=True))

    def discard_candidate(self):
        if self.options.currentData():
            self.run(lambda: ai.discard_candidate(self.doc, self.options.currentData()))

    def lock_selection(self):
        box = self.doc.selection.getbbox() if self.doc.selection is not None else None
        if not box:
            return QMessageBox.information(self, "Travar", "Selecione uma região primeiro.")
        self.run(lambda: ai.lock_region(self.doc, (box[0], box[1], box[2] - 1, box[3] - 1)))

    def review(self):
        r = ai.review_animation(self.archive, self.key, self.scale)
        lines = [f"quadro {i + 1}: silhueta {x['silhouette_iou']:.0%}, cores novas {x['new_colors']}"
                 for i, x in enumerate(r["frames"])]
        lines.append(f"oscilação máxima: {r['max_jitter']} px lógicos" + (" — INSTÁVEL" if r["unstable"] else ""))
        QMessageBox.information(self, "Consistência da animação", "\n".join(lines[:40]))

    def delete_version(self):
        fid = self.line.steps[self.index]["frame"]
        ask = f"Excluir a versão X{self.scale} deste recurso? Vai para producao/lixeira; o original fica."
        if QMessageBox.question(self, "Excluir", ask) == QMessageBox.Yes:
            self.run(lambda: production.delete_alternative(self.archive, fid, self.scale))
            self.load()

    def send_hd(self):
        step = self.line.steps[self.index]
        self.doc.save()
        self.run(lambda: (hd.attach(self.archive, step["frame"], self.doc.dir / "imagem.png",
                                    note=f"editor X{self.scale}"), self.archive.save()))

    def export_zip(self, scales):
        path, _ = QFileDialog.getSaveFileName(self, "ZIP", "malhas.zip", "ZIP (*.zip)")
        if path:
            self.run(lambda: export.write_zip(path, (item for s in scales
                                                     for item in ed.export_items(self.archive, [self.key], s))))
