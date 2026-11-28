#version 450
// The overlay: the image's texel (a white one for a rectangle) tinted, blended by its alpha
layout(set = 0, binding = 0) uniform sampler2D image;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 colour;
layout(location = 0) out vec4 result;
void main()
{
	result = texture(image, uv) * colour;
}
