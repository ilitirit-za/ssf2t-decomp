#version 450
// The game pass: the board's frame into its place, by the shader chosen (display.h's display_shader)
layout(push_constant) uniform Pass
{
	vec4 place;
	vec2 output_size;
	vec2 frame_size;
	int mode;
	float time;
} pass;
layout(set = 0, binding = 0) uniform sampler2D frame;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;

vec3 texel(vec2 at)
{
	ivec2 size = ivec2(pass.frame_size);
	return texelFetch(frame, clamp(ivec2(floor(at)), ivec2(0), size - 1), 0).rgb;
}

// The frame a whole number of times larger with sharp pixels, then smoothly the rest of the way: SDL's renderer's way
// (a nearest copy 'times' larger, sampled linearly), done in one step
vec3 sharp()
{
	float times = max(1.0, min(floor(pass.place.z / pass.frame_size.x), floor(pass.place.w / pass.frame_size.y)));
	vec2 virtual_size = pass.frame_size * times;
	vec2 at = uv * virtual_size - 0.5;
	vec2 whole = floor(at), part = at - whole;
	vec3 c00 = texel(clamp(whole, vec2(0), virtual_size - 1) / times);
	vec3 c10 = texel(clamp(whole + vec2(1, 0), vec2(0), virtual_size - 1) / times);
	vec3 c01 = texel(clamp(whole + vec2(0, 1), vec2(0), virtual_size - 1) / times);
	vec3 c11 = texel(clamp(whole + vec2(1, 1), vec2(0), virtual_size - 1) / times);
	return mix(mix(c00, c10, part.x), mix(c01, c11, part.x), part.y);
}

vec3 nearest()
{
	return texel(uv * pass.frame_size);
}

// Dark lines between the frame's lines: each line's brightness falls off from its middle
vec3 scanlines(vec3 c)
{
	float line = fract(uv.y * pass.frame_size.y);
	float shape = 1.0 - 0.45 * pow(abs(line - 0.5) * 2.0, 2.0);
	return c * shape * 1.08;
}

// A CRT's look: the scanlines, an aperture grille across the picture's pixels, a little glow, a soft vignette
vec3 crt(vec3 c)
{
	vec3 glow = (texel(uv * pass.frame_size + vec2(-1, 0)) + texel(uv * pass.frame_size + vec2(1, 0))) * 0.5;
	c = mix(c, max(c, glow), 0.15);
	c = scanlines(c);
	float column = mod(gl_FragCoord.x, 3.0);
	vec3 mask = column < 1.0 ? vec3(1.0, 0.75, 0.75) : column < 2.0 ? vec3(0.75, 1.0, 0.75) : vec3(0.75, 0.75, 1.0);
	c *= mask * 1.15;
	vec2 centred = uv * 2.0 - 1.0;
	c *= 1.0 - 0.12 * dot(centred, centred);
	return c;
}

// ---- Jinc2: a two-lobe windowed Jinc resampler, written here from the filter's definition ----
// jinc(r) = 2 J1(pi r) / (pi r), J1 by Abramowitz and Stegun's approximations 9.4.4 and 9.4.6; the window is jinc
// stretched so that its first zero falls on the filter's second (2.2331), the radius it ends at. Each output pixel
// weighs the 4 x 4 frame pixels around it by their distance (an elliptical average, as Jinc filters are), the weights
// summed to one, and then pulled half way back into the range of the four nearest (against the ringing of the lobes)
float bessel_j1_over_x(float x)
{
	if (x < 3.0)
	{
		float t = (x / 3.0) * (x / 3.0);
		return 0.5 + t * (-0.56249985 + t * (0.21093573 + t * (-0.03954289 + t * (0.00443319 + t * (-0.00031761
			+ t * 0.00001109)))));
	}
	float u = 3.0 / x;
	float f = 0.79788456 + u * (0.00000156 + u * (0.01659667 + u * (0.00017105 + u * (-0.00249511 + u * (0.00113653
		+ u * -0.00020033)))));
	float theta = x - 2.35619449 + u * (0.12499612 + u * (0.00005650 + u * (-0.00637879 + u * (0.00074348
		+ u * (0.00079824 + u * -0.00029166)))));
	return f * cos(theta) / (x * sqrt(x));
}

float jinc(float r)
{
	return 2.0 * bessel_j1_over_x(3.14159265 * r);
}

float jinc2_weight(float r)
{
	const float first_zero = 1.21967, second_zero = 2.23313;
	if (r >= second_zero)
		return 0.0;
	return jinc(r) * jinc(r * first_zero / second_zero);
}

