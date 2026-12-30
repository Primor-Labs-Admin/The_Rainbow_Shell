"""Painel de cobertura. Conta o que existe no catálogo; não presume o total do jogo."""
from . import taxonomy as tx


def coverage(archive):
    rows = {c: {"entidades": 0, "quadros": 0, "classificados": 0, "revisados": 0, "desconhecidos": 0, "hd": 0,
                "hd_aprovados": 0} for c in tx.CATEGORIES}
    classified = {s["frame"] for a in archive.animations for s in archive.animation(a)["frames"]
                  if archive.animation(a)["activity"] != tx.UNKNOWN_ACTIVITY}
    for eid in archive.data["entities"]:
        rows[archive.entity(eid)["category"]]["entidades"] += 1
    for fid in archive.data["frames"]:
        f = archive.frame(fid)
        cat = archive.entity(f["entity"])["category"]
        r = rows[cat]
        r["quadros"] += 1
        known = cat != tx.UNKNOWN_CATEGORY and (fid in classified or cat not in
                                                ("01_Personagens", "02_NPCs", "03_Inimigos", "04_Chefes"))
        r["classificados" if known else "desconhecidos"] += 1
        r["revisados"] += bool(f.get("reviewed"))
        versions = archive.hd.get(fid, [])
        r["hd"] += bool(versions)
        r["hd_aprovados"] += any(v["state"] == "aprovado" for v in versions)
    total = {k: sum(r[k] for r in rows.values()) for k in next(iter(rows.values()))}
    gaps = [f"Nenhum recurso em {c}." for c, r in rows.items()
            if not r["quadros"] and c != tx.UNKNOWN_CATEGORY]
    for ns, s in sorted(archive.sources.items()):
        gaps += [f"[{ns}] {g}" for g in s.get("gaps", [])]
    return {"categorias": rows, "total": total, "duplicatas": len(archive.duplicates()), "lacunas": gaps,
            "aviso": "Contagem do que foi importado. O total existente nas fontes não é conhecido, "
                     "portanto não há percentual de cobertura do jogo."}


def as_text(report):
    cols = ["entidades", "quadros", "classificados", "revisados", "desconhecidos", "hd", "hd_aprovados"]
    lines = ["categoria".ljust(24) + "".join(c[:12].rjust(14) for c in cols)]
    for name, r in list(report["categorias"].items()) + [("TOTAL", report["total"])]:
        lines.append(name.ljust(24) + "".join(str(r[c]).rjust(14) for c in cols))
    lines += ["", f"Grupos de quadros idênticos: {report['duplicatas']}", "", "Lacunas:"]
    lines += ["  - " + g for g in report["lacunas"]] + ["", report["aviso"]]
    return "\n".join(lines)
