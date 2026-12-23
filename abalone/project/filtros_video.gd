extends RefCounted
## Presentation filters over the native 1x picture (TAF2 frame).
## Lightweight build: keeps only Original (sharp bilinear), Suavizado (cubic bilinear) and Varredura suave (scanlines),
## preserving the 255,0,254 color-key for Octopath UI panels without heavy multi-pass/xBR/NTSC/bloom/dedither sampling.
const MODOS := {"nitido": 0, "suave": 1, "scanlines": 2}
const SHADER := """
shader_type canvas_item;
render_mode unshaded;
uniform int modo = 0;                     // 0 nítido, 1 suave, 2 varredura suave
uniform vec2 jogo = vec2(256.0, 224.0);   // pixels do próprio jogo (tamanho lógico)
uniform bool chave = true;                // cor-chave 255,0,254 transparente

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

void fragment() {
	vec4 r;
	if (modo == 0) {
		vec2 tam = vec2(textureSize(TEXTURE, 0));
		vec2 t = UV * tam;
		vec2 escala = max(vec2(1.0), 1.0 / max(fwidth(t), vec2(1e-5)));
		vec2 f = fract(t) - 0.5;
		vec2 m = 0.5 - 0.5 / escala;
		vec2 g = (f - clamp(f, -m, m)) * escala;
		r = bilinear(TEXTURE, floor(t) + 0.5 + g);
	} else if (modo == 1) {
		vec2 tam = vec2(textureSize(TEXTURE, 0));
		vec2 u = UV * tam - 0.5;
		vec2 i = floor(u);
		vec2 w = u - i;
		w = w * w * (3.0 - 2.0 * w);
		r = bilinear(TEXTURE, i + 0.5 + w);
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
	if (r.a <= 0.002) {
		COLOR = vec4(0.0);
	} else {
		COLOR = vec4(enc(r.rgb / r.a), clamp(r.a, 0.0, 1.0));
	}
}
"""
static var _shader: Shader
static func material(estilo: String, logico: Vector2, _sem_pontilhado: bool = false) -> ShaderMaterial:
	if _shader == null:
		_shader = Shader.new()
		_shader.code = SHADER
	var m := ShaderMaterial.new()
	m.shader = _shader
	m.set_shader_parameter("modo", int(MODOS.get(estilo, 0)))
	m.set_shader_parameter("jogo", logico if logico.x > 0 and logico.y > 0 else Vector2(256, 224))
	return m

static func filtro_textura(_estilo: String) -> int:
	return CanvasItem.TEXTURE_FILTER_NEAREST
