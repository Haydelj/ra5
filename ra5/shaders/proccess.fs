#version 330 core

uniform vec2 res;
uniform sampler2D negative;

uniform vec3 cmy;
uniform float exp;
uniform float contrast;
uniform float saturation;

out vec4 FragColor;

const float log_grey = -1.71479842809f;

vec3 to_log(vec3 lin)
{
	return log(lin) - log_grey;
}

vec3 to_lin(vec3 log)
{
	return exp(log + log_grey);
}

vec3 filmic_saturator(vec3 log_in)
{
	const float dmax = 8.0f;
	vec3 log_out = -log_in;
	log_out += log_grey + 0.7f;
	log_out += dmax / 2.0f;
	log_out /= dmax / 2.0f;
	log_out = tanh(log_out);
	log_out *= dmax / 2.0f;
	log_out -= dmax / 2.0f;
	log_out -= log_grey;
	return log_out;
}

vec3 vp_tonemap(vec3 neg_color, float gamma)
{
	return to_lin(filmic_saturator(to_log(neg_color) * 6.0f * gamma));
}

const mat3 rec709_to_xyz = mat3(
	vec3(0.412453f, 0.212671f, 0.019334f),
	vec3(0.357580f, 0.715160f, 0.119193f),
	vec3(0.180423f, 0.072169f, 0.950227f)
);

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

const mat3 xyz_to_rec2020 = mat3(
	vec3( 1.71666343, -0.66667384, 0.01764248),
	vec3(-0.35567332,  1.61645574, 0.01576830),
	vec3(-0.25336809,  0.01576830, 0.94224328)
);

const mat3 rec2020_to_rec709 = xyz_to_rec709 * rec2020_to_xyz;
const mat3 rec709_to_rec2020 = xyz_to_rec2020 * rec709_to_xyz;

void main()
{
    vec2 uv = gl_FragCoord.xy / res;
    vec3 color = texture(negative, uv).rgb * cmy * exp;
    color = mix(vec3(dot(color, vec3(0.2627, 0.6780, 0.0593))), color, saturation);
    color = vp_tonemap(color, contrast);
    color = rec2020_to_rec709 * color;
    color = clamp(color, 0.0f, 1.0f);
    color = pow(color, vec3(1.0f / 2.2f));
    FragColor = vec4(color, 1.0);
}