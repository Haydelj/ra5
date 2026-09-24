#version 330 core

uniform vec2 res;
uniform sampler2D positive;

uniform float saturation;
uniform float dmax; //natural log units, D-max times ln 10
uniform float contrast;

out vec4 FragColor;

const mat3 xyz_to_rec709 = mat3(
	vec3( 3.2406, -0.9689,  0.0557),
	vec3(-1.5372,  1.8758, -0.2040),
	vec3(-0.4986,  0.0415,  1.0570)
);

const mat3 rec2020_to_xyz = mat3(
	vec3(0.63695351, 0.26269834, 0.00000000),
	vec3(0.14461919, 0.67800877, 0.02807314),
	vec3(0.16885585, 0.05929290, 1.06082723)
);

const mat3 rec2020_to_rec709 = xyz_to_rec709 * rec2020_to_xyz;

const vec3 bw_bias = vec3(0.2627, 0.6780, 0.0593); //rec.2020 luma

const float log_grey = -1.71479842809;

vec3 to_log(vec3 lin)
{
	return log(lin) - log_grey;
}

vec3 to_lin(vec3 log)
{
	return exp(log + log_grey);
}

//A tanh standing in for the paper's D log E curve, anchored so mid grey in lands on mid
//grey out and the toe bottoms out at dmax. Kept in sync with paper_curve in dng.hpp.
vec3 paper_curve(vec3 log_in)
{
	float grey_t = 2.0 * log_grey / dmax + 1.0;
	float grey = atanh(grey_t);

	//the mid grey slope is 0.5 * dmax * scale * (1 - grey_t^2), solved for scale so D-max
	//moves the black and shoulder but not the contrast. 2.0 sits just under Endura Premier
	const float paper_slope = 2.0;
	float scale = paper_slope / (0.5 * dmax * (1.0 - grey_t * grey_t));

	//tanh * 0.5 - 0.5 runs from 0 at white to -1 at black, dmax stretches it to the paper
	vec3 log_out = tanh(log_in * scale + grey) * 0.5 - 0.5;
	return log_out * dmax - log_grey;
}

void main()
{
	vec2 uv = gl_FragCoord.xy / res;
	vec3 color = texture(positive, uv).rgb;

	color = to_lin(paper_curve(to_log(color) * contrast));
	color = mix(vec3(dot(color, bw_bias)), color, saturation);

	//to rec709, 2.2 standing in for the sRGB transfer
	color = pow(clamp(rec2020_to_rec709 * color, 0.0, 1.0), vec3(1.0 / 2.2));
	FragColor = vec4(color, 1.0);
}