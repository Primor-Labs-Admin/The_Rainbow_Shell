# R40D4c1 — envelope HD externo

Mantém pacote.json trsmod/1. Mod HD contém exatamente mod.json e hd/manifest.json, hd/index.ctix e os atlas hd/<nome>.rgba declarados. Duas opções exclusivamente: primeira id/name/patches=[]; segunda id/name/patches=[]/sprites_hd="CTIX/1". Manifesto interno usa os mesmos campos do DEV, mas format="trs-hd/1", authorization="none". O formato DEV não é aceito. SHA-256 é integridade, não assinatura. Nenhum pacote concede autorização de origem. O conferidor Python revalida o índice e os atlas pela regra canônica existente. Abalone ainda não aceita esses recursos; não é instalável até a etapa seguinte. Não publicar arte comercial nem usar o pacote sintético como conteúdo final.

Atualização R40D4c2: os recursos em hd/ são ZIP_STORED no empacotador e no conferidor. Abalone 9e4857ab importa o envelope sintético e mantém a seleção bloqueada; CI 48124773716 (256 controles). Não é autorização de renderização nem homologação de conteúdo real.
