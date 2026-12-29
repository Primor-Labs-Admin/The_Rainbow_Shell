"""Painel de Produção e Cobertura Gráfica (M13). Todos os números vêm de production.Board."""
from pathlib import Path

from PySide6.QtCore import QTimer, Qt
from PySide6.QtGui import QColor
from PySide6.QtWidgets import (QAbstractItemView, QComboBox, QFileDialog, QGridLayout, QHBoxLayout, QHeaderView,
                               QInputDialog, QLabel, QLineEdit, QListWidget, QListWidgetItem, QMainWindow,
                               QMessageBox, QPushButton, QSplitter, QTableWidget, QTableWidgetItem, QTabWidget,
                               QTreeWidget, QTreeWidgetItem, QVBoxLayout, QWidget)

from . import discovery, package, production as prod, taxonomy as tx
from .model import Archive
from .safety import new_file

TOTALS = (("recursos_identificados", "Recursos identificados"), ("entidades", "Entidades"),
          ("animacoes", "Animações"), ("quadros_unicos", "Quadros únicos"), ("elegiveis", "Elegíveis"),
          ("classificados", "Classificados"), ("nao_classificados", "Não classificados"))
ANY = "(todos)"


def chip(text, color):
    item = QTableWidgetItem(text)
    item.setForeground(QColor(color))
    item.setTextAlignment(Qt.AlignCenter)
    return item


