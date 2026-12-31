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

// ---- Tube: the tube modelled, rather than drawn over ----
// What crt-royale (CyberLab's presets of it) does in eighteen passes, as much of it as one pass can hold. Four
// things it does that the CRT look above does not:
//
//   the work is done in light, not in the numbers the frame stores, so the beam and the mask darken the picture
//   the way light darkens rather than the way bytes do, and nothing needs a brightness fudge afterwards;
//
//   the beam's spot widens with how bright the line is, so white fills the gaps between the lines and midtones
//   keep their scanlines, which is the whole reason a bright CRT does not look striped;
//
//   the mask is a cosine across the triad, box-filtered over the output pixel, which is exact at any triad size:
//   its mean is one whatever the strength, so white stays white, and when the screen cannot resolve the stripes
//   the filter fades them to flat grey instead of aliasing into moire;
//
//   the triad is a size on the screen rather than a count of pixels, so the phosphors look the same on a 1080p
//   screen and a 4K one, and the red and blue guns are pulled slightly apart as a real tube's are.
const float TUBE_GAMMA = 2.5;      // the gamma the frame was drawn for on a tube
const float SCREEN_GAMMA = 2.2;    // the gamma this screen wants back
const float MASK_STRENGTH = 0.55;  // how deep the mask's stripes are (0 none, 1 full)
const float BEAM_MIN = 0.20;       // the beam's spot where the line is darkest, in scanlines
const float BEAM_MAX = 0.42;       // and where it is brightest: wide enough that white fills the gaps
const float BEAM_POWER = 0.55;     // how quickly the spot widens as the line brightens
const float HALATION = 0.07;       // the light that comes back through the glass around a bright place
const vec2 HALO_SPREAD = vec2(1.5, 1.2);  // and how far it spreads, in frame pixels (a Gaussian's deviation)
const float CONVERGE_R = 0.17;     // the guns pulled apart, in frame pixels
const float CONVERGE_B = -0.12;
const float TAU = 6.28318531;

vec3 to_light(vec3 c)
{
	return pow(max(c, vec3(0.0)), vec3(TUBE_GAMMA));
}

vec3 to_screen(vec3 c)
{
	return pow(max(c, vec3(0.0)), vec3(1.0 / SCREEN_GAMMA));
}

// One line of the frame at a horizontal place, sharp but for the one output pixel the edge falls in: the step
// between two frame pixels spread over exactly one pixel of the screen, however many times larger it is drawn
vec3 line_at(float row, float x, float scale)
{
	float left = floor(x - 0.5);
	float part = (x - 0.5) - left;
	float edge = clamp((part - 0.5) * scale + 0.5, 0.0, 1.0);

	return mix(texel(vec2(left, row)), texel(vec2(left + 1.0, row)), edge);
}

// A line in light, its three guns a little out of line with each other
vec3 line_light(float row, float x, float scale)
{
	return to_light(vec3(line_at(row, x + CONVERGE_R, scale).r, line_at(row, x, scale).g,
		line_at(row, x + CONVERGE_B, scale).b));
}

vec3 tube()
{
	vec2 at = uv * pass.frame_size;
	float scale = max(1.0, pass.place.z / pass.frame_size.x);
	vec3 light = vec3(0.0);

	// the three lines the beam could reach from here, each with a spot of its own: a bright line spreads wide
	// enough to fill the gap, a dark one stays thin and leaves the gap dark
	float first = floor(at.y - 0.5);
	for (float n = 0.0; n < 3.0; n += 1.0)
	{
		float row = first + n;
		vec3 c = line_light(row, at.x, scale);
		float lit = dot(c, vec3(0.2126, 0.7152, 0.0722));
		float spot = mix(BEAM_MIN, BEAM_MAX, pow(clamp(lit, 0.0, 1.0), BEAM_POWER));
		float away = at.y - (row + 0.5);

		light += c * exp(-(away * away) / (2.0 * spot * spot)) / (spot * 2.50662827);
	}

	// the phosphors: a triad is a size on the screen, so it looks the same however many pixels the screen has
	float triad = clamp(3.0 * pass.output_size.y / 1080.0, 3.0, 8.0);
	float across = 1.0 / triad;                       // how much of a triad one output pixel covers
	float blurred = across < 0.0001 ? 1.0 : sin(3.14159265 * across) / (3.14159265 * across);
	vec3 mask = vec3(1.0) + MASK_STRENGTH * blurred
		* cos(TAU * (gl_FragCoord.x / triad - vec3(0.0, 1.0 / 3.0, 2.0 / 3.0)));
	// (the brightest places keep their whites: a mask that is still at full depth there would clip them)
	float strong = smoothstep(0.75, 1.0, dot(light, vec3(0.2126, 0.7152, 0.0722)));
	light *= max(mix(mask, vec3(1.0), strong), vec3(0.0));

	// the glass: a wide, weak glow that is in front of the phosphors and so is not masked by them. A smooth blur
	// of the frame pixels around this place, weighed by their distance from it, never a few shifted copies: on a
	// dark ground the gamma lifts even a faint copy into a ghost of the picture beside it
	vec2 centre = floor(at);
	vec3 halo = vec3(0.0);
	float weights = 0.0;
	for (float j = -2.0; j <= 2.0; j += 1.0)
		for (float i = -3.0; i <= 3.0; i += 1.0)
		{
			vec2 place = centre + vec2(i, j);
			vec2 d = (place + 0.5 - at) / HALO_SPREAD;
			float w = exp(-0.5 * dot(d, d));
			halo += to_light(texel(place)) * w;
			weights += w;
		}
	light += halo * (HALATION / weights);

	vec2 centred = uv * 2.0 - 1.0;
	light *= 1.0 - 0.07 * dot(centred, centred);
	return to_screen(light);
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
	else if (pass.mode == 6)
		c = tube();
	else
		c = sharp();
	colour = vec4(clamp(c, 0.0, 1.0), 1.0);
}
