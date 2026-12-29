import argparse
import json
import sys

from . import audit, demo, export, hd, importers, taxonomy as tx
from .model import Archive


def main(argv=None):
    p = argparse.ArgumentParser(prog="rainbow_assets", description="Rainbow Shell Asset Studio (offline)")
    s = p.add_subparsers(dest="cmd", required=True)

    def cmd(name, help_, archive=True):
        c = s.add_parser(name, help=help_)
        if archive:
            c.add_argument("--catalogo", required=True)
        return c

    c = cmd("demo", "cria fixtures originais", False)
    c.add_argument("destino")
    c = cmd("importar", "pasta de PNGs, pasta com rainbow.json ou layout .json")
    c.add_argument("fonte")
    c.add_argument("--folha")
    c.add_argument("--nome")
    c.add_argument("--autorizado", action="store_true", help="declaro que posso usar este material")
    c = cmd("importar-ct", "sprites de campo da sua própria ROM (adaptador do ctport)")
    c.add_argument("--rom", required=True)
    c.add_argument("--motor", required=True, help="pasta motor/ do ctport")
    c.add_argument("--ids", help="ex.: 0-6,256")
    c.add_argument("--autorizado", action="store_true")
    cmd("cobertura", "painel de cobertura")
    c = cmd("classificar", "correção manual")
    c.add_argument("id")
    c.add_argument("--categoria", choices=tx.CATEGORIES)
    c.add_argument("--atividade", choices=tx.ALL_ACTIVITIES)
    c.add_argument("--revisado", action="store_true")
    c = cmd("exportar", "árvore de pastas ou ZIPs")
    c.add_argument("destino")
    c.add_argument("--zips", action="store_true")
    c.add_argument("--escala", type=int, default=1, choices=export.SCALES)
    c.add_argument("--magenta", action="store_true")
    c.add_argument("--webp", action="store_true")
    c = cmd("hd-anexar", "associa uma alternativa a um quadro")
    c.add_argument("id")
    c.add_argument("png")
    c = cmd("hd-estado", "estado de aprovação artística")
    c.add_argument("id")
    c.add_argument("estado", choices=tx.APPROVAL)
    c = cmd("hd-validar", "medições de um quadro ou animação")
    c.add_argument("id")
    c = cmd("hd-manifesto", "manifesto de substituição (.zip)")
    c.add_argument("destino")
    c.add_argument("--todos", action="store_true", help="inclui não aprovados")
    c = cmd("exportar-malhas", "lote de uma ou mais resoluções editadas (.zip)")
    c.add_argument("destino")
    c.add_argument("--escalas", default="2,4,8")
    c.add_argument("--animacoes", nargs="*", help="padrão: todas")
    cmd("painel", "contadores de produção (JSON)")
    c = cmd("relatorio", "relatório de andamento (.md)")
    c.add_argument("destino")
    c = cmd("historico", "histórico em .json ou .csv")
    c.add_argument("destino")
    c = cmd("pacote", "gera um .trsmod só com arte aprovada")
    c.add_argument("destino")
    c.add_argument("--id", required=True)
    c.add_argument("--nome")
    for flag in ("--categoria-so", "--entidade", "--animacao", "--recurso"):
        c.add_argument(flag)
    c = cmd("descobrir", "importa fontes novas de uma pasta e acha alternativas em mods")
    c.add_argument("pasta")
    c.add_argument("--autorizado", action="store_true")
    c = cmd("identidades", "manifesto de identidade dos recursos (.json)")
    c.add_argument("destino")
    c = cmd("testar-pacote", "roda o carregador C do motor sobre o pacote")
    c.add_argument("id")
    c.add_argument("--sonda", help="padrão: compila a partir de ../../motor")
    cmd("detectar", "ferramentas locais disponíveis", False)
    c = cmd("gerar", "cria candidato(s) para um quadro")
    c.add_argument("id")
    c.add_argument("--escala", type=int, default=4, choices=(2, 4, 8))
    c.add_argument("--modo", required=True)
    c.add_argument("--fluxo", help="fluxo do ComfyUI em formato API (liga o provedor comfyui)")
    c.add_argument("--quantos", type=int, default=1)
    cmd("gui", "abre a interface", False).add_argument("catalogo", nargs="?")
    a = p.parse_args(argv)
    try:
        if a.cmd == "demo":
            demo.build(a.destino)
            return 0
        if a.cmd == "gui":
            from .gui import run
            return run(a.catalogo)
        if a.cmd == "detectar":
            from .assistant import detect
            print(json.dumps(detect(), ensure_ascii=False, indent=1))
            return 0
        ar = Archive(a.catalogo)
        if a.cmd in ("painel", "relatorio", "historico", "pacote", "testar-pacote", "gerar", "descobrir",
                     "identidades"):
            from . import production as prod
            if a.cmd == "painel":
                b = prod.Board(ar)
                b.record_today()
                print(json.dumps({"totais": b.totals(), "catalogacao": b.coverage(), "escalas": b.progress()},
                                 ensure_ascii=False, indent=1))
            elif a.cmd == "relatorio":
                from .safety import new_file
                new_file(a.destino).write_text(prod.report(ar), encoding="utf-8")
            elif a.cmd == "historico":
                prod.Board(ar).record_today()
                prod.export_history(ar, a.destino)
            elif a.cmd == "pacote":
                from . import package
                only = None
                if a.categoria_so or a.entidade or a.animacao or a.recurso:
                    only = prod.Board(ar).select(category=a.categoria_so, entity=a.entidade, animation=a.animacao,
                                                 resources=[a.recurso] if a.recurso else None)
                print(json.dumps(package.build(ar, a.destino, a.id, a.nome or a.id, only=only), ensure_ascii=False))
            elif a.cmd == "testar-pacote":
                from . import package
                motor = package.default_motor()
                if not a.sonda and motor is None:
                    raise ValueError("informe --sonda (não há motor/ ao lado)")
                r = package.test_in_loader(ar, a.id, a.sonda or package.build_probe(motor))
                print(json.dumps(r, ensure_ascii=False))
                return 0 if r["passed"] and not r["failed"] else 1
            elif a.cmd == "descobrir":
                from . import discovery
                print(json.dumps(discovery.discover(ar, a.pasta, a.autorizado), ensure_ascii=False, indent=1))
            elif a.cmd == "identidades":
                from . import discovery
                print(discovery.identity_manifest(ar, a.destino), "recursos")
            else:
                from . import assistant as ai
                from .editor import Document
                kw = {"provider": "comfyui", "workflow": a.fluxo, "comfy": ai.Comfy()} if a.fluxo else {}
                print(*ai.generate(Document(ar, a.id, a.escala), a.modo, count=a.quantos, **kw))
            return 0
        if a.cmd == "importar":
            print(importers.import_path(ar, a.fonte, authorized=a.autorizado, sheet=a.folha, name=a.nome),
                  "quadros importados")
        elif a.cmd == "importar-ct":
            from .ct_adapter import import_ct
            ids = None
            if a.ids:
                ids = [i for part in a.ids.split(",") for i in
                       range(int(part.split("-")[0]), int(part.split("-")[-1]) + 1)]
            n = import_ct(ar, a.rom, a.motor, ids, a.autorizado, lambda i, t: print(f"{i}/{t}", flush=True))
            print(n, "quadros importados")
        elif a.cmd == "cobertura":
            print(audit.as_text(audit.coverage(ar)))
            return 0
        elif a.cmd == "classificar":
            values = {k: v for k, v in (("category", a.categoria), ("activity", a.atividade),
                                        ("reviewed", a.revisado or None)) if v}
            ar.override(a.id, **values)
        elif a.cmd == "exportar":
            kw = {"factor": a.escala, "magenta": a.magenta, "animated": ("gif", "webp") if a.webp else ("gif",)}
            if a.zips:
                print(len(export.export_all_zips(ar, a.destino, **kw)), "ZIPs")
            else:
                print(export.export_tree(ar, a.destino, **kw), "arquivos")
            return 0
        elif a.cmd == "exportar-malhas":
            from . import editor
            keys = a.animacoes or sorted(ar.animations)
            export.write_zip(a.destino, (item for k in a.escalas.split(",")
                                         for item in editor.export_items(ar, keys, int(k))))
            return 0
        elif a.cmd == "hd-anexar":
            print(hd.attach(ar, a.id, a.png))
        elif a.cmd == "hd-estado":
            hd.set_state(ar, a.id, a.estado)
        elif a.cmd == "hd-validar":
            print(hd.jitter(ar, a.id) if a.id in ar.animations else hd.validate(ar, a.id))
            return 0
        elif a.cmd == "hd-manifesto":
            print(hd.replacement_manifest(ar, a.destino, not a.todos), "entradas")
            return 0
        ar.save()
        return 0
    except (OSError, ValueError, KeyError) as exc:
        print(f"erro: {exc}", file=sys.stderr)
        return 1
