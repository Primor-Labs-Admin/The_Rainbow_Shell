extends RefCounted
const Desempenho = preload("res://desempenho.gd")
## Presentation filters over the native 1x picture (TAF2 frame).
## Lightweight GPU-only presentation filters over the native 1x picture (TAF2 frame).
## Zero engine CPU impact: all modes run in a single cheap fragment pass preserving the 255,0,254 color-key.
const MODOS := {
	"nitido": 0,
	"suave": 1,
	"scanlines": 2,
	"crt_leve": 3,
	"lcd_grade": 4,
	"cores_quentes": 5,
	"cinematografico": 6,
	"nitidez_extra": 7,
}
const SHADER := """
shader_type canvas_item;
render_mode unshaded;
uniform int modo = 0;                     // 0 nítido, 1 suave, 2 varredura suave, 3 CRT leve, 4 LCD grade, 5 cores quentes, 6 cinematográfico, 7 nitidez extra
uniform vec2 jogo = vec2(256.0, 224.0);   // pixels do próprio jogo (tamanho lógico)
uniform bool chave = true;                // cor-chave 255,0,254 transparente

// Mapa-múndi do Rebirth (rebirth/mundo.gd): R nuvem, G claridade dela, B água, A luz do chão em volta.
uniform bool mundo = false;
uniform sampler2D camada : filter_linear, repeat_disable, hint_default_transparent;
uniform sampler2D sorteio : filter_linear, repeat_enable, hint_default_black;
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
bool eh_chave(vec3 c) { return all(lessThan(abs(c - COR_CHAVE), vec3(0.6 / 255.0))); }
float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }

vec4 texel(sampler2D tx, ivec2 p) {
	ivec2 t = textureSize(tx, 0);
	ivec2 q = clamp(p, ivec2(0), t - 1);
	vec3 c = texelFetch(tx, q, 0).rgb;
	if (chave && eh_chave(c)) return vec4(0.0);
	return vec4(lin(c), 1.0);
}

vec4 bilinear(sampler2D tx, vec2 s) {
	vec2 u = s - 0.5;
	vec2 i = floor(u);
	vec2 w = u - i;
	ivec2 p = ivec2(i);
	vec4 a = mix(texel(tx, p), texel(tx, p + ivec2(1, 0)), w.x);
	vec4 b = mix(texel(tx, p + ivec2(0, 1)), texel(tx, p + ivec2(1, 1)), w.x);
	return mix(a, b, w.y);
}

vec4 pixel_jogo(sampler2D tx, vec2 g) {
	vec2 t = vec2(textureSize(tx, 0));
	return texel(tx, ivec2(floor(g / jogo * t)));
}

vec4 linha(sampler2D tx, float y, float x) {
	float x0 = floor(x - 0.5) + 0.5;
	float f = x - x0;
	vec4 s = vec4(0.0);
	float soma = 0.0;
	for (int k = -1; k <= 2; k++) {
		float d = float(k) - f;
		float w = exp2(-4.5 * d * d);
		s += pixel_jogo(tx, vec2(x0 + float(k), y)) * w;
		soma += w;
	}
	return s / soma;
}

float feixe(float d, vec3 cor) {
	float l = clamp(luma(cor) * 1.4, 0.0, 1.0);
	float duro = mix(-11.0, -4.8, l) * 0.55;
	return exp2(duro * d * d);
}
#ifdef SEM_PLACA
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
#else
// Os valores sorteados vêm prontos numa textura (rebirth/mundo.gd, tabela_ruido) e a placa mistura os quatro vizinhos numa
// leitura: metade do tempo da placa por quadro. Sem placa é o contrário (o processador imita a leitura), e ficam as contas.
float ruido(vec2 p) {
	vec2 i = floor(p);
	vec2 f = p - i;
	return textureLod(sorteio, (i + f * f * (3.0 - 2.0 * f) + 0.5) / 256.0, 0.0).r;
}
#endif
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
vec2 coord_nitida(vec2 uv, vec2 tam) {
	vec2 t = uv * tam;
	vec2 escala = max(vec2(1.0), 1.0 / max(fwidth(t), vec2(1e-5)));
	vec2 f = fract(t) - 0.5;
	vec2 m = 0.5 - 0.5 / escala;
	vec2 g = (f - clamp(f, -m, m)) * escala;
	return floor(t) + 0.5 + g;
}
void fragment() {
	vec4 r;
	vec2 tam = vec2(textureSize(TEXTURE, 0));
	if (modo == 0) {
		r = bilinear(TEXTURE, coord_nitida(UV, tam));
	} else if (modo == 1) {
		vec2 u = UV * tam - 0.5;
		vec2 i = floor(u);
		vec2 w = u - i;
		w = w * w * (3.0 - 2.0 * w);
		r = bilinear(TEXTURE, i + 0.5 + w);
	} else if (modo == 2) {
		if (tam.y > jogo.y * 1.5) {
			// Quadro em alta definição (sprites HD, desenho em 2x-4x): amostra a textura inteira e só escurece entre as linhas do jogo.
			r = bilinear(TEXTURE, coord_nitida(UV, tam));
			float dy = fract(UV.y * jogo.y) - 0.5;
			r.rgb *= mix(1.0, 0.80, smoothstep(0.15, 0.5, abs(dy)));
		} else {
			vec2 p = UV * jogo;
			float yc = floor(p.y) + 0.5;
			float dy = p.y - yc;
			float y2 = clamp(yc + (dy >= 0.0 ? 1.0 : -1.0), 0.5, jogo.y - 0.5);
			vec4 a = linha(TEXTURE, yc, p.x);
			vec4 b = linha(TEXTURE, y2, p.x);
			vec3 ca = a.a > 0.0 ? a.rgb / a.a : vec3(0.0);
			vec3 cb = b.a > 0.0 ? b.rgb / b.a : vec3(0.0);
			float wa = feixe(abs(dy), ca);
			float wb = feixe(1.0 - abs(dy), cb);
			float cob = mix(a.a, b.a, abs(dy));
			vec3 cor = (a.rgb * wa + b.rgb * wb) / 0.92;
			cor = cor / (1.0 + max(cor - vec3(cob), vec3(0.0)) * 0.6);
			r = vec4(cor, cob);
		}
	} else if (modo == 3) {
		// CRT leve: sharp bilinear + varredura discreta + máscara Trinitron suave + vinheta leve (mesmo custo do nítido).
		r = bilinear(TEXTURE, coord_nitida(UV, tam));
		float dy = fract(UV.y * jogo.y) - 0.5;
		float scan = mix(1.0, 0.82, smoothstep(0.16, 0.5, abs(dy)));
		float sx = mod(floor(FRAGCOORD.x), 3.0);
		vec3 masc = mix(vec3(0.94), vec3(1.03), vec3(sx < 0.5 ? 1.0 : 0.0, sx >= 0.5 && sx < 1.5 ? 1.0 : 0.0, sx >= 1.5 ? 1.0 : 0.0));
		vec2 v = UV * 2.0 - 1.0;
		float vig = 1.0 - dot(v, v) * 0.07;
		r.rgb *= scan * masc * vig;
	} else if (modo == 4) {
		// LCD / Portátil: grade fina horizontal e vertical acompanhando a malha do jogo.
		r = bilinear(TEXTURE, coord_nitida(UV, tam));
		vec2 g = abs(fract(UV * jogo) - 0.5);
		float gx = mix(1.0, 0.88, smoothstep(0.32, 0.5, g.x));
		float gy = mix(1.0, 0.84, smoothstep(0.28, 0.5, g.y));
		r.rgb *= gx * gy;
	} else if (modo == 5) {
		// Cores quentes (CRT anos 90): leve aquecimento de fósforo e saturação equilibrada, sem leituras extras.
		r = bilinear(TEXTURE, coord_nitida(UV, tam));
		if (r.a > 0.002) {
			vec3 c = r.rgb / r.a;
			c = pow(max(c, vec3(0.0)), vec3(1.04)) * vec3(1.05, 1.01, 0.94);
			float y = luma(c);
			c = mix(vec3(y), c, 1.12);
			r.rgb = clamp(c, vec3(0.0), vec3(1.0)) * r.a;
		}
	} else if (modo == 6) {
		// Cinematográfico (Dobra Viva): curva S suave, realce morno nas altas luzes e vinheta discreta.
		r = bilinear(TEXTURE, coord_nitida(UV, tam));
		if (r.a > 0.002) {
			vec3 c = clamp(r.rgb / r.a, vec3(0.0), vec3(1.0));
			vec3 s = c * c * (3.0 - 2.0 * c);
			c = mix(c, s, 0.28);
			c *= mix(vec3(0.97, 0.99, 1.03), vec3(1.04, 1.01, 0.96), luma(c));
			vec2 v = UV * 2.0 - 1.0;
			c *= 1.0 - dot(v, v) * 0.06;
			r.rgb = clamp(c, vec3(0.0), vec3(1.0)) * r.a;
		}
	} else {
		// Nitidez reforçada (CAS leve em 1 passo): realça detalhes de texturas 3D/HD sem halos.
		ivec2 p = clamp(ivec2(floor(UV * tam)), ivec2(0), ivec2(tam) - 1);
		vec4 c = bilinear(TEXTURE, coord_nitida(UV, tam));
		if (c.a > 0.002) {
			vec4 n = texel(TEXTURE, p + ivec2(0, -1));
			vec4 s = texel(TEXTURE, p + ivec2(0, 1));
			vec4 l = texel(TEXTURE, p + ivec2(-1, 0));
			vec4 d = texel(TEXTURE, p + ivec2(1, 0));
			float w = n.a + s.a + l.a + d.a;
			if (w > 3.5) {
				vec3 c0 = c.rgb / c.a;
				vec3 avg = (n.rgb + s.rgb + l.rgb + d.rgb) / w;
				vec3 mn = min(c0, min(min(n.rgb, s.rgb), min(l.rgb, d.rgb)));
				vec3 mx = max(c0, max(max(n.rgb, s.rgb), max(l.rgb, d.rgb)));
				vec3 sharp = clamp(c0 + (c0 - avg) * 0.35, mn, mx);
				c.rgb = sharp * c.a;
			}
		}
		r = c;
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
static func codigo(sem_placa: bool) -> String:
	return SHADER.replace("render_mode unshaded;", "render_mode unshaded;\n#define SEM_PLACA") if sem_placa else SHADER
static func material(estilo: String, logico: Vector2, _sem_pontilhado: bool = false) -> ShaderMaterial:
	if _shader == null:
		_shader = Shader.new()
		_shader.code = codigo(Desempenho.sem_placa())
	var m := ShaderMaterial.new()
	m.shader = _shader
	m.set_shader_parameter("modo", int(MODOS.get(estilo, 0)))
	m.set_shader_parameter("jogo", logico if logico.x > 0 and logico.y > 0 else Vector2(256, 224))
	return m

static func filtro_textura(_estilo: String) -> int:
	return CanvasItem.TEXTURE_FILTER_NEAREST
