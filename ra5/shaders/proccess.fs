#version 330 core

uniform vec2 res;
uniform sampler2D negative;

uniform int use_film_emu;
uniform int tungsten_balance;
uniform mat3 film_mat;
uniform float film_exposure;

uniform vec3 cmy;
uniform float exposure;
uniform float contrast;
uniform float saturation;
uniform vec3 gamma_comp;
uniform float dmax;

out vec4 FragColor;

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
	vec3( 1.71666343, -0.66667384,  0.01764248),
	vec3(-0.35567332,  1.61645574, -0.04973099),
	vec3(-0.25336809,  0.01576830,  0.94224328)
);

const mat3 rec2020_to_rec709 = xyz_to_rec709 * rec2020_to_xyz;
const mat3 rec709_to_rec2020 = xyz_to_rec2020 * rec709_to_xyz;

const float log_grey = -1.71479842809;

vec3 to_log(vec3 lin)
{
	return log(lin) - log_grey;
}

vec3 to_lin(vec3 log)
{
	return exp(log + log_grey);
}

vec3 paper_curve(vec3 log_in)
{
	float grey = atanh(2.0 * log_grey / dmax + 1.0);
	vec3 log_out = -log_in;
	log_out = log_out * 0.72 + grey;
	log_out = tanh(log_out) * 0.5 - 0.5;
	log_out = log_out * dmax - log_grey;
	return log_out;
}

vec3 film_curve(vec3 log_in)
{
	// const float dmax2 = 5.0;
	// float grey = atanh(2.0 * log_grey / dmax2 + 1.0);
	// vec3 log_out = -log_in;
	// log_out = log_out * 0.25 + grey;
	// log_out = tanh(log_out) * 0.5 - 0.5;
	// log_out = log_out * dmax2 - log_grey;
	// return log_out;

	const float shld = 0.46; //shoulder size
	const float dmin = -1.61; //dmin for film
	const float c = dmin + shld;

	vec3 log_out = log_in * 0.6; //0.6 is the gamma of CN film
	for(int i = 0; i < 3; ++i)
		if(log_out[i] < c)
		{
			float x = log_out[i] - c;
			x = tanh(x / shld) * shld;
			log_out[i] = x + c;
		}
	return -log_out;
}

vec3 tonemap(vec3 neg_color)
{
	vec3 pos_color = to_log(neg_color);
	pos_color = paper_curve(pos_color * contrast);
	return to_lin(pos_color);
}

uint rng_state;

void seed(uint seed)
{
	rng_state = seed;
    rng_state ^= (rng_state << 13);
    rng_state ^= (rng_state >> 17);
    rng_state ^= (rng_state << 5);
}

uint randi()
{
    rng_state = 1664525u * rng_state + 1013904223u;
    return rng_state;
}

float randf() 
{
    return uintBitsToFloat((randi() & 0x007FFFFFu) | 0x3F800000u) - 1.0;
}

//const vec3 bw_bias = vec3(0.2627, 0.6780, 0.0593);
const vec3 bw_bias = vec3(0.333, 0.333, 0.333);
const vec3 d65 = vec3(1.0, 1.0, 1.0);
const vec3 d55 = vec3(1.0533, 0.9931, 0.8423);
const vec3 a32 = vec3(1.35535, 0.91556, 0.39176);

void main()
{
    vec2 uv = gl_FragCoord.xy / res;
    vec3 color = texture(negative, uv).rgb;

	//film emulation
	if(use_film_emu == 1)
	{
    	color = mix(vec3(dot(color, bw_bias)), color, 0.80);
		if(tungsten_balance == 1) color *= d55 / a32; //simulate tungsten film
		//color = film_mat * color;
		//color = max(vec3(1.0e-6), color);

		//seed(uint(gl_FragCoord.y) * 314159u + uint(gl_FragCoord.x));
		//color *= exp(0.5 * (vec3(randf(), randf(), randf()) - 0.5));

		color *= film_exposure;
		color = to_lin(film_curve(to_log(color)));
	}
	
	//gamma comp and white balance
	color = to_lin(to_log(color) * gamma_comp);
	color /= exposure;
	color *= cmy;

	//paper emulation
    color = tonemap(color);
    color = mix(vec3(dot(color, bw_bias)), color, saturation);

	//convert to rec709
    color = pow(clamp(rec2020_to_rec709 * color, 0.0, 1.0), vec3(1.0 / 2.2));
    FragColor = vec4(color, 1.0);
}