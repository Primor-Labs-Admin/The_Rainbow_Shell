extends RefCounted
## DEV09: presentation filters over the native picture (TAF2 frame). Shader code written for this project.
## The motor sends its own game pixels; the host scales once, at the display's resolution, so there are no uneven
## blocks (non-integer nearest) and the CRT scanlines follow the game's 224 lines, not the enlarged image.
##
## Cor-chave (interface Abalone, docs/TUI1.md): nas telas de menu cheio o motor pinta 255,0,254 onde o Abalone
## desenha o fundo e os painéis por baixo do quadro. Todos os filtros leem os texels um a um (texelFetch) e tratam a
## chave POR AMOSTRA, em alfa pré-multiplicado: uma amostra-chave pesa zero na cor e só tira cobertura. Assim nenhuma
## mistura (bilinear, gaussiana do CRT, grade do LCD) leva magenta para a borda da arte.
##
## Técnicas (código próprio, só a ideia foi usada como referência):
## - nítido: "sharp bilinear" (vizinho mais próximo com a transição suavizada em um pixel da tela, por eixo), a ideia do
##   sharp-bilinear de Themaister (libretro, domínio público). Mistura feita em luz linear.
## - CRT: feixe gaussiano por linha do jogo, mais largo nas linhas claras, reconstrução horizontal gaussiana e máscara de
##   abertura RGB na resolução da tela, com brilho compensado; a ideia segue o crt-lottes de Timothy Lottes (domínio
##   público). Nada do crt-royale (GPL) foi usado. Sem curvatura: os painéis do Abalone ficam alinhados ao quadro.
## - xBR (contornos suaves): regra de borda diagonal ponderada do xBR de Hyllian (algoritmo publicado em 2011; o shader
##   de referência dele é MIT), níveis 1 e 2 (cantos a 45° e degraus de 2:1), escrita aqui do zero: nenhuma linha copiada.
##   Escala qualquer (não só 2x/3x/4x), borda do texel suavizada em um pixel da tela e a cor-chave por amostra.
## - TV analógica (NTSC): sinal composto imitado por conta própria: a linha do jogo vira luma/croma (YIQ da norma NTSC,
##   coeficientes públicos da FCC); a luma passa por um filtro curto e o croma por um largo (a cor "escorre" para os
##   lados, como no cabo de vídeo composto), e então o feixe de linhas e uma máscara fraca do CRT acima. Nada do blargg
##   snes_ntsc (LGPL) nem de shaders NTSC do libretro (GPL) foi usado.
## - Cinematográfico (R65-02: "bloom moderado, correção cromática e vinheta"): base nítida, luz que vaza das áreas fortes
##   (16 amostras em dois anéis, em pixels do jogo; só o excesso dos vizinhos sobre o próprio pixel, para não lavar as
##   cores), cor de cinema (sombras levemente frias, luzes levemente quentes, saturação +6%) e vinheta suave. Código próprio, sem referência de terceiros.
## - Sem pontilhado (dedither, opcional, combina com qualquer estilo): o SNES simulava transparência e degradê com xadrez ou
##   listras de 1 pixel de duas cores parecidas. Para cada pixel do jogo, se os vizinhos opostos são iguais entre si, o
##   pixel destoa deles só um pouco (limite baixo: contornos e texto não são tocados) e o padrão se repete a 2 pixels, o
##   pixel vira a média dele com os vizinhos. Linhas finas isoladas não se repetem a 2 pixels e ficam como estão.
##   Código próprio. Desligado, o resultado é idêntico ao de antes (a função devolve a amostra crua).
const MODOS := {"nitido":0,"suave":1,"scanlines":2,"crt_mask":3,"lcd_mask":4,"mmpx":0,"xbr":5,"ntsc":6,"cinema":7}
const SHADER := """
shader_type canvas_item;
render_mode unshaded;
uniform int modo = 0;                     // 0 nítido, 1 suave, 2 varredura, 3 CRT, 4 LCD, 5 xBR, 6 TV, 7 cinema
uniform vec2 jogo = vec2(256.0, 224.0);   // pixels do próprio jogo (tamanho lógico)
uniform bool chave = true;                // cor-chave 255,0,254 transparente (falso só no controle negativo do teste)
uniform float mascara = 0.45;              // CRT: canais apagados da máscara (0 = nenhuma, 1 = só o canal da faixa)
uniform float brilho_crt = 1.0;           // ajuste fino do brilho do CRT (1 = compensação automática)
uniform bool dedither = false;            // funde o pontilhado de 1 pixel do SNES (xadrez e listras)
uniform float dd_limite = 12.0;           // maior diferença (escala de dif) entre as duas cores que ainda é pontilhado

// Mapa-múndi do Rebirth (rebirth/mundo.gd): R nuvem, G claridade dela, B água, A luz do chão em volta.
uniform bool mundo = false;
uniform sampler2D camada : filter_linear, repeat_disable, hint_default_transparent;
uniform bool meia = true;
uniform float claridade = 1.0;
uniform float agua = 0.0;
uniform vec3 cor_nuvem = vec3(1.0);
uniform vec2 lugar_mapa = vec2(0.0);
uniform vec2 lugar_nuvem = vec2(0.0);
uniform vec2 folga = vec2(0.0);

const vec3 COR_CHAVE = vec3(1.0, 0.0, 254.0 / 255.0);

vec3 lin(vec3 c) { return c * c; }
vec3 enc(vec3 c) { return sqrt(clamp(c, vec3(0.0), vec3(1.0))); }


// Diferença de cor perceptual (em sRGB, como o olho compara pixels de arte): a luma pesa mais que o croma.
float dif(vec3 a, vec3 b) {
	vec3 d = a - b;
	return 48.0 * abs(dot(d, vec3(0.299, 0.587, 0.114))) + 7.0 * abs(dot(d, vec3(-0.169, -0.331, 0.5)))
		+ 6.0 * abs(dot(d, vec3(0.5, -0.419, -0.081)));
}
bool eh_chave(vec3 c) { return all(lessThan(abs(c - COR_CHAVE), vec3(0.6 / 255.0))); }
vec3 cru(sampler2D tx, ivec2 p) {
	return texelFetch(tx, clamp(p, ivec2(0), textureSize(tx, 0) - 1), 0).rgb;
}
// Amostra (sRGB) do texel p já sem o pontilhado. A grade do pontilhado é a do jogo: com escala interna k, os vizinhos
// ficam a k texels.
vec3 sem_pontilhado(sampler2D tx, ivec2 p) {
	vec3 c = cru(tx, p);
	if (!dedither) return c;
	int k = max(1, int(floor(float(textureSize(tx, 0).x) / jogo.x + 0.5)));
	ivec2 dx = ivec2(k, 0);
	ivec2 dy = ivec2(0, k);
	vec3 l = cru(tx, p - dx);
	vec3 r = cru(tx, p + dx);
	vec3 u = cru(tx, p - dy);
	vec3 d = cru(tx, p + dy);
	const float T0 = 2.4;                               // "mesma cor" (luma ~5%)
	if (eh_chave(c) || eh_chave(l) || eh_chave(r) || eh_chave(u) || eh_chave(d)) return c;
	bool h_ig = dif(l, r) < T0;
	bool v_ig = dif(u, d) < T0;
	// xadrez: os quatro vizinhos são a outra cor; vale o padrão repetir a 2 pixels em algum dos lados
	if (h_ig && v_ig && dif(l, u) < T0) {
		float dc = dif(c, l);
		if (dc >= T0 && dc <= dd_limite) {
			bool rep = true;                              // o ponto isolado de baixo contraste (cercado por 4 iguais) também funde
			if (rep) return mix(c, (l + r + u + d) * 0.25, 0.5);
		}
	}
	// colunas alternadas (cima e baixo iguais ao centro)
	if (h_ig && dif(u, c) < T0 && dif(d, c) < T0) {
		float dc = dif(c, l);
		if (dc >= T0 && dc <= dd_limite
			&& dif(cru(tx, p - 2 * dx), c) < T0 && dif(cru(tx, p + 2 * dx), c) < T0) return mix(c, (l + r) * 0.5, 0.5);
	}
	// linhas alternadas (esquerda e direita iguais ao centro)
	if (v_ig && dif(l, c) < T0 && dif(r, c) < T0) {
		float dc = dif(c, u);
		if (dc >= T0 && dc <= dd_limite
			&& dif(cru(tx, p - 2 * dy), c) < T0 && dif(cru(tx, p + 2 * dy), c) < T0) return mix(c, (u + d) * 0.5, 0.5);
	}
	return c;
}
// Um texel da imagem, em luz linear e pré-multiplicado: a chave vira (0,0,0,0).
// (Os built-ins como TEXTURE só existem dentro de fragment(): as funções recebem a textura como parâmetro.)
vec4 texel(sampler2D tx, ivec2 p) {
	ivec2 t = textureSize(tx, 0);
	ivec2 q = clamp(p, ivec2(0), t - 1);
	vec3 c = texelFetch(tx, q, 0).rgb;
	if (chave && eh_chave(c)) return vec4(0.0);
	return vec4(lin(sem_pontilhado(tx, q)), 1.0);
}
// Mistura bilinear manual (s em espaço de texel, centros em i + 0.5), chave tratada amostra por amostra.
vec4 bilinear(sampler2D tx, vec2 s) {
	vec2 u = s - 0.5;
	vec2 i = floor(u);
	vec2 w = u - i;
	ivec2 p = ivec2(i);
	vec4 a = mix(texel(tx, p), texel(tx, p + ivec2(1, 0)), w.x);
	vec4 b = mix(texel(tx, p + ivec2(0, 1)), texel(tx, p + ivec2(1, 1)), w.x);
	return mix(a, b, w.y);
}
// Um pixel do jogo (coordenada lógica g, centro em .5): o texel do centro dele na imagem (escala interna k).
vec4 pixel_jogo(sampler2D tx, vec2 g) {
	vec2 t = vec2(textureSize(tx, 0));
	return texel(tx, ivec2(floor(g / jogo * t)));
}
// Linha y do jogo reconstruída na horizontal com 4 amostras gaussianas (pré-multiplicadas).
vec4 linha(sampler2D tx, float y, float x, float duro) {
	float x0 = floor(x - 0.5) + 0.5;
	float f = x - x0;
	vec4 s = vec4(0.0);
	float soma = 0.0;
	for (int k = -1; k <= 2; k++) {
		float d = float(k) - f;
		float w = exp2(duro * d * d);
		s += pixel_jogo(tx, vec2(x0 + float(k), y)) * w;
		soma += w;
	}
	return s / soma;
}
float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }

// ---- xBR (código próprio) ----
bool igual(vec3 a, vec3 b) { return dif(a, b) < 0.15; }
int ix(int x, int y) { return (y + 2) * 5 + x + 2; }
// Cor crua (sRGB) do pixel do jogo de centro g: as decisões olham a arte como ela é (a chave é só mais uma cor).
vec3 bruto(sampler2D tx, vec2 g) {
	vec2 t = vec2(textureSize(tx, 0));
	return sem_pontilhado(tx, clamp(ivec2(floor(g / jogo * t)), ivec2(0), ivec2(t) - 1));
}
// O pixel do jogo de centro c visto do ponto f (relativo ao centro; passa um pouco de ±0.5 na suavização da borda).
// Para cada um dos 4 cantos: se as diferenças ao longo da diagonal que cruza o canto pesam menos que ao longo da outra
// (wd1 < wd2), há um contorno diagonal ali e o canto toma a cor do vizinho mais parecido (F ou H). Degrau de 2:1
// (F~G ou H~C) estende o corte (nível 2). Vizinhança 5x5 sem os cantos, espelhada para cada canto.
vec4 xbr(sampler2D tx, vec2 c, vec2 f, vec2 fw) {
	vec3 n[25];
	for (int y = -2; y <= 2; y++) {
		for (int x = -2; x <= 2; x++) {
			n[ix(x, y)] = (abs(x) == 2 && abs(y) == 2) ? vec3(0.0) : bruto(tx, c + vec2(float(x), float(y)));
		}
	}
	vec4 base = pixel_jogo(tx, c);
	float melhor = 0.0;
	vec2 viz = vec2(0.0);
	// Nomes do xBR, com o canto em baixo à direita depois de espelhar: pe = este pixel, pf = lado, ph = baixo, pi =
	// diagonal; pb = cima, pd = outro lado, pc = cima-lado, pg = baixo-outro lado.
	for (int k = 0; k < 4; k++) {
		int sx = (k == 0 || k == 2) ? 1 : -1;
		int sy = k < 2 ? 1 : -1;
		vec3 pe = n[12];
		vec3 pf = n[ix(sx, 0)];
		vec3 ph = n[ix(0, sy)];
		if (igual(pe, pf) || igual(pe, ph)) continue;
		vec3 pi = n[ix(sx, sy)];
		vec3 pb = n[ix(0, -sy)];
		vec3 pd = n[ix(-sx, 0)];
		vec3 pc = n[ix(sx, -sy)];
		vec3 pg = n[ix(-sx, sy)];
		float wd1 = dif(pe, pc) + dif(pe, pg) + dif(pi, n[ix(2 * sx, 0)]) + dif(pi, n[ix(0, 2 * sy)]) + 4.0 * dif(ph, pf);
		float wd2 = dif(ph, pd) + dif(ph, n[ix(sx, 2 * sy)]) + dif(pf, pb) + dif(pf, n[ix(2 * sx, sy)]) + 4.0 * dif(pe, pi);
		if (wd1 >= wd2) continue;
		vec2 q = f * vec2(float(sx), float(sy));          // positivo na direção deste canto
		float a = clamp((q.x + q.y - 0.5) / (fw.x + fw.y) + 0.5, 0.0, 1.0);
		float fg = dif(pf, pg);
		float hc = dif(ph, pc);
		if (fg * 2.0 <= hc && !igual(pe, pg) && !igual(pd, pg))   // degrau deitado (2 para o lado, 1 para baixo)
			a = max(a, clamp((q.x + 2.0 * q.y - 0.5) / (fw.x + 2.0 * fw.y) + 0.5, 0.0, 1.0));
		if (hc * 2.0 <= fg && !igual(pe, pc) && !igual(pb, pc))   // degrau em pé
			a = max(a, clamp((2.0 * q.x + q.y - 0.5) / (2.0 * fw.x + fw.y) + 0.5, 0.0, 1.0));
		if (a > melhor) {
			melhor = a;
			viz = dif(pe, pf) <= dif(pe, ph) ? vec2(float(sx), 0.0) : vec2(0.0, float(sy));
		}
	}
	if (melhor <= 0.0) return base;
	return mix(base, pixel_jogo(tx, c + viz), melhor);   // pré-multiplicado: a chave vizinha só tira cobertura
}

// ---- TV analógica (código próprio) ----
// sRGB -> YIQ e volta (coeficientes da norma NTSC). Matrizes em colunas.
const mat3 PARA_YIQ = mat3(vec3(0.299, 0.596, 0.211), vec3(0.587, -0.274, -0.523), vec3(0.114, -0.322, 0.312));
const mat3 DE_YIQ = mat3(vec3(1.0, 1.0, 1.0), vec3(0.956, -0.272, -1.106), vec3(0.621, -0.647, 1.703));
// Linha y do jogo como sinal composto: luma com filtro curto, croma com filtro largo (a cor escorre ~2 pixels).
vec4 linha_tv(sampler2D tx, float y, float x) {
	float x0 = floor(x - 0.5) + 0.5;
	float f = x - x0;
	float sl = 0.0;
	float al = 0.0;
	float wl = 0.0;
	vec2 sc = vec2(0.0);
	float ac = 0.0;
	for (int k = -3; k <= 4; k++) {
		float d = float(k) - f;
		vec4 s = pixel_jogo(tx, vec2(x0 + float(k), y));
		vec3 yiq = PARA_YIQ * (s.a > 0.0 ? enc(s.rgb / s.a) : vec3(0.0));
		float pl = exp2(-1.6 * d * d);           // luma: o pontilhado de 1 pixel quase se funde (como no cabo)
		float pc = exp2(-0.35 * d * d);
		sl += yiq.x * s.a * pl;
		al += s.a * pl;
		wl += pl;
		sc += yiq.yz * s.a * pc;
		ac += s.a * pc;
	}
	if (al <= 0.0) return vec4(0.0);
	float cob = al / wl;
	vec3 rgb = clamp(DE_YIQ * vec3(sl / al, sc / max(ac, 1e-5)), vec3(0.0), vec3(1.0));
	return vec4(lin(rgb) * cob, cob);
}
// Feixe do tubo a uma distância d (em linhas): gaussiana, mais larga nas linhas claras.
float feixe(float d, vec3 cor, float largo) {
	float l = clamp(luma(cor) * 1.4, 0.0, 1.0);
	float duro = mix(-11.0, -4.8, l) * largo;
	return exp2(duro * d * d);
}
float acaso(vec2 p) {
	vec3 q = fract(vec3(p.xyx) * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}
float ruido(vec2 p) {
	vec2 i = floor(p);
	vec2 f = p - i;
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(acaso(i), acaso(i + vec2(1.0, 0.0)), f.x), mix(acaso(i + vec2(0.0, 1.0)), acaso(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fumo(vec2 p) { return ruido(p) * 0.55 + ruido(p * 2.1 + 5.2) * 0.29 + ruido(p * 4.3 + 11.7) * 0.16; }
// Quanto de nuvem há no ponto g (em pixels do jogo): a forma é a do jogo, a borda se desfia.
float nuvem(vec2 g) {
	float c = textureLod(camada, (g + folga) / jogo, 0.0).r;
	if (c <= 0.004) return 0.0;
	float n = fumo((g + folga + lugar_nuvem) * vec2(0.085, 0.13));
	return smoothstep(0.22, 0.92, c + (n - 0.5) * 0.62);
}
vec3 mapa_mundi(vec3 c, vec2 g, float t) {
	vec4 m = textureLod(camada, g / jogo, 0.0);
	c *= mix(vec3(0.86, 0.91, 1.00), vec3(1.07, 1.05, 0.98), smoothstep(0.16, 0.50, m.a));
	c = mix(vec3(dot(c, vec3(0.299, 0.587, 0.114))), c, 1.08);
	float a = smoothstep(0.60, 0.98, m.b) * agua;
	if (a > 0.0) {
		vec2 w = g + lugar_mapa;
		float r1 = 1.0 - abs(2.0 * ruido(w * vec2(0.070, 0.150) + vec2(t * 0.32, t * 0.10)) - 1.0);
		float r2 = 1.0 - abs(2.0 * ruido(w * vec2(0.095, 0.190) + vec2(-t * 0.26, t * 0.14) + 7.3) - 1.0);
		float onda = ruido(w * 0.018 + t * 0.06);
		c *= 1.0 + a * 0.30 * (onda - 0.5);
		c += a * claridade * vec3(0.26, 0.38, 0.46) * pow(r1 * r2, 5.0) * (0.45 + onda);
	}
	float n = nuvem(g);
	if (meia) c *= 1.0 - 0.26 * nuvem(g + vec2(-9.0, -15.0)) * (1.0 - n);   // (a névoa de 600 d.C. não faz sombra)
	if (n > 0.0) {
		float luz = textureLod(camada, (g + folga) / jogo, 0.0).g;
		float volume = 0.80 + 0.42 * fumo((g + folga + lugar_nuvem) * vec2(0.055, 0.095) + 3.1);
		vec3 cor = cor_nuvem * claridade * (luz / max(dot(cor_nuvem, vec3(0.299, 0.587, 0.114)), 0.05)) * volume;
		c = meia ? mix(c, cor, 0.50 * n) : c + cor * n * 0.85;
	}
	return clamp(c, vec3(0.0), vec3(1.0));
}
void fragment() {
	vec4 r;                                    // resultado pré-multiplicado, luz linear
	vec2 p = UV * jogo;                        // posição em pixels do jogo
	if (modo == 0 || modo == 7) {
		// Bilinear afiado por texel: miolo do texel liso, transição de 1 pixel da tela entre texels (sem serrilhado
		// e sem borrão), por eixo — funciona com a proporção do pixel (4:3) e escalas não inteiras.
		vec2 tam = vec2(textureSize(TEXTURE, 0));
		vec2 t = UV * tam;
		vec2 escala = max(vec2(1.0), 1.0 / max(fwidth(t), vec2(1e-5)));
		vec2 f = fract(t) - 0.5;
		vec2 m = 0.5 - 0.5 / escala;
		vec2 g = (f - clamp(f, -m, m)) * escala;
		r = bilinear(TEXTURE, floor(t) + 0.5 + g);
		if (modo == 7) {
			// Cinematográfico: a luz forte vaza um pouco em volta (dois anéis de 8 amostras, raio 1,6 e 3,2 pixels do
			// jogo, só o que passa do limiar), depois cor de cinema e vinheta. A chave não emite luz (alfa 0).
			vec2 por_px = tam / jogo;                  // texels por pixel do jogo (o motor pode mandar k x)
			vec3 luz = vec3(0.0);
			float pesos = 0.0;
			for (int i = 0; i < 8; i++) {
				float ang = float(i) * 0.785398 + 0.392699;
				vec2 dir = vec2(cos(ang), sin(ang));
				for (int k = 1; k <= 2; k++) {
					float w = k == 1 ? 1.0 : 0.55;
					vec4 a = bilinear(TEXTURE, t + dir * (1.6 * float(k)) * por_px);
					vec3 ca = a.a > 0.0 ? a.rgb / a.a : vec3(0.0);
					luz += max(ca - vec3(0.45), vec3(0.0)) * a.a * w;
					pesos += w;
				}
			}
			vec3 c = r.a > 0.0 ? r.rgb / r.a : vec3(0.0);
			// só o que os vizinhos têm a mais que o próprio pixel: brilho em volta das luzes, sem lavar o miolo delas
			c += max(luz / pesos - max(c - vec3(0.45), vec3(0.0)), vec3(0.0)) * 0.7;
			float l = luma(c);
			c = max(mix(vec3(l), c, 1.06), vec3(0.0));                                    // saturação +6%
			c *= mix(vec3(0.97, 1.0, 1.03), vec3(1.03, 1.0, 0.97), smoothstep(0.05, 0.6, l));  // frio -> quente
			c = c / (1.0 + c * 0.12) * 1.12;                                              // teto suave
			vec2 q = UV - 0.5;
			c *= 1.0 - 0.30 * smoothstep(0.08, 0.5, dot(q, q));                          // vinheta
			r = vec4(c * r.a, r.a);
		}
	} else if (modo == 1) {
		// Suave: bilinear com curva suave (degrau cúbico) — menos borrado que o bilinear puro, sem escada.
		vec2 tam = vec2(textureSize(TEXTURE, 0));
		vec2 u = UV * tam - 0.5;
		vec2 i = floor(u);
		vec2 w = u - i;
		w = w * w * (3.0 - 2.0 * w);
		r = bilinear(TEXTURE, i + 0.5 + w);
	} else if (modo == 5) {
		// xBR em escala qualquer; na borda do texel, a parte do pixel da tela que cai no vizinho é pesada (sem degrau
		// irregular de escala não inteira, como o nítido).
		vec2 fw = max(fwidth(p), vec2(1e-5));
		vec2 c = floor(p) + 0.5;
		vec2 f = p - c;
		vec2 s = vec2(f.x >= 0.0 ? 1.0 : -1.0, f.y >= 0.0 ? 1.0 : -1.0);
		vec2 w = clamp(0.5 - (0.5 - abs(f)) / fw, vec2(0.0), vec2(1.0));
		vec4 r00 = xbr(TEXTURE, c, f, fw);
		vec4 r10 = r00;
		vec4 r01 = r00;
		vec4 r11 = r00;
		if (w.x > 0.0) r10 = xbr(TEXTURE, c + vec2(s.x, 0.0), f - vec2(s.x, 0.0), fw);
		if (w.y > 0.0) r01 = xbr(TEXTURE, c + vec2(0.0, s.y), f - vec2(0.0, s.y), fw);
		if (w.x > 0.0 && w.y > 0.0) r11 = xbr(TEXTURE, c + s, f - s, fw);
		r = mix(mix(r00, r10, w.x), mix(r01, r11, w.x), w.y);
	} else if (modo == 2 || modo == 3 || modo == 6) {
		bool tv = modo == 6;
		bool crt = modo == 3 || tv;
		float yc = floor(p.y) + 0.5;
		float dy = p.y - yc;
		float y2 = clamp(yc + (dy >= 0.0 ? 1.0 : -1.0), 0.5, jogo.y - 0.5);
		float duro_h = crt ? -3.8 : -4.5;            // reconstrução horizontal: nítida, sem degrau duro
		vec4 a = tv ? linha_tv(TEXTURE, yc, p.x) : linha(TEXTURE, yc, p.x, duro_h);
		vec4 b = tv ? linha_tv(TEXTURE, y2, p.x) : linha(TEXTURE, y2, p.x, duro_h);
		vec3 ca = a.a > 0.0 ? a.rgb / a.a : vec3(0.0);
		vec3 cb = b.a > 0.0 ? b.rgb / b.a : vec3(0.0);
		float largo = tv ? 0.8 : (crt ? 1.0 : 0.55); // varredura: linhas mais macias; TV: entre as duas
		float wa = feixe(abs(dy), ca, largo);
		float wb = feixe(1.0 - abs(dy), cb, largo);
		// Cobertura (alfa) sem vãos de linha: a transparência da chave não ganha listras.
		float cob = mix(a.a, b.a, abs(dy));
		vec3 cor = a.rgb * wa + b.rgb * wb;          // ainda pré-multiplicado pela cobertura de cada linha
		// Brilho compensado: a média do feixe numa linha é ~sqrt(pi/(-duro*ln2)); a máscara tira ~1/3 de dois canais.
		float media = tv ? 0.84 : (crt ? 0.80 : 0.92);
		cor /= media;
		if (crt) {
			int k = int(mod(FRAGCOORD.x, 3.0));
			float mm = tv ? mascara * 0.5 : mascara;     // TV caseira: máscara mais fraca que a do monitor
			vec3 mk = vec3(1.0 - mm);
			if (k == 0) mk.r = 1.0; else if (k == 1) mk.g = 1.0; else mk.b = 1.0;
			cor *= mk / (1.0 - mm * 2.0 / 3.0) * brilho_crt;
			// Halo leve: a luz forte da linha vaza um pouco para o vão (aparência de tubo, sem escurecer o todo).
			cor += (a.rgb + b.rgb) * 0.5 * 0.10;
			vec2 q = UV - 0.5;
			cor *= 1.0 - dot(q, q) * 0.22;
		}
		// Teto suave: as altas luzes saturam sem estourar em bloco.
		cor = cor / (1.0 + max(cor - vec3(cob), vec3(0.0)) * 0.6);
		r = vec4(cor, cob);
	} else {
		// LCD: uma célula por pixel do jogo, vão escuro fino entre células (largura ~1 pixel da tela, suavizado) e
		// subpixels RGB dentro da célula; a célula-chave fica transparente inteira (sem grade colorida em volta).
		vec2 f = fract(p);
		vec4 s = pixel_jogo(TEXTURE, floor(p) + 0.5);
		vec2 fw = max(fwidth(p), vec2(1e-5));
		vec2 e = clamp(fw * 0.9, vec2(0.02), vec2(0.3));
		vec2 gx = smoothstep(vec2(0.0), e, f) * smoothstep(vec2(1.0), vec2(1.0) - e, f);
		float grade = mix(0.62, 1.0, gx.x * gx.y);
		int k = int(floor(f.x * 3.0));
		vec3 m = vec3(0.80);
		if (k == 0) m.r = 1.0; else if (k == 1) m.g = 1.0; else m.b = 1.0;
		r = vec4(s.rgb * grade * m / 0.80, s.a);
	}
	if (r.a <= 0.002) {
		COLOR = vec4(0.0);
	} else {
		vec3 fim = enc(r.rgb / r.a);
		if (mundo) fim = mapa_mundi(fim, UV * jogo, TIME);
		COLOR = vec4(fim, clamp(r.a, 0.0, 1.0));
	}
}
"""
static var _shader: Shader
static func material(estilo: String, logico: Vector2, sem_pontilhado: bool = false) -> ShaderMaterial:
	if _shader == null:
		_shader = Shader.new()
		_shader.code = SHADER
	var m := ShaderMaterial.new()
	m.shader = _shader
	m.set_shader_parameter("modo", int(MODOS.get(estilo, 0)))
	m.set_shader_parameter("dedither", sem_pontilhado)
	m.set_shader_parameter("jogo", logico if logico.x > 0 and logico.y > 0 else Vector2(256, 224))
	return m
## Os filtros leem os texels com texelFetch (a amostragem do Godot não entra); o vizinho mais próximo evita que a
## textura seja preparada com mipmaps/filtragem que não serão usados.
static func filtro_textura(_estilo: String) -> int:
	return CanvasItem.TEXTURE_FILTER_NEAREST
