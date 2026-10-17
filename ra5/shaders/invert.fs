#version 330 core

uniform vec2 res;
uniform sampler2D negative;

uniform float film_gamma;

uniform vec3 cmy;
uniform float exposure;
uniform vec3 gamma_comp;
//the scan's Status M transmittances to what the paper's layers would read, see
//status_m_to_paper in stock_lut.hpp. Identity when off
uniform mat3 scan_to_paper;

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

void main()
{
	vec2 uv = gl_FragCoord.xy / res;
	vec3 color = texture(negative, uv).rgb;
	//first, on the scan as it was read: two sensors on the same light, so linear. Clamped as
	//a pixel near black can come out of the mix at or below 0
	color = max(scan_to_paper * color, vec3(1.0e-6));

	//gamma comp and white balance / exposure
	color = to_lin(to_log(color) * gamma_comp);
	color *= cmy / exposure;

	//the inversion: negate the density and divide out the stock's gamma, which leaves a
	//linear scene referred positive. the paper curve downstream supplies the contrast,
	//so it has this gamma factored out and must not put it back
	color = to_lin(-to_log(color) / film_gamma);
	FragColor = vec4(color, 1.0);
}