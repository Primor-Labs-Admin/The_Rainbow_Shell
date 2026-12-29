"""Produção: identidade dos recursos, estados por resolução, contadores, filtros, histórico e relatórios (M13).

Recurso = uma imagem de quadro única (pelos pixels). O identificador sai do conteúdo, então sobrevive a
reimportações e renomeações. Quadros idênticos compartilham o mesmo trabalho e contam uma vez.
"Testado" e "integrado" só existem com um recibo ligado ao SHA-256 da imagem exata; mudar a arte os derruba.
"""
import csv
import datetime as dt
import io
import json
import os
import shutil
from pathlib import Path

from . import taxonomy as tx
from .safety import new_file, sha256_bytes

SCALES = (2, 4, 8)
STATES = ("nao_iniciado", "em_edicao", "gerado_ia", "aguardando_revisao", "aprovado", "testado", "integrado", "erro")
LABELS = {"nao_iniciado": "Não iniciado", "em_edicao": "Em edição", "gerado_ia": "Gerado por IA",
          "aguardando_revisao": "Aguardando revisão", "aprovado": "Aprovado", "testado": "Testado",
          "integrado": "Integrado", "erro": "Erro ou incompatibilidade"}
COLORS = {"nao_iniciado": "#8a8a93", "em_edicao": "#2f80ed", "gerado_ia": "#9b51e0",
          "aguardando_revisao": "#f2c94c", "aprovado": "#27ae60", "testado": "#146c3a", "integrado": "#146c3a",
          "erro": "#eb5757"}
DONE = ("aprovado", "testado", "integrado")          # aprovado artisticamente (ou além)
FINISHED_AFTER_TEST = ("testado", "integrado")


def now():
    return dt.datetime.now().astimezone().isoformat(timespec="seconds")


def touch(root):
    """Marca que algo mudou; o painel observa este arquivo."""
    d = Path(root) / "producao"
    d.mkdir(parents=True, exist_ok=True)
    f = d / "revisao"
    try:
        n = int(f.read_text() or 0)
    except (OSError, ValueError):
        n = 0
    f.write_text(str(n + 1))


def revision(root):
    try:
        return (Path(root) / "producao" / "revisao").read_text()
    except OSError:
        return ""


# identidade ------------------------------------------------------------------
def resource_id(archive, fid):
    return "r-" + archive.images[archive.frames[fid]["image"]]["pixel_sha256"][:24]


def index(archive):
    """{recurso: [quadros em ordem]} e {quadro: recurso}. Guardado até o número de quadros/imagens mudar."""
    stamp = (len(archive.frames), len(archive.images), id(archive.data))
    cached = archive.__dict__.get("_prod_index")
    if cached and cached[0] == stamp:
        return cached[1], cached[2]
    res, of = {}, {}
    for fid in sorted(archive.frames):
        r = resource_id(archive, fid)
        res.setdefault(r, []).append(fid)
        of[fid] = r
    archive.__dict__["_prod_index"] = (stamp, res, of)
    return res, of


def canonical(archive, fid):
    res, of = index(archive)
    return res[of[fid]][0]


