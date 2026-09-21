#version 330 core

uniform vec2 res;
uniform sampler2D negative;

uniform int use_film_emu;
uniform int tungsten_balance;
uniform float film_exposure;
uniform float film_gamma;

uniform vec3 cmy;
uniform float exposure;
uniform vec3 gamma_comp;

out vec4 FragColor;

const float log_grey = -1.71479842809;

vec3 to_log(vec3 lin)
{
	return log(lin) - log_grey;
}

vec3 to_lin(vec3 log)
{
	return exp(log + log_grey);
}

vec3 film_curve(vec3 log_in)
{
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

const vec3 bw_bias = vec3(0.2627, 0.6780, 0.0593); //rec.2020 luma
const vec3 d55 = vec3(1.0533, 0.9931, 0.8423);
const vec3 a32 = vec3(1.35535, 0.91556, 0.39176);

void main()
{
    vec2 uv = gl_FragCoord.xy / res;
    vec3 color = texture(negative, uv).rgb;

	//film emulation
	if(use_film_emu == 1)
	{
    	//film's layer sensitivities overlap far more than a digital CFA does, so the
    	//emulation gives up some colour separation before the curve
    	color = mix(vec3(dot(color, bw_bias)), color, 0.80);
		if(tungsten_balance == 1) color *= d55 / a32; //simulate tungsten film

		//add noise, todo: grain
		seed(uint(gl_FragCoord.y) * 314159u + uint(gl_FragCoord.x));
		color *= exp(0.5 * (vec3(randf(), randf(), randf()) - 0.5));

		color *= film_exposure;
		color = to_lin(film_curve(to_log(color)));
	}
	
	//gamma comp and white balance / exposure
	color = to_lin(to_log(color) * gamma_comp);
	color *= cmy / exposure;

	//the inversion: negate the density and divide out the stock's gamma, which leaves a
	//linear scene referred positive. the paper curve downstream supplies the contrast,
	//so it has this gamma factored out and must not put it back
	color = to_lin(-to_log(color) / film_gamma);
    FragColor = vec4(color, 1.0);
}