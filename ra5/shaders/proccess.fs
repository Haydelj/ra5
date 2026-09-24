#version 330 core

uniform vec2 res;
uniform sampler2D possitve;

uniform float saturation;
uniform float dmax;
uniform float contrast;

out vec4 FragColor;

const mat3 xyz_to_rec709 = mat3(
	vec3( 3.2406f, -0.9689f,  0.0557f),
	vec3(-1.5372f,  1.8758f, -0.2040f),
	vec3(-0.4986f,  0.0415f,  1.0570f)
);

const mat3 rec2020_to_xyz = mat3(
	vec3(0.63695351, 0.26269834, 0.00000000),
	vec3(0.14461919, 0.67800877, 0.02807314),
	vec3(0.16885585, 0.05929290, 1.06082723)
);

const mat3 rec2020_to_rec709 = xyz_to_rec709 * rec2020_to_xyz;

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
//grey out and the toe bottoms out at dmax. Kept in sync with paper_curve in main.cpp.
vec3 paper_curve(vec3 log_in)
{
	float grey_t = 2.0 * log_grey / dmax + 1.0;
	float grey = atanh(grey_t);
	//the mid grey slope is 0.5 * dmax * scale * (1 - grey_t^2), solved for scale so D-max
	//moves the black and shoulder but not the contrast. 2.0 sits just under Endura Premier
	const float paper_slope = 2.0;
	float scale = paper_slope / (0.5 * dmax * (1.0 - grey_t * grey_t));
	vec3 log_out = log_in;
	log_out = log_out * scale + grey;
	log_out = tanh(log_out) * 0.5 - 0.5;
	log_out = log_out * dmax - log_grey;
	return log_out;
}

vec3 tonemap(vec3 neg_color)
{
	vec3 pos_color = to_log(neg_color);
	pos_color = paper_curve(pos_color * contrast);
	return to_lin(pos_color);
}

const vec3 bw_bias = vec3(0.2627, 0.6780, 0.0593); //rec.2020 luma

void main()
{
    vec2 uv = gl_FragCoord.xy / res;
    vec3 color = texture(possitve, uv).rgb;

    color = tonemap(color);
    color = mix(vec3(dot(color, bw_bias)), color, saturation);

	//to rec709, 2.2 standing in for the sRGB transfer
    color = pow(clamp(rec2020_to_rec709 * color, 0.0, 1.0), vec3(1.0 / 2.2));
    FragColor = vec4(color, 1.0);
}