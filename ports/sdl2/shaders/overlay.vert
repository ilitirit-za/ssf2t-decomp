#version 450
// The overlay's quads: positions in the picture's pixels, a texture's coordinates, a tint
layout(push_constant) uniform Overlay { vec2 output_size; } overlay;
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 coordinate;
layout(location = 2) in vec4 tint;
layout(location = 0) out vec2 uv;
layout(location = 1) out vec4 colour;
void main()
{
	uv = coordinate;
	colour = tint;
	gl_Position = vec4(position / overlay.output_size * 2.0 - 1.0, 0.0, 1.0);
}