# registro ---------------------------------------------------------------------
class Ledger:
    def __init__(self, root):
        self.path = Path(root) / "producao" / "registro.json"
        self.root = Path(root)
        self.data = {"format": "rainbow-production", "version": 1, "receipts": {}, "packages": {}, "events": [],
                     "history": {}, "excluded": []}
        if self.path.is_file():
            self.data.update(json.loads(self.path.read_text(encoding="utf-8")))

    def save(self, bump=True):
        self.path.parent.mkdir(parents=True, exist_ok=True)
        tmp = self.path.with_suffix(".tmp")
        tmp.write_text(json.dumps(self.data, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
        os.replace(tmp, self.path)
        if bump:
            touch(self.root)


def log(root, kind, **info):
    led = Ledger(root)
    led.data["events"].append({"when": now(), "kind": kind, **info})
    led.data["events"] = led.data["events"][-20000:]
    led.save()


# estado -----------------------------------------------------------------------
def _docs(archive, scale):
    """Metadados dos documentos de edição gravados numa escala: {célula: meta}."""
    out = {}
    for p in (Path(archive.root) / "edicao" / f"x{scale}").glob("*/doc.json"):
        try:
            m = json.loads(p.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            continue
        m["_dir"] = p.parent
        out[m["cell"]] = m
    return out


def _ai_candidates(doc_dir):
    """Candidatos de IA pendentes. Os de filtro comum não contam como IA."""
    return [p for p in (doc_dir / "candidatos").glob("*.json")
            if json.loads(p.read_text(encoding="utf-8")).get("provider") == "comfyui"]


def statuses(archive):
    """{(recurso, escala): registro} só para o que já teve trabalho. O resto é 'não iniciado'."""
    res, of = index(archive)
    led = Ledger(archive.root).data
    out = {}
    for scale in SCALES:
        docs = _docs(archive, scale)
        for rid, frames in res.items():
            m = docs.get(frames[0])
            st = None
            if m:
                state, sha = m.get("state", "rascunho"), m.get("image_sha256")
                if state == "aprovado":
                    st = "aprovado"
                elif state == "em_revisao":
                    st = "aguardando_revisao"
                elif state == "gerado_ia":
                    st = "gerado_ia"
                elif not m.get("pristine", True) or state == "rejeitado":
                    st = "em_edicao"
                elif _ai_candidates(m["_dir"]):
                    st = "gerado_ia"
                if st:
                    out[rid, scale] = {"state": st, "image": sha, "modified": m.get("modified"),
                                       "method": m.get("method", "manual"), "source": "editor",
                                       "frame": frames[0]}
            if st is None:                                  # alternativa anexada pela aba HD
                for fid in frames:
                    v = [x for x in archive.hd.get(fid, []) if x["factor"] == scale]
                    if v:
                        v = v[-1]
                        out[rid, scale] = {
                            "state": {"aprovado": "aprovado", "em_revisao": "aguardando_revisao"}.get(
                                v["state"], "em_edicao"),
                            "image": v["image"], "modified": v.get("modified"), "method": "importado",
                            "source": "hd", "frame": fid}
                        break
    for (rid, scale), s in out.items():
        for rec in led["receipts"].get(f"{rid}:{scale}", []):
            if rec["image"] != s["image"] or s["state"] not in DONE + ("erro",):
                continue                                    # recibo de outra versão da arte não vale
            if not rec["ok"]:
                s["state"], s["error"] = "erro", rec.get("detail", "")
            else:
                s["state"] = "integrado" if rec["kind"] == "jogo" else \
                    (s["state"] if s["state"] == "integrado" else "testado")
                s.pop("error", None)
            s["modified"] = rec["when"]
    return out


def add_receipt(archive, rid, scale, image, kind, ok, detail=""):
    """kind: 'carregador' (o carregador do motor leu e compôs) ou 'jogo' (o jogo em execução usou)."""
    if kind not in ("carregador", "jogo"):
        raise ValueError("tipo de recibo desconhecido")
    s = statuses(archive).get((rid, scale))
    if not s or s["image"] != image or s["state"] not in DONE + ("erro",):
        raise ValueError("recibo recusado: não há arte aprovada com esse SHA-256")
    led = Ledger(archive.root)
    led.data["receipts"].setdefault(f"{rid}:{scale}", []).append(
        {"when": now(), "kind": kind, "image": image, "ok": bool(ok), "detail": detail})
    led.data["events"].append({"when": now(), "kind": "teste" if kind == "carregador" else "integracao",
                               "resource": rid, "scale": scale, "ok": bool(ok)})
    led.save()


def delete_alternative(archive, fid, scale):
    """Tira a versão alternativa de uma escala. Vai para producao/lixeira; o original não é tocado."""
    from .editor import cell_dir
    rid = resource_id(archive, fid)
    res, _ = index(archive)
    d = cell_dir(archive, res[rid][0], scale)
    found = False
    if d.is_dir():
        trash = Path(archive.root) / "producao" / "lixeira" / f"{dt.datetime.now():%Y%m%d-%H%M%S-%f}_x{scale}"
        trash.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(d), trash)
        found = True
    for f in res[rid]:
        kept = [v for v in archive.hd.get(f, []) if v["factor"] != scale]
        if len(kept) != len(archive.hd.get(f, [])):
            archive.hd[f] = kept
            found = True
    if found:
        archive.save()
        log(archive.root, "exclusao", resource=rid, scale=scale)
    return found


# painel -----------------------------------------------------------------------
def percent(done, total):
    """Uma casa, sempre arredondada para baixo: 100% só quando nada falta. Sem total, sem porcentagem."""
    if total <= 0:
        return None
    return done * 1000 // total / 10


class Board:
    """Fotografia do catálogo. Todos os números saem daqui e cada um é uma lista de recursos (clicável)."""

    def __init__(self, archive):
        self.archive = archive
        self.resources, self.of = index(archive)
        self.status = statuses(archive)
        led = Ledger(archive.root).data
        self.packages = led["packages"]
        excluded = set(led["excluded"])
        self.category, self.entity = {}, {}
        for rid, frames in self.resources.items():
            cats = [(archive.entity(archive.frames[f]["entity"])["category"], archive.frames[f]["entity"])
                    for f in frames]
            known = [c for c in cats if c[0] != tx.UNKNOWN_CATEGORY]
            self.category[rid], self.entity[rid] = (known or cats)[0]
        self.eligible = []
        for rid, frames in self.resources.items():
            if rid not in excluded and self._visible(archive.frames[frames[0]]["image"]):
                self.eligible.append(rid)
        self.eligible_set = set(self.eligible)

    def _visible(self, sha):
        cache = self.archive.__dict__.setdefault("_prod_visible", {})
        if sha not in cache:
            meta = self.archive.images[sha]
            cache[sha] = True if not meta["transparent"] else \
                self.archive.open_image(sha).getchannel("A").getbbox() is not None
        return cache[sha]

    def state(self, rid, scale):
        s = self.status.get((rid, scale))
        return s["state"] if s else "nao_iniciado"

    def select(self, scale=None, state=None, category=None, entity=None, animation=None, method=None,
               integration=None, since=None, until=None, package=None, resources=None, text=None):
        """Recursos elegíveis que atendem aos filtros. Sem escala, basta uma escala atender."""
        ids = list(self.eligible if resources is None else resources)
        if category:
            ids = [r for r in ids if self.category[r] == category]
        if entity:
            ids = [r for r in ids if any(self.archive.frames[f]["entity"] == entity for f in self.resources[r])]
        if animation:
            wanted = {self.of[s["frame"]] for s in self.archive.animation(animation)["frames"]}
            ids = [r for r in ids if r in wanted]
        if package:
            wanted = set(self.packages.get(package, {}).get("resources", []))
            ids = [r for r in ids if r in wanted]
        if text:
            q = text.lower()
            ids = [r for r in ids if q in r or any(
                q in f.lower() or q in self.archive.entity(self.archive.frames[f]["entity"])["name"].lower()
                for f in self.resources[r])]
        if not (state or method or integration or since or until):
            return ids
        states = (state,) if isinstance(state, str) else state

        def match(rid, k):
            s = self.status.get((rid, k), {})
            st = s.get("state", "nao_iniciado")
            day = (s.get("modified") or "")[:10]
            return ((not states or st in states) and (not method or s.get("method") == method)
                    and (not integration or (st == "integrado") == (integration == "integrado"))
                    and (not since or (day and day >= since)) and (not until or (day and day <= until)))

        return [r for r in ids if any(match(r, k) for k in ((scale,) if scale else SCALES))]

    def totals(self):
        classified = [r for r in self.resources if self.category[r] != tx.UNKNOWN_CATEGORY]
        return {"recursos_identificados": len(self.archive.frames),
                "quadros_unicos": len(self.resources), "elegiveis": len(self.eligible),
                "entidades": len(self.archive.entities), "animacoes": len(self.archive.animations),
                "classificados": len(classified), "nao_classificados": len(self.resources) - len(classified)}

    def progress(self, ids=None, scale=None):
        """Contadores por escala: estados exclusivos + acumulados + porcentagens sobre os elegíveis."""
        ids = self.eligible if ids is None else [r for r in ids if r in self.eligible_set]
        out = {}
        for k in ((scale,) if scale else SCALES):
            count = dict.fromkeys(STATES, 0)
            for r in ids:
                count[self.state(r, k)] += 1
            approved = sum(count[s] for s in DONE)
            out[k] = {"total": len(ids), "estados": count, "alternativas": len(ids) - count["nao_iniciado"],
                      "aprovados": approved, "testados": sum(count[s] for s in FINISHED_AFTER_TEST),
                      "integrados": count["integrado"], "pendentes": len(ids) - approved,
                      "producao_pct": percent(approved, len(ids)),
                      "integracao_pct": percent(count["integrado"], len(ids))}
        return out

    def coverage(self):
        """Catalogação: fração CLASSIFICADA do que foi identificado. O total do jogo é desconhecido."""
        t = self.totals()
        gaps = [g for s in self.archive.sources.values() for g in s.get("gaps", [])]
        return {"identificados": t["quadros_unicos"], "total_do_jogo": None,
                "classificados_pct_dos_identificados": percent(t["classificados"], t["quadros_unicos"]),
                "lacunas": gaps,
                "aviso": "Total de recursos do jogo desconhecido: não há porcentagem de catalogação do jogo."}

    def groups(self, by):
        """by: categoria, entidade, animacao, quadro ou pacote → {chave: [recursos]}."""
        out = {}
        if by == "animacao":
            for aid in sorted(self.archive.animations):
                out[aid] = self.select(animation=aid)
        elif by == "pacote":
            for name in sorted(self.packages):
                out[name] = self.select(package=name)
        elif by == "quadro":
            out = {r: [r] for r in self.eligible}
        else:
            table = {"categoria": self.category, "entidade": self.entity}[by]
            for r in self.eligible:
                out.setdefault(table[r], []).append(r)
        return out

    def incomplete_animations(self, scale):
        out = []
        eligible = self.eligible_set
        for aid in sorted(self.archive.animations):
            steps = self.archive.animation(aid)["frames"]
            missing = [s["frame"] for s in steps
                       if self.of[s["frame"]] in eligible and self.state(self.of[s["frame"]], scale) not in DONE]
            if missing:
                out.append({"animation": aid, "frames": len(steps), "missing": sorted(set(missing))})
        return out

    def errors(self):
        return [{"resource": r, "scale": k, "detail": s.get("error", "")}
                for (r, k), s in sorted(self.status.items()) if s["state"] == "erro"]

    # histórico e relatórios -------------------------------------------------
    def record_today(self):
        """Fotografia do dia em histórico persistente (substitui a do mesmo dia)."""
        led = Ledger(self.archive.root)
        day = dt.date.today().isoformat()
        events = [e for e in led.data["events"] if e["when"][:10] == day]
        row = {"elegiveis": len(self.eligible),
               "revisoes": sum(e["kind"] in ("aprovado", "rejeitado") for e in events),
               "eventos": len(events),
               "escalas": {str(k): {n: v[n] for n in ("aprovados", "testados", "integrados", "pendentes",
                                                      "alternativas")} for k, v in self.progress().items()}}
        if led.data["history"].get(day) != row:
            led.data["history"][day] = row
            led.save(bump=False)
        return row


def export_history(archive, dest):
    led = Ledger(archive.root).data
    dest = new_file(dest)
    if dest.suffix.lower() == ".csv":
        b = io.StringIO()
        w = csv.writer(b, lineterminator="\n")
        w.writerow(["dia", "escala", "elegiveis", "alternativas", "aprovados", "testados", "integrados",
                    "pendentes", "revisoes_no_dia"])
        for day, row in sorted(led["history"].items()):
            for k, v in sorted(row["escalas"].items()):
                w.writerow([day, f"X{k}", row["elegiveis"], v["alternativas"], v["aprovados"], v["testados"],
                            v["integrados"], v["pendentes"], row["revisoes"]])
        dest.write_text(b.getvalue(), encoding="utf-8")
    else:
        dest.write_text(json.dumps({"format": "rainbow-history", "version": 1, "days": led["history"],
                                    "events": led["events"]}, ensure_ascii=False, indent=1) + "\n",
                        encoding="utf-8")
    return dest


def report(archive):
    b = Board(archive)
    t = b.totals()
    lines = ["# Relatório de produção gráfica", "", now(), "", "## Totais", ""]
    lines += [f"- {k.replace('_', ' ')}: {v}" for k, v in t.items()]
    lines += ["", b.coverage()["aviso"], "", "## Por categoria e resolução", "",
              "| Categoria | Escala | Elegíveis | Aprovados | Testados | Integrados | Pendentes | Produção |",
              "|---|---|---|---|---|---|---|---|"]
    for cat, ids in sorted(b.groups("categoria").items()):
        for k, v in b.progress(ids).items():
            lines.append(f"| {cat} | X{k} | {v['total']} | {v['aprovados']} | {v['testados']} | "
                         f"{v['integrados']} | {v['pendentes']} | {v['producao_pct']}% |")
    lines += ["", "## Erros de integração", ""]
    lines += [f"- {e['resource']} X{e['scale']}: {e['detail']}" for e in b.errors()] or ["- nenhum registrado"]
    for k in SCALES:
        inc = b.incomplete_animations(k)
        lines += ["", f"## Animações incompletas em X{k} ({len(inc)})", ""]
        lines += [f"- {a['animation']}: faltam {len(a['missing'])} quadro(s): {', '.join(a['missing'])}"
                  for a in inc] or ["- nenhuma"]
    return "\n".join(lines) + "\n"


def file_sha(path):
    return sha256_bytes(Path(path).read_bytes())