vec3 jinc2()
{
	vec2 at = uv * pass.frame_size - 0.5;
	vec2 base = floor(at);
	vec3 sum = vec3(0.0);
	float total = 0.0;
	vec3 low = vec3(1.0), high = vec3(0.0);
	for (int y = -1; y <= 2; y++)
		for (int x = -1; x <= 2; x++)
		{
			vec2 place = base + vec2(x, y);
			vec3 c = texel(place);
			float w = jinc2_weight(length(at - place));
			sum += c * w;
			total += w;
			if (x >= 0 && x <= 1 && y >= 0 && y <= 1)
			{
				low = min(low, c);
				high = max(high, c);
			}
		}
	vec3 c = sum / total;
	return mix(c, clamp(c, low, high), 0.5);
}

// ---- MMPX: style-preserving pixel art magnification ----
// Copyright 2020 Morgan McGuire & Mara Gagiu, available under the MIT license
// (https://casual-effects.com/research/McGuire2021PixelArt/index.html): the authors' rules as their C++ reference has
// them (ITotalJustice/mmpx's C99 port), here for the one output pixel of the 2x picture this fragment needs. Colours
// are compared exactly (the frame's 8-bit values); the 2x picture is then scaled into place as Sharp scales the frame.
uint packed(ivec2 at)
{
	ivec2 size = ivec2(pass.frame_size);
	vec3 c = texelFetch(frame, clamp(at, ivec2(0), size - 1), 0).rgb;
	uvec3 b = uvec3(round(c * 255.0));
	return b.r << 16 | b.g << 8 | b.b;
}

vec3 unpacked(uint c)
{
	return vec3(float((c >> 16) & 255u), float((c >> 8) & 255u), float(c & 255u)) / 255.0;
}

uint luma(uint c)
{
	return ((c >> 16) & 255u) + ((c >> 8) & 255u) + (c & 255u) + 1u;
}

bool all_eq2(uint b, uint a0, uint a1) { return b == a0 && b == a1; }
bool all_eq3(uint b, uint a0, uint a1, uint a2) { return b == a0 && b == a1 && b == a2; }
bool all_eq4(uint b, uint a0, uint a1, uint a2, uint a3) { return b == a0 && b == a1 && b == a2 && b == a3; }
bool any_eq3(uint b, uint a0, uint a1, uint a2) { return b == a0 || b == a1 || b == a2; }
bool none_eq2(uint b, uint a0, uint a1) { return b != a0 && b != a1; }
bool none_eq4(uint b, uint a0, uint a1, uint a2, uint a3) { return b != a0 && b != a1 && b != a2 && b != a3; }

