#version 330 core

uniform vec2 res;
uniform vec2 tex_res;
uniform float margin; //1 fills the target, more leaves paper around the image
uniform sampler2D negative; //the scan
uniform sampler3D paper; //the positive in stops from mid grey to the print, see lut.hpp
uniform vec2 lut_range; //stops at the first and last node
uniform float lut_size;

//the inversion, set from invert.hpp, see there
uniform float exposure; //stops
uniform float contrast; //log2 of the gamma multiplier
uniform float temp;
uniform float tint;
uniform vec3 film_base;
uniform float film_gamma;
uniform float grey_density;

out vec4 FragColor;

//invert in invert.hpp, kept in sync by hand
vec3 invert(vec3 color)
{
	//dividing by the base takes the mask out and leaves the density above D-min. the floor
	//keeps a scan's black (the film holder, clipped noise) off infinity
	vec3 above_base = film_base / max(color, 1.0e-6);
	//gamma 1 about the grey card, exposed. exposure comes first so contrast pivots on mid grey
	//as exposed, and its stops are scaled by the contrast
	vec3 positive = pow(above_base / pow(10.0, grey_density), vec3(1.0 / film_gamma)) * exp2(exposure);
	positive = 0.18 * pow(positive, vec3(exp2(contrast)));

	//gains on the scene-linear positive. temp moves red and blue half a stop each way per
	//unit, tint green half a stop
	return positive * exp2(0.5 * vec3(temp, -tint, -temp));
}

//linear to the sRGB display's encoding
vec3 encode_srgb(vec3 lin)
{
	lin = clamp(lin, 0.0, 1.0);
	return mix(lin * 12.92, 1.055 * pow(lin, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, lin));
}

//Fits the image to the window at its own aspect, flipped to image row order, and prints it.
void main()
{
	vec2 uv = gl_FragCoord.xy / res - 0.5;
	uv.y = -uv.y;
	uv.x *= res.x / res.y * tex_res.y / tex_res.x;
	uv *= margin;
	uv += 0.5;

	//the margin is the paper's own white, not a bright positive printed
	if(any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0))))
	{
		FragColor = vec4(1.0);
		return;
	}

	//filtered on the negative, so the downsampling averages the light through it, as an
	//enlarger's lens would
	vec3 positive = invert(texture(negative, uv).rgb);
	vec3 stops = log2(max(positive, 1.0e-10) / 0.18);
	//onto the lookup's texel centres
	vec3 coord = (stops - lut_range.x) / (lut_range.y - lut_range.x);
	coord = (coord * (lut_size - 1.0) + 0.5) / lut_size;
	FragColor = vec4(encode_srgb(texture(paper, coord).rgb), 1.0);
}
