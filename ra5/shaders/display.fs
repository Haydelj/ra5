#version 330 core

uniform vec2 res;
uniform vec2 tex_res;
uniform sampler2D tex;

out vec4 FragColor;

//Fits the image to the window at its own aspect, flipped to image row order.
void main()
{
	vec2 uv = gl_FragCoord.xy / res - 0.5;
	uv.y = -uv.y;
	uv.x *= res.x / res.y * tex_res.y / tex_res.x;
	uv *= 1.2; //leaves a margin around the image
	FragColor = vec4(texture(tex, uv + 0.5).rgb, 1.0);
}