// The 2x picture's pixel at 'at' (its own coordinates)
vec3 mmpx(ivec2 at)
{
	ivec2 s = at >> 1;
	int quadrant = (at.x & 1) | (at.y & 1) << 1;    // 0 J (top left), 1 K, 2 L, 3 M
	uint A = packed(s + ivec2(-1, -1)), B = packed(s + ivec2(0, -1)), C = packed(s + ivec2(1, -1));
	uint D = packed(s + ivec2(-1, 0)), E = packed(s), F = packed(s + ivec2(1, 0));
	uint G = packed(s + ivec2(-1, 1)), H = packed(s + ivec2(0, 1)), I = packed(s + ivec2(1, 1));
	uint J = E, K = E, L = E, M = E;
	if (A != E || B != E || C != E || D != E || F != E || G != E || H != E || I != E)
	{
		uint P = packed(s + ivec2(0, -2)), S = packed(s + ivec2(0, 2));
		uint Q = packed(s + ivec2(-2, 0)), R = packed(s + ivec2(2, 0));
		uint Bl = luma(B), Dl = luma(D), El = luma(E), Fl = luma(F), Hl = luma(H);

		// 1:1 slope rules
		if ((D == B && D != H && D != F) && (El >= Dl || E == A) && any_eq3(E, A, C, G) && ((El < Dl) || A != D || E != P || E != Q)) J = D;
		if ((B == F && B != D && B != H) && (El >= Bl || E == C) && any_eq3(E, A, C, I) && ((El < Bl) || C != B || E != P || E != R)) K = B;
		if ((H == D && H != F && H != B) && (El >= Hl || E == G) && any_eq3(E, A, G, I) && ((El < Hl) || G != H || E != S || E != Q)) L = H;
		if ((F == H && F != B && F != D) && (El >= Fl || E == I) && any_eq3(E, C, G, I) && ((El < Fl) || I != H || E != R || E != S)) M = F;

		// Intersection rules
		if ((E != F && all_eq4(E, C, I, D, Q) && all_eq2(F, B, H)) && (F != packed(s + ivec2(3, 0)))) { K = F; M = F; }
		if ((E != D && all_eq4(E, A, G, F, R) && all_eq2(D, B, H)) && (D != packed(s + ivec2(-3, 0)))) { J = D; L = D; }
		if ((E != H && all_eq4(E, G, I, B, P) && all_eq2(H, D, F)) && (H != packed(s + ivec2(0, 3)))) { L = H; M = H; }
		if ((E != B && all_eq4(E, A, C, H, S) && all_eq2(B, D, F)) && (B != packed(s + ivec2(0, -3)))) { J = B; K = B; }
		if (Bl < El && all_eq4(E, G, H, I, S) && none_eq4(E, A, D, C, F)) { J = B; K = B; }
		if (Hl < El && all_eq4(E, A, B, C, P) && none_eq4(E, D, G, I, F)) { L = H; M = H; }
		if (Fl < El && all_eq4(E, A, D, G, Q) && none_eq4(E, B, C, I, H)) { K = F; M = F; }
		if (Dl < El && all_eq4(E, C, F, I, R) && none_eq4(E, B, A, G, H)) { J = D; L = D; }

		// 2:1 slope rules
		if (H != B)
		{
			if (H != A && H != E && H != C)
			{
				if (all_eq3(H, G, F, R) && none_eq2(H, D, packed(s + ivec2(2, -1)))) L = M;
				if (all_eq3(H, I, D, Q) && none_eq2(H, F, packed(s + ivec2(-2, -1)))) M = L;
			}
			if (B != I && B != G && B != E)
			{
				if (all_eq3(B, A, F, R) && none_eq2(B, D, packed(s + ivec2(2, 1)))) J = K;
				if (all_eq3(B, C, D, Q) && none_eq2(B, F, packed(s + ivec2(-2, 1)))) K = J;
			}
		}
		if (F != D)
		{
			if (D != I && D != E && D != C)
			{
				if (all_eq3(D, A, H, S) && none_eq2(D, B, packed(s + ivec2(1, 2)))) J = L;
				if (all_eq3(D, G, B, P) && none_eq2(D, H, packed(s + ivec2(1, -2)))) L = J;
			}
			if (F != E && F != A && F != G)
			{
				if (all_eq3(F, C, H, S) && none_eq2(F, B, packed(s + ivec2(-1, 2)))) K = M;
				if (all_eq3(F, I, B, P) && none_eq2(F, H, packed(s + ivec2(-1, -2)))) M = K;
			}
		}
	}
	uint chosen = quadrant == 0 ? J : quadrant == 1 ? K : quadrant == 2 ? L : M;
	return unpacked(chosen);
}

// The 2x picture into place: a whole number of times larger with sharp pixels, then smoothly (as sharp())
vec3 mmpx_sharp()
{
	vec2 big = pass.frame_size * 2.0;
	float times = max(1.0, min(floor(pass.place.z / big.x), floor(pass.place.w / big.y)));
	vec2 virtual_size = big * times;
	vec2 at = uv * virtual_size - 0.5;
	vec2 whole = floor(at), part = at - whole;
	ivec2 limit = ivec2(virtual_size) - 1;
	vec3 c00 = mmpx(ivec2(clamp(whole, vec2(0), vec2(limit)) / times));
	vec3 c10 = mmpx(ivec2(clamp(whole + vec2(1, 0), vec2(0), vec2(limit)) / times));
	vec3 c01 = mmpx(ivec2(clamp(whole + vec2(0, 1), vec2(0), vec2(limit)) / times));
	vec3 c11 = mmpx(ivec2(clamp(whole + vec2(1, 1), vec2(0), vec2(limit)) / times));
	return mix(mix(c00, c10, part.x), mix(c01, c11, part.x), part.y);
}

void main()
{
	vec3 c;
	if (pass.mode == 4)
		c = jinc2();
	else if (pass.mode == 5)
		c = mmpx_sharp();
	else if (pass.mode == 1)
		c = nearest();
	else if (pass.mode == 2)
		c = scanlines(sharp());
	else if (pass.mode == 3)
		c = crt(sharp());
	else
		c = sharp();
	colour = vec4(clamp(c, 0.0, 1.0), 1.0);
}
