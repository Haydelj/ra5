#version 330 core

uniform vec2 res;
uniform sampler2D positive;

uniform float saturation;
uniform float dmax; //natural log units, D-max times ln 10
uniform float contrast;
uniform int monochrome;
//The channels are the print's layers, not Rec.2020's. The selected paper's primaries, a
//linear 3x3 to Rec.2020 (dye_primaries in stock_lut.hpp), the DNG's colour matrix; here
//only for layer_luma, the print itself goes through the dyes
uniform mat3 primaries;
//each layer's share of the print's luminance, through the selected paper's primaries
uniform vec3 layer_luma;

//a paper stock, see stock_lut.hpp. Each layer's dye amount for log in sampled evenly over
//[lut_lo, lut_hi] in row 0 of paper_curves, then the colour those amounts print, over
//[0, dye_max] on each axis
uniform int use_stock;
uniform sampler2D paper_curves;
uniform float lut_size;
uniform float lut_lo;
uniform float lut_hi;
uniform sampler3D paper_dyes;
uniform float dye_lut_size;
uniform float dye_max;
//the tanh's dyes, gaussian_dyes in stock_lut.hpp: each layer's density times tanh_dye_scale
//is its dye amount, so mid grey prints neutral, in paper_dyes over [0, dye_max]
uniform vec3 tanh_dye_scale;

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
const float log10_to_ln = 2.30258509;

vec3 to_log(vec3 lin)
{
	return log(lin) - log_grey;
}

vec3 to_lin(vec3 log)
{
	return exp(log + log_grey);
}

//where mid grey sits on the tanh, so it lands on mid grey out
float paper_grey_t()
{
	return 2.0 * log_grey / dmax + 1.0;
}

//the mid grey slope is 0.5 * dmax * scale * (1 - grey_t^2), solved for scale so D-max
//moves the black and shoulder but not the contrast. 2.0 sits just under Endura Premier
float paper_scale()
{
	const float paper_slope = 2.0;
	float grey_t = paper_grey_t();
	return paper_slope / (0.5 * dmax * (1.0 - grey_t * grey_t));
}

//A tanh standing in for the paper's D log E curve, anchored so mid grey in lands on mid
//grey out and the toe bottoms out at dmax. Kept in sync with paper_curve in dng.hpp.
vec3 paper_curve(vec3 log_in)
{
	//tanh * 0.5 - 0.5 runs from 0 at white to -1 at black, dmax stretches it to the paper
	vec3 log_out = tanh(log_in * paper_scale() + atanh(paper_grey_t())) * 0.5 - 0.5;
	return log_out * dmax - log_grey;
}

//The log in over which the tanh still moves: past a tanh argument of 4 it is within 0.04%
//of paper white or D-max. Anything mixing channels in log, the dyes and saturation, has to
//see them clamped to this first. An empty channel's log runs off toward -inf and would drag
//the others down with it, where a real layer just stops at D-max.
vec2 paper_range()
{
	return (vec2(-4.0, 4.0) - atanh(paper_grey_t())) / paper_scale();
}

//The colour the three dye amounts print together: their densities add, so what they let
//through multiplies. Returns linear, not log: a saturated dye colour can sit outside
//Rec.2020, a channel at or below 0.
vec3 print_dyes(vec3 amount)
{
	//onto texel centres, so the ends of each range land exactly on the first and last samples
	vec3 uvw = (amount / dye_max * (dye_lut_size - 1.0) + 0.5) / dye_lut_size;
	return texture(paper_dyes, uvw).rgb;
}

//Each layer is exposed by its own channel and puts down its own dye, so the stock's shadow
//crossovers come through, then the three dyes together give the print's colour.
vec3 stock_print(vec3 log_in)
{
	//onto texel centres, as in print_dyes
	vec3 u = ((log_in - lut_lo) / (lut_hi - lut_lo) * (lut_size - 1.0) + 0.5) / lut_size;

	float c = texture(paper_curves, vec2(u.r, 0.5)).r;
	float m = texture(paper_curves, vec2(u.g, 0.5)).g;
	float y = texture(paper_curves, vec2(u.b, 0.5)).b;
	return print_dyes(vec3(c, m, y));
}

//Every paper prints through its dyes' spectra. The tanh's curve gives each layer's log
//transmittance off mid grey, as a density, and its ideal dyes their amounts
vec3 print(vec3 log_in)
{
	if(use_stock == 1) return stock_print(log_in);
	return print_dyes(-(paper_curve(log_in) + log_grey) / log10_to_ln * tanh_dye_scale);
}

void main()
{
	vec2 uv = gl_FragCoord.xy / res;
	vec3 color = texture(positive, uv).rgb;

	vec3 log_in = to_log(color) * contrast;
	vec2 range = use_stock == 0 ? paper_range() : vec2(lut_lo, lut_hi);
	log_in = clamp(log_in, range.x, range.y);
	//on the exposures, before the paper, as the negative's own colour separation would
	//be. In log like the dyes, luma weights summing to 1 so grey stays put
	if(monochrome == 0) log_in = mix(vec3(dot(log_in, layer_luma)), log_in, saturation);

	//each layer develops its own dye, then the dyes give it colour. A B&W scan exposes all
	//three layers alike, and the print is seen for its tone alone
	if(monochrome == 1) color = vec3(dot(print(vec3(log_in.g)), bw_bias));
	else color = print(log_in);

	//to rec709, 2.2 standing in for the sRGB transfer
	color = pow(clamp(rec2020_to_rec709 * color, 0.0, 1.0), vec3(1.0 / 2.2));
	FragColor = vec4(color, 1.0);
}