class Dashboard(QMainWindow):
    def __init__(self, archive, on_open=None):
        super().__init__()
        self.archive = archive if isinstance(archive, Archive) else Archive(archive)
        self.root, self.on_open = self.archive.root, on_open
        self.seen, self.shown, self.query = None, [], {}
        self.setWindowTitle("Produção e cobertura gráfica")
        self.resize(1300, 820)
        self._build()
        self.refresh()
        self.timer = QTimer(self)                       # atualização sozinha, inclusive vinda da linha de comando
        self.timer.timeout.connect(self.poll)
        self.timer.start(700)

    def _build(self):
        page = QWidget()
        outer = QVBoxLayout(page)
        grid = QGridLayout()
        self.total_buttons = {}
        for i, (key, label) in enumerate(TOTALS):
            b = QPushButton()
            b.clicked.connect(lambda _=False, k=key: self.open_total(k))
            grid.addWidget(b, 0, i)
            self.total_buttons[key] = (b, label)
        outer.addLayout(grid)
        self.coverage = QLabel()
        self.coverage.setWordWrap(True)
        outer.addWidget(self.coverage)

        self.states = QTableWidget(len(prod.STATES) + 4, 3)
        self.rows = list(prod.STATES) + ["alternativas", "aprovados", "testados", "pendentes"]
        names = [prod.LABELS[s] for s in prod.STATES] + ["Total de alternativas", "Aprovados (inclui testados)",
                                                        "Testados no carregador", "Pendentes"]
        self.states.setHorizontalHeaderLabels(["X2", "X4", "X8"])
        self.states.setVerticalHeaderLabels(names)
        self.states.horizontalHeader().setSectionResizeMode(QHeaderView.Stretch)
        self.states.setEditTriggers(QAbstractItemView.NoEditTriggers)
        self.states.cellClicked.connect(self.open_cell)
        self.indicators = QLabel()

        filters = QHBoxLayout()
        self.f = {}

        def combo(name, values):
            box = QComboBox()
            for text, data in values:
                box.addItem(text, data)
            box.activated.connect(lambda _: self.apply_filters())
            filters.addWidget(box)
            self.f[name] = box

        combo("category", [("Categoria " + ANY, None)] + [(c, c) for c in tx.CATEGORIES])
        combo("scale", [("Resolução " + ANY, None)] + [(f"X{k}", k) for k in prod.SCALES])
        combo("state", [("Estado " + ANY, None)] + [(prod.LABELS[s], s) for s in prod.STATES])
        combo("method", [("Método " + ANY, None), ("manual", "manual"), ("filtro", "filtro"), ("IA", "ia"),
                         ("importado", "importado")])
        combo("integration", [("Integração " + ANY, None), ("integrado", "integrado"),
                              ("não integrado", "nao")])
        for name, hint in (("text", "buscar nome ou identificador"), ("since", "de AAAA-MM-DD"),
                           ("until", "até AAAA-MM-DD")):
            edit = QLineEdit()
            edit.setPlaceholderText(hint)
            edit.editingFinished.connect(self.apply_filters)
            filters.addWidget(edit)
            self.f[name] = edit

        split = QSplitter()
        tabs = QTabWidget()
        first = QWidget()
        col = QVBoxLayout(first)
        col.addWidget(self.indicators)
        col.addWidget(self.states)
        tabs.addTab(first, "Por resolução")
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["Categoria › entidade › animação › quadro", "X2", "X4", "X8"])
        self.tree.setColumnWidth(0, 380)
        self.tree.itemClicked.connect(self.open_node)
        self.tree.itemExpanded.connect(self.expand)
        tabs.addTab(self.tree, "Hierarquia")
        self.packs = QTreeWidget()
        self.packs.setHeaderLabels(["Pacote de mod", "X2", "X4", "X8"])
        self.packs.itemClicked.connect(self.open_node)
        tabs.addTab(self.packs, "Pacotes")
        self.incomplete = QTreeWidget()
        self.incomplete.setHeaderLabels(["Animação incompleta › quadros que faltam"])
        self.incomplete.itemClicked.connect(self.open_node)
        tabs.addTab(self.incomplete, "Incompletas")
        split.addWidget(tabs)
        right = QWidget()
        col = QVBoxLayout(right)
        self.list_title = QLabel("Clique em um contador")
        col.addWidget(self.list_title)
        self.list = QListWidget()
        self.list.itemDoubleClicked.connect(self.open_resource)
        col.addWidget(self.list)
        split.addWidget(right)
        split.setSizes([800, 480])
        outer.addLayout(filters)
        outer.addWidget(split, 1)
        actions = QHBoxLayout()
        for text, fn in (("Exportar histórico (JSON/CSV)…", self.export_history),
                         ("Relatório…", self.save_report), ("Procurar novos…", self.find_new), ("Gerar pacote .trsmod…", self.make_package),
                         ("Testar pacote no carregador…", self.test_package)):
            b = QPushButton(text)
            b.clicked.connect(fn)
            actions.addWidget(b)
        actions.addStretch()
        outer.addLayout(actions)
        self.setCentralWidget(page)

    # atualização --------------------------------------------------------------
    def poll(self):
        if prod.revision(self.root) != self.seen:
            self.refresh()

    def refresh(self):
        self.archive.reload()
        self.seen = prod.revision(self.root)
        self.board = prod.Board(self.archive)
        if self.archive.frames:
            self.board.record_today()
        b = self.board
        for key, value in b.totals().items():
            button, label = self.total_buttons[key]
            button.setText(f"{value}\n{label}")
        cov = b.coverage()
        pct = cov["classificados_pct_dos_identificados"]
        self.coverage.setText(f"CATALOGAÇÃO — {cov['identificados']} quadros únicos identificados; "
                              f"{'—' if pct is None else str(pct) + '%'} deles classificados. {cov['aviso']}"
                              + (f"  Lacunas conhecidas: {'; '.join(cov['lacunas'])}" if cov["lacunas"] else ""))
        progress = b.progress()
        text = []
        for column, k in enumerate(prod.SCALES):
            v = progress[k]
            for row, name in enumerate(self.rows):
                value = v["estados"][name] if name in prod.STATES else v[name]
                self.states.setItem(row, column, chip(str(value), prod.COLORS.get(name, "#eeeeee")))
            art = "—" if v["producao_pct"] is None else f"{v['producao_pct']}%"
            integ = "—" if v["integracao_pct"] is None else f"{v['integracao_pct']}%"
            text.append(f"X{k}: produção artística {art} · integração ao motor {integ} (de {v['total']})")
        self.indicators.setText("\n".join(text))
        self.fill_tree()
        self.fill_others()
        if self.query:
            self.show_list(self.query["title"], b.select(**self.query["filters"]), self.query)

    def cells(self, item, ids):
        for column, (k, v) in enumerate(self.board.progress(ids).items(), 1):
            pct = v["producao_pct"]
            worst = "erro" if v["estados"]["erro"] else \
                ("aprovado" if v["total"] and v["aprovados"] == v["total"] else
                 "em_edicao" if v["alternativas"] else "nao_iniciado")
            item.setText(column, f"{v['aprovados']}/{v['total']}" + ("" if pct is None else f" · {pct}%"))
            item.setForeground(column, QColor(prod.COLORS[worst]))

    def node(self, parent, text, data, ids):
        item = QTreeWidgetItem(parent, [text])
        item.setData(0, Qt.UserRole, data)
        self.cells(item, ids)
        return item

    def fill_tree(self):
        open_paths = {i.data(0, Qt.UserRole)[1] for i in self.tree.findItems("*", Qt.MatchWildcard | Qt.MatchRecursive)
                      if i.isExpanded()}
        self.tree.clear()
        root = self.node(self.tree, "Projeto completo", ("projeto", ""), self.board.eligible)
        root.setExpanded(True)
        for cat, ids in sorted(self.board.groups("categoria").items()):
            item = self.node(root, cat, ("category", cat), ids)
            QTreeWidgetItem(item, ["…"])
            if cat in open_paths:
                item.setExpanded(True)
                self.expand(item)
                for i in range(item.childCount()):
                    if item.child(i).data(0, Qt.UserRole)[1] in open_paths:
                        item.child(i).setExpanded(True)

    def expand(self, item):
        data = item.data(0, Qt.UserRole)
        if not data or item.childCount() != 1 or item.child(0).data(0, Qt.UserRole):
            return
        item.takeChildren()
        kind, key = data
        a, b = self.archive, self.board
        if kind == "category":
            for eid, ids in sorted(b.groups("entidade").items()):
                mine = [r for r in ids if b.category[r] == key]
                if mine:
                    QTreeWidgetItem(self.node(item, a.entity(eid)["name"], ("entity", eid), mine), ["…"])
        elif kind == "entity":
            for anim in a.animations_of(key):
                QTreeWidgetItem(self.node(item, anim["name"], ("animation", anim["id"]),
                                          b.select(animation=anim["id"])), ["…"])
        elif kind == "animation":
            for n, step in enumerate(a.animation(key)["frames"], 1):
                rid = b.of[step["frame"]]
                self.node(item, f"quadro {n}: {step['frame']}", ("resource", rid), [rid])

    def fill_others(self):
        self.packs.clear()
        for name, ids in self.board.groups("pacote").items():
            self.node(self.packs, name, ("package", name), ids)
        self.incomplete.clear()
        scale = self.f["scale"].currentData() or 4
        for row in self.board.incomplete_animations(scale)[:2000]:
            top = QTreeWidgetItem(self.incomplete, [f"X{scale} · {row['animation']} — faltam {len(row['missing'])}"])
            top.setData(0, Qt.UserRole, ("animation", row["animation"]))
            for fid in row["missing"]:
                child = QTreeWidgetItem(top, [fid])
                child.setData(0, Qt.UserRole, ("resource", self.board.of[fid]))

    # listas -------------------------------------------------------------------
    def show_list(self, title, ids, query=None):
        self.query = query or {}
        scale = self.query.get("filters", {}).get("scale")
        self.shown = ids
        self.list_title.setText(f"{title}: {len(ids)} recurso(s)" + ("  (mostrando 3000)" if len(ids) > 3000 else ""))
        self.list.clear()
        for rid in ids[:3000]:
            fid = self.board.resources[rid][0]
            tags = "  ".join(f"X{k}:{prod.LABELS[self.board.state(rid, k)]}" for k in prod.SCALES)
            item = QListWidgetItem(f"{fid}  [{len(self.board.resources[rid])}×]  {tags}")
            item.setData(Qt.UserRole, rid)
            item.setForeground(QColor(prod.COLORS[self.board.state(rid, scale or 4)]))
            self.list.addItem(item)

    def ask(self, title, **filters):
        query = {"title": title, "filters": filters}
        self.show_list(title, self.board.select(**filters), query)

    def open_total(self, key):
        b = self.board
        if key in ("classificados", "nao_classificados"):
            ids = [r for r in b.resources if (b.category[r] != tx.UNKNOWN_CATEGORY) == (key == "classificados")]
        elif key == "elegiveis":
            ids = b.eligible
        else:
            ids = list(b.resources)
        self.show_list(dict(TOTALS)[key], ids)

    def open_cell(self, row, column):
        k, name = prod.SCALES[column], self.rows[row]
        states = {"alternativas": [s for s in prod.STATES if s != "nao_iniciado"], "aprovados": list(prod.DONE),
                  "testados": list(prod.FINISHED_AFTER_TEST),
                  "pendentes": [s for s in prod.STATES if s not in prod.DONE]}.get(name, [name])
        self.ask(f"X{k} · {self.states.verticalHeaderItem(row).text()}", scale=k, state=states)

    def open_node(self, item, column=0):
        data = item.data(0, Qt.UserRole)
        if not data:
            return
        kind, key = data
        filters = {} if kind == "projeto" else ({"resources": [key]} if kind == "resource" else {kind: key})
        if column:
            filters["scale"] = prod.SCALES[column - 1]
        self.ask(item.text(0), **filters)

    def apply_filters(self):
        values = {n: (w.text().strip() or None) if isinstance(w, QLineEdit) else w.currentData()
                  for n, w in self.f.items()}
        self.fill_others()
        self.ask("Filtro", **values)

    def open_resource(self, item):
        if self.on_open:
            fid = self.board.resources[item.data(Qt.UserRole)][0]
            self.on_open(self.archive, fid, self.query.get("filters", {}).get("scale") or 4)

    # ações ----------------------------------------------------------------------
    def guard(self, action):
        try:
            action()
        except (OSError, ValueError, KeyError, RuntimeError) as exc:
            QMessageBox.warning(self, "Produção", str(exc))
        self.refresh()

    def export_history(self):
        path, _ = QFileDialog.getSaveFileName(self, "Histórico", "historico.json", "JSON (*.json);;CSV (*.csv)")
        if path:
            self.guard(lambda: prod.export_history(self.archive, path))

    def save_report(self):
        path, _ = QFileDialog.getSaveFileName(self, "Relatório", "relatorio.md", "Markdown (*.md)")
        if path:
            self.guard(lambda: new_file(path).write_text(prod.report(self.archive), encoding="utf-8"))

    def find_new(self):
        folder = QFileDialog.getExistingDirectory(self, "Pasta com fontes autorizadas e mods")
        ask = "Você tem autorização para usar o material desta pasta?"
        if not folder or QMessageBox.question(self, "Autorização", ask) != QMessageBox.Yes:
            return

        def go():
            r = discovery.discover(self.archive, folder, authorized=True)
            QMessageBox.information(self, "Descoberta", f"{len(r['fontes'])} fonte(s), {r['recursos_novos']} "
                                    f"recurso(s) novo(s), {len(r['alternativas_existentes'])} com alternativa "
                                    f"em mods, {len(r['erros'])} erro(s).")
        self.guard(go)

    def make_package(self):
        mod, ok = QInputDialog.getText(self, "Pacote", "Id do mod (a-z, 0-9, _):", text="minha_arte")
        if not ok:
            return
        path, _ = QFileDialog.getSaveFileName(self, "Pacote", f"{mod}.trsmod", "Mod (*.trsmod)")
        if not path:
            return

        def go():
            only = self.shown if self.shown and QMessageBox.question(
                self, "Pacote", f"Só os {len(self.shown)} recursos da lista ao lado? (Não = todos os aprovados)"
            ) == QMessageBox.Yes else None
            r = package.build(self.archive, path, mod, mod, only=only)
            QMessageBox.information(self, "Pacote", f"{r['resources']} recurso(s), {r['included']} arte(s). "
                                    f"Recusados: {len(r['refused'])}")
        self.guard(go)

    def test_package(self):
        names = sorted(self.board.packages)
        if not names:
            return QMessageBox.information(self, "Teste", "Gere um pacote primeiro.")
        name, ok = QInputDialog.getItem(self, "Teste", "Pacote:", names, 0, False)
        if not ok:
            return
        motor = package.default_motor()
        if motor is None:
            folder = QFileDialog.getExistingDirectory(self, "Pasta motor/ do seu ctport")
            if not folder:
                return
            motor = Path(folder)
        def go():
            r = package.test_in_loader(self.archive, name, package.build_probe(motor))
            QMessageBox.information(self, "Teste", f"Carregador: {r['passed']} passaram, {r['failed']} falharam.")
        self.guard(go)
