#version 450
// The game pass's quad: the frame's place in the picture, in pixels (display_vulkan.cpp's push constants)
layout(push_constant) uniform Pass
{
	vec4 place;        // x, y, width, height in the picture's pixels
	vec2 output_size;  // the picture's
	vec2 frame_size;   // the board's frame
	int mode;          // display_shader
	float time;        // seconds, for the shaders that move
} pass;
layout(location = 0) out vec2 uv;
void main()
{
	const vec2 corners[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(0, 1));
	vec2 corner = corners[gl_VertexIndex];
	vec2 pixel = pass.place.xy + corner * pass.place.zw;
	uv = corner;
	gl_Position = vec4(pixel / pass.output_size * 2.0 - 1.0, 0.0, 1.0);
}
