#pragma once
#include "stdafx.hpp"

//The print, as one model every paper is data in (Inverter): the negative's Status M densities
//go through m_to_sense to each layer's log E, through its curve to a dye amount (or a density),
//and the dyes under D65 (or additive primaries) to the colour the print shows, linear Rec.2020.
//What differs between papers is only what's loaded into it.

//The spectral grid everything is resampled onto, 380 to 780 nm.
const int32_t spectral_lo = 380; //nm
const int32_t spectral_step = 5; //nm
const int32_t spectral_count = 81;

//CIE 1931 2 degree colour matching functions, ybar peaking at 1 at 555 nm
const glm::vec3 cie_1931_xyz[spectral_count] = {
	{0.001368f, 0.000039f, 0.006453f}, {0.002236f, 0.000064f, 0.010554f}, {0.004242f, 0.000120f, 0.020058f},
	{0.007648f, 0.000217f, 0.036225f}, {0.014307f, 0.000396f, 0.067878f}, {0.023185f, 0.000640f, 0.110246f},
	{0.043500f, 0.001210f, 0.207486f}, {0.077613f, 0.002180f, 0.371455f}, {0.134350f, 0.004000f, 0.645869f},
	{0.214723f, 0.007300f, 1.039483f}, {0.283837f, 0.011600f, 1.386177f}, {0.328427f, 0.016840f, 1.623636f},
	{0.348203f, 0.023000f, 1.747787f}, {0.347983f, 0.029800f, 1.783342f}, {0.336126f, 0.038000f, 1.772847f},
	{0.318629f, 0.048000f, 1.744826f}, {0.290736f, 0.060000f, 1.669895f}, {0.251044f, 0.073900f, 1.528736f},
	{0.195317f, 0.090980f, 1.288176f}, {0.142069f, 0.112600f, 1.042334f}, {0.095619f, 0.139020f, 0.813289f},
	{0.057937f, 0.169300f, 0.616457f}, {0.032003f, 0.208020f, 0.465374f}, {0.014697f, 0.258600f, 0.353447f},
	{0.004899f, 0.323000f, 0.272113f}, {0.002399f, 0.407300f, 0.212388f}, {0.009298f, 0.503000f, 0.158266f},
	{0.029094f, 0.608200f, 0.111746f}, {0.063256f, 0.710000f, 0.078283f}, {0.109576f, 0.793200f, 0.057274f},
	{0.165463f, 0.862000f, 0.042178f}, {0.225700f, 0.914850f, 0.029852f}, {0.290336f, 0.954000f, 0.020308f},
	{0.359620f, 0.980300f, 0.013406f}, {0.433354f, 0.994950f, 0.008754f}, {0.511937f, 1.000000f, 0.005752f},
	{0.594368f, 0.995000f, 0.003902f}, {0.678250f, 0.978600f, 0.002751f}, {0.761932f, 0.952000f, 0.002101f},
	{0.842314f, 0.915400f, 0.001801f}, {0.916097f, 0.870000f, 0.001651f}, {0.978384f, 0.816300f, 0.001401f},
	{1.026073f, 0.757000f, 0.001100f}, {1.056466f, 0.694900f, 0.001000f}, {1.061966f, 0.631000f, 0.000800f},
	{1.045369f, 0.566800f, 0.000600f}, {1.002378f, 0.503000f, 0.000340f}, {0.938193f, 0.441200f, 0.000240f},
	{0.854261f, 0.381000f, 0.000190f}, {0.751234f, 0.321000f, 0.000100f}, {0.642258f, 0.265000f, 0.000050f},
	{0.541780f, 0.217000f, 0.000030f}, {0.447801f, 0.175000f, 0.000020f}, {0.360720f, 0.138200f, 0.000010f},
	{0.283437f, 0.107000f, 0.000000f}, {0.218652f, 0.081600f, 0.000000f}, {0.164864f, 0.061000f, 0.000000f},
	{0.121173f, 0.044580f, 0.000000f}, {0.087381f, 0.032000f, 0.000000f}, {0.063586f, 0.023200f, 0.000000f},
	{0.046760f, 0.017000f, 0.000000f}, {0.032893f, 0.011920f, 0.000000f}, {0.022695f, 0.008210f, 0.000000f},
	{0.015837f, 0.005723f, 0.000000f}, {0.011357f, 0.004102f, 0.000000f}, {0.008109f, 0.002929f, 0.000000f},
	{0.005789f, 0.002091f, 0.000000f}, {0.004109f, 0.001484f, 0.000000f}, {0.002899f, 0.001047f, 0.000000f},
	{0.002049f, 0.000740f, 0.000000f}, {0.001440f, 0.000520f, 0.000000f}, {0.001000f, 0.000361f, 0.000000f},
	{0.000690f, 0.000249f, 0.000000f}, {0.000476f, 0.000172f, 0.000000f}, {0.000332f, 0.000120f, 0.000000f},
	{0.000235f, 0.000085f, 0.000000f}, {0.000166f, 0.000060f, 0.000000f}, {0.000117f, 0.000042f, 0.000000f},
	{0.000083f, 0.000030f, 0.000000f}, {0.000059f, 0.000021f, 0.000000f}, {0.000042f, 0.000015f, 0.000000f}
};

//CIE D65, 100 at 560 nm
const float d65_spd[spectral_count] = {
	49.9755f, 52.3118f, 54.6482f, 68.7015f, 82.7549f, 87.1204f, 91.4860f, 92.4589f, 93.4318f,
	90.0570f, 86.6823f, 95.7736f, 104.8650f, 110.9360f, 117.0080f, 117.4100f, 117.8120f, 116.3360f,
	114.8610f, 115.3920f, 115.9230f, 112.3670f, 108.8110f, 109.0820f, 109.3540f, 108.5780f, 107.8020f,
	106.2960f, 104.7900f, 106.2390f, 107.6890f, 106.0470f, 104.4050f, 104.2250f, 104.0460f, 102.0230f,
	100.0000f, 98.1671f, 96.3342f, 96.0611f, 95.7880f, 92.2368f, 88.6856f, 89.3459f, 90.0062f,
	89.8026f, 89.5991f, 88.6489f, 87.6987f, 85.4936f, 83.2886f, 83.4939f, 83.6992f, 81.8630f,
	80.0268f, 80.1207f, 80.2146f, 81.2462f, 82.2778f, 80.2810f, 78.2842f, 74.0027f, 69.7213f,
	70.6652f, 71.6091f, 72.9790f, 74.3490f, 67.9765f, 61.6040f, 65.7448f, 69.8856f, 72.4863f,
	75.0870f, 69.3398f, 63.5927f, 55.0054f, 46.4182f, 56.6118f, 66.8054f, 65.0941f, 63.3828f
};

//XYZ (D65) to linear Rec.2020, the working space the print is rendered in: wide enough that
//the dyes' and primaries' colours stay positive through the per channel steps after them
//(view_print, render_primaries' saturation). display.fs takes it on to Rec.709
const glm::mat3 xyz_to_rec2020 = glm::transpose(glm::mat3(
	1.7166512f, -0.3556708f, -0.2533663f,
	-0.6666844f, 1.6164812f, 0.0157685f,
	0.0176399f, -0.0427706f, 0.9421031f
));

//Rec.2020's luminance weights, linear
const glm::vec3 rec2020_luma(0.2627f, 0.6780f, 0.0593f);

//The lookup's input on each axis, the positive in stops from mid grey, and its size. The
//print is flat well inside the range. Kept in sync with display.fs through lut_range.
const int32_t lut_size = 65; //a quarter stop and a bit per node
const float lut_lo = -10.0f;
const float lut_hi = 10.0f;

//The enlarger's lamp, tungsten, CIE illuminant A as Planck at 2856 K. Only its shape
//matters, the densities below are ratios against the bare lamp.
float illuminant_a(float nm)
{
	const float c2 = 1.4388e-2f; //m K
	float m = nm * 1e-9f;
	return 1.0f / (powf(m, 5.0f) * (expf(c2 / (m * 2856.0f)) - 1.0f));
}

//Reads "x, y" pairs, one per line, sorted on x.
std::vector<glm::vec2> load_csv(const std::filesystem::path& path)
{
	std::vector<glm::vec2> samples;
	std::ifstream file(path);
	float x, y;
	char comma;
	while(file >> x >> comma >> y) samples.emplace_back(x, y);
	std::sort(samples.begin(), samples.end(), [](glm::vec2 a, glm::vec2 b) { return a.x < b.x; });
	return samples;
}

//Linear between the samples, past the ends it holds the end value, or takes outside when
//that is given.
float interpolate(const std::vector<glm::vec2>& samples, float x, float outside = NAN)
{
	if(x <= samples.front().x) return std::isnan(outside) ? samples.front().y : outside;
	if(x >= samples.back().x) return std::isnan(outside) ? samples.back().y : outside;

	size_t hi = 1;
	while(samples[hi].x <= x) ++hi;
	glm::vec2 a = samples[hi - 1], b = samples[hi];
	return a.y + (x - a.x) / (b.x - a.x) * (b.y - a.y);
}

//A spectrum resampled onto the spectral grid.
std::vector<float> load_spectrum(const std::filesystem::path& path, float outside = NAN)
{
	std::vector<glm::vec2> samples = load_csv(path);
	std::vector<float> out(spectral_count, 0.0f);
	if(samples.size() < 2) return out;
	for(int32_t i = 0; i < spectral_count; ++i)
		out[i] = interpolate(samples, (float)(spectral_lo + i * spectral_step), outside);
	return out;
}


//c, m, y spectral density of one unit of each dye, per wavelength
using Dyes = std::array<glm::vec3, spectral_count>;

//A dye's spectral density on the grid. The datasheets stop short of it (Endura's at 400 and
//700 nm), and held flat past the ends a band would carry on absorbing at its edge value to
//780. Instead each end carries on as the last 20 nm of data head, an exponential decay, as an
//absorption band's flank does; one still rising at the edge is held, not run upward.
std::vector<float> load_dye_spectrum(const std::filesystem::path& path)
{
	std::vector<glm::vec2> samples = load_csv(path);
	std::vector<float> out = load_spectrum(path);
	if(samples.size() < 2) return out;

	const float reach = 20.0f; //nm
	glm::vec2 lo = samples.front(), hi = samples.back();
	glm::vec2 lo_inner = lo, hi_inner = hi;
	for(const glm::vec2& sample : samples)
		if(sample.x <= lo.x + reach) lo_inner = sample;
	for(auto it = samples.rbegin(); it != samples.rend(); ++it)
		if(it->x >= hi.x - reach) hi_inner = *it;

	//density lost per nm going outward, 0 when the band rises or there's nothing to read
	auto decay = [](glm::vec2 edge, glm::vec2 inner)
	{
		if(edge.y <= 0.0f || inner.y <= 0.0f || edge.x == inner.x) return 0.0f;
		return std::max(0.0f, logf(inner.y / edge.y) / fabsf(edge.x - inner.x));
	};
	float lo_decay = decay(lo, lo_inner), hi_decay = decay(hi, hi_inner);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		float nm = (float)(spectral_lo + i * spectral_step);
		if(nm < lo.x) out[i] = lo.y * expf(-lo_decay * (lo.x - nm));
		if(nm > hi.x) out[i] = hi.y * expf(-hi_decay * (nm - hi.x));
	}
	return out;
}

//A layer's log10 sensitivity on the spectral grid. The datasheets' graphs stop short of it, and
//cut off there a band would end in a cliff. Instead each end carries on falling at the last
//20 nm of data's log slope, a straight line in log as a band's flank is; an end that isn't
//falling outward is cut off, blind past the trace.
std::vector<float> load_log_sensitivity(const std::filesystem::path& path)
{
	const float blind = -30.0f;
	std::vector<glm::vec2> samples = load_csv(path);
	std::vector<float> out = load_spectrum(path, blind);
	if(samples.size() < 2) return out;

	const float reach = 20.0f; //nm
	glm::vec2 lo = samples.front(), hi = samples.back();
	glm::vec2 lo_inner = lo, hi_inner = hi;
	for(const glm::vec2& sample : samples)
		if(sample.x <= lo.x + reach) lo_inner = sample;
	for(auto it = samples.rbegin(); it != samples.rend(); ++it)
		if(it->x >= hi.x - reach) hi_inner = *it;

	//log sensitivity lost per nm going outward, 0 when it doesn't fall
	auto fall = [](glm::vec2 edge, glm::vec2 inner)
	{
		if(edge.x == inner.x) return 0.0f;
		return std::max(0.0f, (inner.y - edge.y) / fabsf(edge.x - inner.x));
	};
	float lo_fall = fall(lo, lo_inner), hi_fall = fall(hi, hi_inner);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		float nm = (float)(spectral_lo + i * spectral_step);
		if(nm < lo.x) out[i] = lo_fall > 0.0f ? lo.y - lo_fall * (lo.x - nm) : blind;
		if(nm > hi.x) out[i] = hi_fall > 0.0f ? hi.y - hi_fall * (nm - hi.x) : blind;
	}
	return out;
}

Dyes load_dyes(const std::filesystem::path& dir)
{
	const char* files[3] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv"};
	Dyes dyes;
	for(int32_t j = 0; j < 3; ++j)
	{
		std::vector<float> density = load_dye_spectrum(dir / files[j]);
		for(int32_t i = 0; i < spectral_count; ++i) dyes[i][j] = density[i];
	}
	return dyes;
}

//A silver image, or a chromogenic one taken as neutral: three equal dyes, flat, a third each,
//so equal amounts d are a flat density d and print exactly 10^-d.
Dyes neutral_dyes()
{
	Dyes dyes;
	dyes.fill(glm::vec3(1.0f / 3.0f));
	return dyes;
}

//What three sensors read off one unit of each dye, as densities against the bare light, a
//column per dye. sensors[k][i] is sensor k's response at wavelength i, light included.
glm::mat3 dye_densities(const std::vector<float> sensors[3], const Dyes& dyes)
{
	glm::mat3 out;
	for(int32_t k = 0; k < 3; ++k)
	{
		float bare = 0.0f;
		glm::vec3 through(0.0f);
		for(int32_t i = 0; i < spectral_count; ++i)
		{
			bare += sensors[k][i];
			through += sensors[k][i] * glm::pow(glm::vec3(10.0f), -dyes[i]);
		}
		for(int32_t j = 0; j < 3; ++j)
			out[j][k] = -log10f(through[j] / bare);
	}
	return out;
}

//The colour a print with these dye amounts shows under D65, linear Rec.2020. Bare paper is
//D65 itself and so exactly white: taking D-min off the curves has the eye adapted to the
//paper.
glm::vec3 render_dyes(const Dyes& dyes, glm::vec3 amount)
{
	//bare paper, the same every call
	static const glm::vec3 white = []
	{
		glm::vec3 xyz(0.0f);
		for(int32_t i = 0; i < spectral_count; ++i) xyz += d65_spd[i] * cie_1931_xyz[i];
		return xyz_to_rec2020 * xyz;
	}();
	glm::vec3 xyz(0.0f);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		//the dyes stack in the emulsion, so their densities add and their transmittances multiply
		float transmittance = powf(10.0f, -glm::dot(amount, dyes[i]));
		xyz += d65_spd[i] * transmittance * cie_1931_xyz[i];
	}
	return (xyz_to_rec2020 * xyz) / white;
}

//The dye amounts that print a neutral mid grey (or any colour near one, grey, linear
//Rec.2020), the printer's filtration. Equal densities aren't neutral to the eye, so this is
//solved for. Newton in log, where the render is close to linear in the amounts.
glm::vec3 solve_grey_dyes(const Dyes& dyes, glm::vec3 guess, glm::vec3 grey = glm::vec3(0.18f))
{
	const glm::vec3 target = glm::log(grey);
	glm::vec3 amount = guess;
	for(int32_t iteration = 0; iteration < 20; ++iteration)
	{
		glm::vec3 error = glm::log(render_dyes(dyes, amount)) - target;
		if(glm::all(glm::lessThan(glm::abs(error), glm::vec3(1e-6f)))) break;

		const float h = 1e-3f;
		glm::mat3 jacobian;
		for(int32_t c = 0; c < 3; ++c)
		{
			glm::vec3 step(0.0f);
			step[c] = h;
			jacobian[c] = (glm::log(render_dyes(dyes, amount + step)) - glm::log(render_dyes(dyes, amount - step))) / (2.0f * h);
		}
		amount -= glm::inverse(jacobian) * error;
	}
	return amount;
}

//The data every paper is read through.
const std::filesystem::path negative_dyes_dir = "./data/reference/negative_dyes";
const std::filesystem::path status_a_dir = "./data/reference/status_a";
const std::filesystem::path status_m_dir = "./data/reference/status_m";
const std::filesystem::path paper_data_dir = "./data/paper";

//A densitometer's spectral products, light included, red, green, blue.
void load_status(const std::filesystem::path& dir, std::vector<float> out[3])
{
	const char* files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};
	for(int32_t k = 0; k < 3; ++k)
		out[k] = load_spectrum(dir / files[k], 0.0f);
}

//The negative's Status M densities to the log exposures the paper's layers get through it.
//Status M and the paper are both sensors on the negative's dyes, the paper's under the
//enlarger's tungsten, but they see the dyes' side absorptions differently. Densities add,
//so this is a 3x3: the paper's reading of each dye against Status M's, P S^-1. Rows are
//scaled to sum to 1 so a grey the inverter balanced stays grey at every density, only the
//separation changes.
//The layers' log10 sensitivities are the files in sensitivity, one per row.
glm::mat3 status_m_to_layers(const std::filesystem::path sensitivity[3])
{
	std::vector<float> status_m[3], paper[3];
	load_status(status_m_dir, status_m);
	for(int32_t k = 0; k < 3; ++k)
	{
		//log10 sensitivity, its flanks carried on past the trace
		paper[k] = load_log_sensitivity(sensitivity[k]);
		for(int32_t i = 0; i < spectral_count; ++i)
			paper[k][i] = powf(10.0f, paper[k][i]) * illuminant_a((float)(spectral_lo + i * spectral_step));
	}

	Dyes negative = load_dyes(negative_dyes_dir);
	glm::mat3 m = dye_densities(paper, negative) * glm::inverse(dye_densities(status_m, negative));

	glm::mat3 rows = glm::transpose(m);
	for(int32_t k = 0; k < 3; ++k) rows[k] /= rows[k].x + rows[k].y + rows[k].z;
	return glm::transpose(rows);
}

//A colour paper's, its layers' sensitivities log_sensitivity_{r,g,b} in paper_dir.
glm::mat3 status_m_to_paper(const std::filesystem::path& paper_dir)
{
	const std::filesystem::path sensitivity[3] = {paper_dir / "log_sensitivity_r.csv",
		paper_dir / "log_sensitivity_g.csv", paper_dir / "log_sensitivity_b.csv"};
	return status_m_to_layers(sensitivity);
}

//A one-layer paper's: every layer through the one log10 sensitivity at path, three equal rows,
//so a one-layer paper is a three-layer one whose layers agree. On a B&W roll the negative's
//three are equal and the rows, summing to 1, don't matter.
glm::mat3 status_m_to_layer(const std::filesystem::path& path)
{
	const std::filesystem::path sensitivity[3] = {path, path, path};
	return status_m_to_layers(sensitivity);
}

//Three equal rows of weights, each layer exposed by the same mix of the negative's densities.
glm::mat3 equal_rows(glm::vec3 weights)
{
	return glm::mat3(glm::vec3(weights.x), glm::vec3(weights.y), glm::vec3(weights.z));
}

//RA5 Mono's films and lens filters, as the weights of the negative's red, green and blue
//densities that expose its one layer. Each is an idealised B&W film under daylight, flat from
//400 nm to its red edge, through a Wratten filter (logistic edges at 0.12/nm), least squares
//fitted as a sum of Portra 400's layers (each to a grey's exposure), negative weights dropped:
//Ortho to 580 nm, Ortho-pan to 620, Pan to 660, the filters on Pan (Yellow 8 above 470 nm,
//Orange 21 above 550, Red 25 above 590, Green 58 500 to 585, Blue 47 below 495). Ortho-pan lands
//beside Portra B&W's own (0.13/0.51/0.35). A B&W roll's channels are equal, so none of them
//matter there. Pan also exposes the silver papers on a colour roll.
struct MonoFilter
{
	const char* name;
	glm::vec3 weights;
};
const MonoFilter mono_filters[] = {
	{"Pan", {0.26f, 0.42f, 0.32f}},
	{"Ortho-pan", {0.14f, 0.50f, 0.36f}},
	{"Ortho", {0.01f, 0.56f, 0.43f}},
	{"Red", {1.0f, 0.0f, 0.0f}},
	{"Orange", {0.67f, 0.33f, 0.0f}},
	{"Yellow", {0.38f, 0.60f, 0.02f}},
	{"Green", {0.05f, 0.95f, 0.0f}},
	{"Blue", {0.0f, 0.09f, 0.91f}},
};
const int32_t mono_filter_count = sizeof(mono_filters) / sizeof(mono_filters[0]);
const int32_t mono_pan = 0;

//How finely every paper's curves are sampled, and how far either side of each layer's grey,
//in log E: past anything a print reaches (the LUT's 10 stops are 1.8 through a 0.6 negative).
//Odd, so the middle sample is grey itself.
const int32_t curve_size = 257;
const float curve_reach = 3.0f;
const int32_t curve_grey = curve_size / 2;

//How the dye amounts become colour.
enum class Render { subtractive, additive };

//A paper as the print reads it. Everything else (sensitivities, printer lights, the D-max aim,
//RA5's settings) is spent at load. Mono is data, not a mode: equal rows in m_to_sense, one curve
//in all three, neutral dyes or primaries summing to white.
struct Inverter
{
	//shared
	Render render = Render::subtractive;
	glm::mat3 m_to_sense = glm::mat3(1.0f); //Status M density to layer log E, rows summing to 1
	//which of mono_filters m_to_sense is, for a one-layer paper that takes one (RA5 Mono, the
	//silver papers), -1 for one exposed through its own sensitivity, or a colour paper
	int32_t filter = -1;
	//a silver paper's grades as its paper.txt lists them, the one loaded and the default
	std::vector<std::string> grades;
	int32_t grade = -1, default_grade = -1;
	//log E from each layer's grey, -curve_reach to curve_reach: dye amount, or density for
	//additive, the middle sample the layer's share of a neutral mid grey
	std::array<glm::vec3, curve_size> curves;
	//the negative contrast it was made to print, which the positive is put back to: 0.6 for
	//colour papers, 0.9 for the silver ones, made for B&W negatives as a scan reads them
	float negative_gamma = 0.6f;

	//subtractive
	Dyes dye_spectra;
	//how much brighter the print is shown, its aim grey to 18%, for a print film printed to a
	//lab's aim (see view_print), 1 for paper
	float view_gain = 1.0f;
	//where view_print's roll-off starts, a fraction of white
	float view_rolloff = 0.6f;

	//additive
	glm::mat3 primaries = glm::mat3(1.0f); //linear Rec.2020, a column per channel, summing to white
	float saturation = 1.0f;
};

//A one-layer paper exposed through mono_filters[filter].
void set_filter(Inverter& out, int32_t filter)
{
	glm::vec3 weights = mono_filters[filter].weights;
	out.filter = filter;
	out.m_to_sense = equal_rows(weights / (weights.x + weights.y + weights.z));
}

//The curves at log E from grey, per layer, between their samples, held past the ends.
glm::vec3 sample_curves(const std::array<glm::vec3, curve_size>& curves, glm::vec3 log_e)
{
	glm::vec3 out;
	for(int32_t k = 0; k < 3; ++k)
	{
		float x = glm::clamp((log_e[k] + curve_reach) / (2.0f * curve_reach), 0.0f, 1.0f) * (float)(curve_size - 1);
		int32_t i = std::min((int32_t)x, curve_size - 2);
		out[k] = glm::mix(curves[i][k], curves[i + 1][k], x - (float)i);
	}
	return out;
}

//log E from grey at sample i.
float curve_log_e(int32_t i)
{
	return curve_reach * (2.0f * (float)i / (float)(curve_size - 1) - 1.0f);
}

//The scene, linear with mid grey at 0.18, from the negative's transmittance relative to the
//roll's grey, and back: the negative's transmittance falls as the scene's exposure to the
//power gamma. invert() takes the scan to the positive at the film's gamma; the print puts the
//positive back to a negative at the paper's, so any film prints on any paper.
glm::vec3 negative_to_linear(glm::vec3 negative, float gamma)
{
	return 0.18f * glm::pow(negative, glm::vec3(-1.0f / gamma));
}

glm::vec3 linear_to_negative(glm::vec3 linear, float gamma)
{
	return glm::pow(linear / 0.18f, glm::vec3(-gamma));
}

//The print as the eye adapted to it sees it: scaled by gain, then above rolloff (a fraction of
//white) rolled off
//toward white, so a print shown brighter than paper keeps its highlights instead of clipping.
//Slope 1 where it starts, nothing passes 1. A lower rolloff starts sooner and is softer.
glm::vec3 view_print(glm::vec3 print, float gain, float rolloff)
{
	if(gain == 1.0f) return print;
	glm::vec3 out = print * gain;
	for(int32_t k = 0; k < 3; ++k)
		if(out[k] > rolloff) out[k] = rolloff + (1.0f - rolloff) * (1.0f - expf(-(out[k] - rolloff) / (1.0f - rolloff)));
	return out;
}

//Each channel's density to a transmittance driving its primary, then the saturation, in linear
//Rec.2020 from the grey of the same luminance, so neutrals never move and a colour keeps its
//lightness as with a digital edit.
glm::vec3 render_primaries(const Inverter& inverter, glm::vec3 density)
{
	glm::vec3 rgb = inverter.primaries * glm::pow(glm::vec3(10.0f), -density);
	float luma = glm::dot(rec2020_luma, rgb);
	return glm::max(luma + inverter.saturation * (rgb - luma), 0.0f);
}

//The print of a negative, its transmittance relative to the roll's grey per Status M channel,
//linear Rec.2020, paper white 1. The light through the negative is its log E: a denser
//negative passes less, so the layers' exposure falls as its density rises.
glm::vec3 print_negative(const Inverter& inverter, glm::vec3 negative)
{
	glm::vec3 log_e = inverter.m_to_sense * (glm::log(negative) / logf(10.0f));
	glm::vec3 amount = sample_curves(inverter.curves, log_e);
	if(inverter.render == Render::subtractive)
		return view_print(render_dyes(inverter.dye_spectra, amount), inverter.view_gain, inverter.view_rolloff);
	return render_primaries(inverter, amount);
}

//The print of a positive in stops from mid grey per channel, the lookup's and the profile's
//input: put back to the negative the paper was made to print.
glm::vec3 print_stops(const Inverter& inverter, glm::vec3 stops)
{
	return print_negative(inverter, linear_to_negative(0.18f * glm::exp2(stops), inverter.negative_gamma));
}

//Each layer's density printing a neutral scene, stops from mid grey, for the paper window's
//plot: subtractive in units of the layer's share of the grey print (0.745 at grey, wherever a
//LAD paper's aim puts it), additive the channel's own density.
glm::vec3 layer_density(const Inverter& inverter, float stops)
{
	//rows summing to 1, a neutral reaches every layer at the same log E
	glm::vec3 log_e(-inverter.negative_gamma * stops * log10f(2.0f));
	glm::vec3 amount = sample_curves(inverter.curves, log_e);
	if(inverter.render == Render::additive) return amount;
	return amount / inverter.curves[curve_grey] * -log10f(0.18f);
}

//A characteristic curve's density at log_e. Past the trace's toe it holds D-min; past its
//shoulder it carries on at the trace's last slope (over 0.15 log E), easing off to flat within
//a few tenths, as a shoulder does, rather than stopping dead. A trace that ends falling, a
//wobble, is held.
float sample_curve(const std::vector<glm::vec2>& curve, float log_e)
{
	glm::vec2 end = curve.back();
	if(log_e <= end.x) return interpolate(curve, log_e);
	glm::vec2 inner = end;
	for(auto it = curve.rbegin(); it != curve.rend(); ++it)
		if(it->x >= end.x - 0.15f) inner = *it;
	float slope = inner.x < end.x ? std::max(0.0f, (end.y - inner.y) / (end.x - inner.x)) : 0.0f;
	const float ease = 0.2f;
	return end.y + slope * ease * (1.0f - expf(-(log_e - end.x) / ease));
}

//A datasheet's curves sampled finely over their own log E range, the loaders' working copy
//before they're put about each layer's grey into an Inverter's curves.
struct Trace
{
	float lo = 0.0f, hi = 0.0f;
	std::vector<glm::vec3> amount;
	glm::vec3 grey; //each layer's log E for its share of a neutral mid grey
};
const int32_t trace_size = 2048;

//Samples layer amounts over lo to hi, each only growing with exposure: datasheet traces
//wobble in the toe, and can dip under D-min.
template<typename F> void sample_trace(Trace& trace, float lo, float hi, F amount_at)
{
	trace.lo = lo;
	trace.hi = hi;
	trace.amount.resize(trace_size);
	for(int32_t i = 0; i < trace_size; ++i)
	{
		trace.amount[i] = glm::max(amount_at(lo + (hi - lo) * (float)i / (float)(trace_size - 1)), 0.0f);
		if(i > 0) trace.amount[i] = glm::max(trace.amount[i], trace.amount[i - 1]);
	}
}

//Where layer k's amount first reaches amount, in log E, or NAN if it never does.
float find_log_e(const Trace& trace, int32_t k, float amount)
{
	if(amount <= 0.0f || amount >= trace.amount.back()[k]) return NAN;
	int32_t i = 1;
	while(trace.amount[i][k] < amount) ++i;
	float t = (amount - trace.amount[i - 1][k]) / (trace.amount[i][k] - trace.amount[i - 1][k]);
	return trace.lo + (trace.hi - trace.lo) * ((float)(i - 1) + t) / (float)(trace_size - 1);
}

//The trace about each layer's grey into the Inverter's curves, shifted by offset log E (a lab's
//printer lights, see load_paper).
void fill_curves(const Trace& trace, glm::vec3 offset, Inverter& out)
{
	for(int32_t i = 0; i < curve_size; ++i)
		for(int32_t k = 0; k < 3; ++k)
		{
			float x = glm::clamp((trace.grey[k] + offset[k] + curve_log_e(i) - trace.lo) / (trace.hi - trace.lo), 0.0f, 1.0f) * (float)(trace_size - 1);
			int32_t j = std::min((int32_t)x, trace_size - 2);
			out.curves[i][k] = glm::mix(trace.amount[j][k], trace.amount[j + 1][k], x - (float)j);
		}
}

//A colour stock off its datasheet: <paper_dir>'s density_curve_{r,g,b}, read through Status A,
//into each layer's own dye amount through out's dyes. false if missing or grey can't be reached.
bool load_stock_trace(const std::filesystem::path& paper_dir, const Dyes& dyes, Trace& trace)
{
	const char* curve_files[3] = {"density_curve_r.csv", "density_curve_g.csv", "density_curve_b.csv"};
	std::vector<glm::vec2> curve[3];
	for(int32_t k = 0; k < 3; ++k)
	{
		curve[k] = load_csv(paper_dir / curve_files[k]);
		if(curve[k].size() < 2) return false;
	}
	std::vector<float> status_a[3];
	load_status(status_a_dir, status_a);

	//The datasheet is Status A readings of a grey scale, all three layers at the same log E
	//and each reading mixing all three dyes through the others' side absorptions. Unmixed at
	//each log E they become each layer's own dye amount for its own exposure, which is what
	//lets the layers be driven separately. D-min comes off first, so paper white is white.
	glm::mat3 status_a_to_dye = glm::inverse(dye_densities(status_a, dyes));
	auto amount_at = [&](float log_e)
	{
		glm::vec3 density;
		for(int32_t k = 0; k < 3; ++k) density[k] = sample_curve(curve[k], log_e) - curve[k].front().y;
		return status_a_to_dye * density;
	};

	//each layer anchored at the exposure that puts down its share of a neutral mid grey, the
	//printer's filtration, so a grey card prints grey
	glm::vec3 grey = solve_grey_dyes(dyes, status_a_to_dye * glm::vec3(-log10f(0.18f)));
	auto anchor = [&]()
	{
		for(int32_t k = 0; k < 3; ++k) trace.grey[k] = find_log_e(trace, k, grey[k]);
		return !glm::any(glm::isnan(trace.grey));
	};
	//over the traces first to find grey, then over curve_reach either side of it
	sample_trace(trace, std::min({curve[0].front().x, curve[1].front().x, curve[2].front().x}),
		std::max({curve[0].back().x, curve[1].back().x, curve[2].back().x}), amount_at);
	if(!anchor()) return false;
	float centre = (trace.grey.x + trace.grey.y + trace.grey.z) / 3.0f;
	sample_trace(trace, centre - curve_reach - 1.0f, centre + curve_reach + 1.0f, amount_at);
	return anchor();
}

//A silver B&W paper's one characteristic curve (or a chromogenic one's, taken as neutral):
//reflection density over log E, D-min off so paper white is white, anchored where it prints
//18%. The silver's warm or cool tone isn't in the data. false if missing or it can't reach grey.
bool load_silver_trace(const std::filesystem::path& curve_path, Trace& trace)
{
	std::vector<glm::vec2> curve = load_csv(curve_path);
	if(curve.size() < 2) return false;
	auto amount_at = [&](float log_e) { return glm::vec3(sample_curve(curve, log_e) - curve.front().y); };
	float grey = -log10f(0.18f);
	sample_trace(trace, curve.front().x, curve.back().x, amount_at);
	float log_e_grey = find_log_e(trace, 0, grey);
	if(std::isnan(log_e_grey)) return false;
	sample_trace(trace, log_e_grey - curve_reach - 1.0f, log_e_grey + curve_reach + 1.0f, amount_at);
	trace.grey = glm::vec3(find_log_e(trace, 0, grey));
	return true;
}

//Fills out's curves with one neutral curve, its dyes already set: each layer's amount is
//neutral_density(log E from grey) times its dye amount per unit density in the neutral grey, so
//equal densities print neutral.
template<typename F> void fill_neutral(Inverter& out, F neutral_density)
{
	const float grey = -log10f(0.18f);
	glm::vec3 dye_scale = solve_grey_dyes(out.dye_spectra, glm::vec3(grey)) / grey;
	for(int32_t i = 0; i < curve_size; ++i) out.curves[i] = neutral_density(curve_log_e(i)) * dye_scale;
}

//Moves a stock's black to a Status A D-max aim (R, G, B) without moving grey or anything
//lighter: each layer's dye amount above grey's is stretched by a factor easing in from 1 at
//grey (a smoothstep, so the curve keeps its slope there) to what reaches the aim at the black.
//The blacks are solved together, each Status A reading seeing all three dyes. Paper white is
//density 0 here, D-min off, so the aim is taken above it.
void aim_dmax(Inverter& out, glm::vec3 aim)
{
	std::vector<float> status_a[3];
	load_status(status_a_dir, status_a);
	auto read = [&](glm::vec3 amount)
	{
		glm::vec3 density;
		for(int32_t k = 0; k < 3; ++k)
		{
			float bare = 0.0f, through = 0.0f;
			for(int32_t i = 0; i < spectral_count; ++i)
			{
				bare += status_a[k][i];
				through += status_a[k][i] * powf(10.0f, -glm::dot(amount, out.dye_spectra[i]));
			}
			density[k] = -log10f(through / bare);
		}
		return density;
	};

	glm::vec3 grey = out.curves[curve_grey];
	glm::vec3 black = out.curves[curve_size - 1];
	//Newton, the readings near linear in the amounts
	glm::vec3 target = black;
	for(int32_t n = 0; n < 20; ++n)
	{
		glm::mat3 jacobian;
		for(int32_t c = 0; c < 3; ++c)
		{
			glm::vec3 step(0.0f);
			step[c] = 1e-3f;
			jacobian[c] = (read(target + step) - read(target - step)) / 2e-3f;
		}
		target -= glm::inverse(jacobian) * (read(target) - aim);
	}

	for(glm::vec3& amount : out.curves)
		for(int32_t k = 0; k < 3; ++k)
		{
			if(amount[k] <= grey[k]) continue;
			float t = std::min((amount[k] - grey[k]) / (black[k] - grey[k]), 1.0f);
			amount[k] *= 1.0f + (target[k] / black[k] - 1.0f) * t * t * (3.0f - 2.0f * t);
		}
}

//A paper's options, its folder's paper.txt, one "key value" per line, any absent the default:
//  curve <file>          a one-layer paper's characteristic curve (silver, or Portra B&W's
//                        green), printed neutral; without it the folder is a colour stock
//  grade <file> <name>   one of a variable contrast paper's grades, its curve and its name,
//                        listed in order, the default the one whose file is curve's
//  sensitivity <file>    a one-layer paper's log10 sensitivity, which the negative exposes it
//                        through; without it RA5 Mono's Pan (mono_filters)
//  grey_scale <folder>   for a stock with dyes and sensitivities but no characteristic curves:
//                        another stock under data/paper whose neutral grey scale stands in
//  dmax_aim <r> <g> <b>  a Status A black to print, for a stock whose borrowed curves would
//                        print another (aim_dmax)
//  lad <density>         printed to a lab's aim, mid grey at this density rather than 18%
//  negative_gamma <g>    the negative it was made to print, 0.6 when absent
struct PaperOptions
{
	std::string curve, sensitivity, grey_scale;
	std::vector<std::string> grade_files, grade_names;
	glm::vec3 dmax_aim = glm::vec3(0.0f);
	float lad = 0.0f;
	float negative_gamma = 0.6f;
};

PaperOptions load_options(const std::filesystem::path& dir)
{
	PaperOptions options;
	std::ifstream file(dir / "paper.txt");
	std::string line;
	while(std::getline(file, line))
	{
		std::istringstream words(line);
		std::string key;
		words >> key;
		if(key == "curve") words >> options.curve;
		if(key == "grade")
		{
			std::string file, name;
			words >> file >> std::ws;
			std::getline(words, name);
			options.grade_files.push_back(file);
			options.grade_names.push_back(name);
		}
		if(key == "sensitivity") words >> options.sensitivity;
		if(key == "grey_scale") words >> options.grey_scale;
		if(key == "dmax_aim") words >> options.dmax_aim.x >> options.dmax_aim.y >> options.dmax_aim.z;
		if(key == "lad") words >> options.lad;
		if(key == "negative_gamma") words >> options.negative_gamma;
	}
	return options;
}

//A paper from its folder under data/paper, as its paper.txt says, at the named grade if it
//has one ("" its default). false if its data is missing.
bool load_paper(const std::filesystem::path& folder, const std::string& grade, Inverter& out)
{
	std::filesystem::path dir = paper_data_dir / folder;
	PaperOptions options = load_options(dir);
	out.negative_gamma = options.negative_gamma;

	if(!options.curve.empty())
	{
		std::string curve = options.curve;
		out.grades = options.grade_names;
		for(int32_t i = 0; i < (int32_t)out.grades.size(); ++i)
		{
			if(options.grade_files[i] == options.curve) out.default_grade = i;
			if(out.grades[i] == grade) curve = options.grade_files[i];
		}
		out.grade = out.default_grade;
		for(int32_t i = 0; i < (int32_t)out.grades.size(); ++i)
			if(options.grade_files[i] == curve) out.grade = i;
		Trace trace;
		if(!load_silver_trace(dir / curve, trace)) return false;
		out.dye_spectra = neutral_dyes();
		if(options.sensitivity.empty()) set_filter(out, mono_pan);
		else out.m_to_sense = status_m_to_layer(dir / options.sensitivity);
		fill_curves(trace, glm::vec3(0.0f), out);
		return true;
	}

	const char* needed[] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv",
		"log_sensitivity_r.csv", "log_sensitivity_g.csv", "log_sensitivity_b.csv"};
	for(const char* file : needed)
		if(load_csv(dir / file).size() < 2) return false;
	out.dye_spectra = load_dyes(dir);
	out.m_to_sense = status_m_to_paper(dir);

	Trace trace;
	if(!options.grey_scale.empty())
	{
		//no curves of its own: each layer takes the lender's neutral grey scale as one curve,
		//the visual density of its grey print at each log E from its mid grey, the same for
		//all three so none of the lender's per layer tints come along, in units of each layer's
		//share of a neutral grey through this stock's own dyes. The tone is the lender's, the
		//colour all this one's
		Inverter lender;
		if(!load_paper(options.grey_scale, "", lender)) return false;
		fill_neutral(out, [&](float log_e)
		{
			glm::vec3 print = render_dyes(lender.dye_spectra, sample_curves(lender.curves, glm::vec3(log_e)));
			return -log10f(glm::dot(rec2020_luma, print));
		});
	}
	else
	{
		if(!load_stock_trace(dir, out.dye_spectra, trace)) return false;
		fill_curves(trace, glm::vec3(0.0f), out);
	}
	if(options.dmax_aim.x > 0.0f) aim_dmax(out, options.dmax_aim);

	//printed to a lab's aim: the printer lights, each layer's exposure moved until grey prints
	//neutral at the aim. A layer mostly sets its own dye's colour, and the paper's slope near
	//grey is around 3, so each step takes a third of the error in log, a few dozen settle it.
	//The theatre's eye takes that grey as mid grey, so it's shown at 18% (view_print)
	if(options.lad > 0.0f)
	{
		if(trace.amount.empty()) return false;
		float aim = powf(10.0f, -options.lad);
		glm::vec3 offset(0.0f);
		for(int32_t i = 0; i < 60; ++i)
		{
			fill_curves(trace, offset, out);
			offset += glm::log(print_negative(out, glm::vec3(1.0f)) / aim) / logf(10.0f) / 3.0f;
		}
		fill_curves(trace, offset, out);
		out.view_gain = 0.18f / aim;
	}
	return true;
}

//RA5's analytic papers' tone: a channel's density at log E from mid grey's, a tanh from 0 at
//paper white to dmax, mid grey's 0.745 put on it by exposure with its slope held at gamma
//against the scene whatever the D-max (the curve's own slope over log E is gamma over the
//negative's). Its middle is dmax / 2, so grey sits below it, in the toe, as on a paper.
float scan_density(float dmax, float gamma, float negative_gamma, float log_e)
{
	const float grey = -log10f(0.18f);
	float grey_t = 2.0f * grey / dmax - 1.0f;
	float slope = 2.0f * (gamma / negative_gamma) / (dmax * (1.0f - grey_t * grey_t));
	return 0.5f * dmax * (1.0f + tanhf(slope * log_e + atanhf(grey_t)));
}
//the print's contrast against the scene at mid grey, log print over log scene, for every RA5
//paper. A round 2: Endura Premier's is 2.09, and a B&W negative scanned at 0.9 printed on
//Multigrade (a tanh fit to its grade 2, 1.371 against a 0.6 negative) comes to 2.06
const float scan_gamma = 2.0f;

//RA5 Subtractive, RA5's analytic dye paper, built from what a perfect paper would be rather
//than from real ones. It reads the negative cleanly, its layers each seeing one of the
//negative's dyes (an identity matrix, no crosstalk muting colour before a dye forms);
//saturation is an interimage effect, each layer's exposure pushed from the three's mean by
//saturation (rows still summing to 1, so neutrals can't move), as a negative's DIR couplers do
//(real papers have next to none), apart from the dyes, and the curves' toe and shoulder pull
//the layers back together, so chroma tapers toward white and black as a print's does; the dyes
//are crossover_dyes at ra5_crossover and ra5_slope; and it prints neutral at every density,
//each sample's dye amounts solved for a neutral of that density (solve_grey_dyes), not one grey
//balanced and the black fixed after. The tone is the tanh at scan_gamma to dmax, in visual
//density. Neutral within 0.01 a* b* from black to white. At saturation 0, the clean read, its
//chart is a little richer than Endura's (chroma 1.10 of it, hue rms 4.6 degrees from it).
//Cool shadows tints the solve's target toward cool_black from grey down.
struct RA5SubSettings
{
	float dmax = 2.6f;
	float saturation = 0.0f;
	bool cool_shadows = false;
};
//The dyes' crossovers, Y/M and M/C in nm, and their slope, a least squares fit (400 to
//700 nm, each dye to its peak, ra5_mc_bias held) to the mean of Endura Premier's and Crystal
//Archive Type II's dyes, a paper between the two. Printing the ColorChecker's spectra through
//Portra 400's sensitivities against the chart's own colours it lands between them on hue (rms
//8.7 degrees, Crystal Archive 7.7, Endura 9.5) and a little richer (chroma 1.17 of the scene's,
//1.05 and 1.11). Swept for hue alone the closest were 480 and 590 nm at slope 40 (6.1 degrees),
//which printed less like either paper. Fitted to Endura instead, through its matrix, each
//layer's tanh to its layer and the dyes to its print, it came within mean dE 3.1 of it at 490
//and 584 nm, slope 24: an analytic Endura, which Endura already is.
const glm::vec2 ra5_crossover(495.0f, 586.0f);
const float ra5_slope = 32.0f;
//Cool shadows' black, log Rec.2020 over its luma: the earlier RA5 Subtractive's black (its
//layers balanced for one halfway from neutral to Endura's, a* -0.7, b* -1.0 at 2.6; equal
//D-maxes had printed red-magenta). That tint grew from grey as about the square of the way to
//D-max (0.11 of it at 1.44, 0.46 at 2.05; t^2 gives 0.15 and 0.52), and so does this.
const glm::vec3 cool_black(-0.185f, 0.044f, 0.210f);
//Where yellow's short side and cyan's long side are cut, in nm: Endura Premier's yellow and
//cyan fall to half their peak there (390, its sheet 0.59 at 400, and 695)
const glm::vec2 ra5_cuts(390.0f, 695.0f);
//The M/C edge is this much steeper than the slope: less overlap between magenta and cyan,
//mostly redder reds (chroma 55 to 60 at slope 50), yellow, blue and greys untouched. Past
//2 green drifts toward yellow
const float ra5_mc_bias = 1.5f;

//RA5 Additive, the negative read the way a scanner does rather than a paper: each channel's
//density straight through its own curve (scan_density at scan_gamma) to a transmittance, which
//drives one additive primary. No dyes, no crosstalk, the channels as Status M reads them.
//Saturation spreads the channels' densities after the curves (render_primaries); its default 1
//is the look, the primaries (additive_xy) carrying the rest.
struct RA5AddSettings
{
	float dmax = 2.6f;
	float saturation = 1.0f;
};

//RA5 Mono, the same tanh on one channel, exposed through one of mono_filters, printed neutral,
//for colour and B&W rolls alike.
struct RA5MonoSettings
{
	float dmax = 2.6f;
};

//All of RA5's analytic papers' settings, the roll-off of the print films' view (view_print, only
//those printed to a lab's aim have one), the film/filter of the one-layer papers that take
//one (Inverter::filter) and each silver paper's grade, held to the hundredths, nm and slopes
//their profile names carry, so two different never share a name.
const float default_view_rolloff = 0.6f;
struct RA5Settings
{
	RA5SubSettings sub;
	RA5AddSettings add;
	RA5MonoSettings mono;
	float view_rolloff = default_view_rolloff;
	int32_t filter = mono_pan;
	//by paper folder, the grade's name, absent for the paper's default
	std::map<std::string, std::string> grades;
};

//A paper's grade in ra5, "" for its default or a paper without grades.
std::string paper_grade(const RA5Settings& ra5, const char* folder)
{
	auto found = folder ? ra5.grades.find(folder) : ra5.grades.end();
	return found == ra5.grades.end() ? std::string() : found->second;
}

bool operator==(const RA5SubSettings& a, const RA5SubSettings& b)
{
	return a.dmax == b.dmax && a.saturation == b.saturation && a.cool_shadows == b.cool_shadows;
}
bool operator==(const RA5AddSettings& a, const RA5AddSettings& b)
{
	return a.dmax == b.dmax && a.saturation == b.saturation;
}
bool operator==(const RA5MonoSettings& a, const RA5MonoSettings& b)
{
	return a.dmax == b.dmax;
}

//RA5 Subtractive's dyes, split like a speaker crossover on log wavelength: yellow a low pass,
//magenta the band, cyan a high pass, each edge a logistic at slope (steeper overlaps less,
//the crosstalk that desaturates). Between the cuts they sum to a flat density, so equal
//amounts are neutral there. Past them, as a real dye's band ends, yellow is cut below cuts.x
//and cyan above cuts.y at the same slope, so the far violet and deep red pass; the grey balance
//makes up the difference.
Dyes crossover_dyes(glm::vec2 crossover, float slope, glm::vec2 cuts)
{
	auto pass_above = [&](float edge, float nm, float steepness) { return 1.0f / (1.0f + powf(edge / nm, steepness)); };
	Dyes dyes;
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		float nm = (float)(spectral_lo + i * spectral_step);
		float low = pass_above(crossover.x, nm, slope);
		float high = pass_above(crossover.y, nm, slope * ra5_mc_bias);
		float yellow = (1.0f - low) * pass_above(cuts.x, nm, slope);
		float cyan = high * (1.0f - pass_above(cuts.y, nm, slope));
		dyes[i] = glm::vec3(cyan, low - high, yellow);
	}
	return dyes;
}

//RA5 Additive's primaries' chromaticities, CIE xy, fitted (Nelder-Mead) so it prints as close
//to RA5 Subtractive at its defaults as an additive print can: on the ColorChecker's spectra
//through Portra 400's sensitivities and a grid of colours 2 stops either side of grey, mean
//dE 9.1 (the primaries fitted to the earlier RA5 Subtractive, 10.2), and on the chart's
//colours hue rms 5.0 degrees from Subtractive's at chroma 1.01 of it. What's left is
//lightness: dye density darkens a saturated colour as additive light can't.
const glm::vec2 additive_xy[3] = {{0.6368f, 0.3442f}, {0.3098f, 0.5865f}, {0.1225f, 0.0393f}};

//The primaries as linear Rec.2020 colours, a column per channel, scaled to sum to paper white.
glm::mat3 additive_primaries()
{
	glm::mat3 colours;
	for(int32_t k = 0; k < 3; ++k)
	{
		glm::vec2 xy = additive_xy[k];
		colours[k] = xyz_to_rec2020 * glm::vec3(xy.x / xy.y, 1.0f, (1.0f - xy.x - xy.y) / xy.y);
	}
	glm::vec3 scale = glm::inverse(colours) * glm::vec3(1.0f);
	for(int32_t k = 0; k < 3; ++k) colours[k] *= scale[k];
	return colours;
}

//RA5 Subtractive at these settings.
void build_ra5_sub(const RA5SubSettings& settings, Inverter& out)
{
	//(1 + s) I - s J / 3: each row sums to 1
	glm::vec3 mean(settings.saturation / 3.0f);
	out.m_to_sense = (1.0f + settings.saturation) * glm::mat3(1.0f) - glm::mat3(mean, mean, mean);
	out.dye_spectra = crossover_dyes(ra5_crossover, ra5_slope, ra5_cuts);
	const float grey = -log10f(0.18f);
	//from paper white up, each solve starting from the last
	glm::vec3 amount(0.0f);
	for(int32_t i = 0; i < curve_size; ++i)
	{
		float density = scan_density(settings.dmax, scan_gamma, out.negative_gamma, curve_log_e(i));
		glm::vec3 tint(0.0f);
		if(settings.cool_shadows)
		{
			float t = glm::clamp((density - grey) / (settings.dmax - grey), 0.0f, 1.0f);
			tint = t * t * cool_black;
		}
		amount = solve_grey_dyes(out.dye_spectra, amount, powf(10.0f, -density) * glm::exp(tint));
		out.curves[i] = amount;
	}
}

//RA5 Additive at these settings.
void build_ra5_add(const RA5AddSettings& settings, Inverter& out)
{
	out.render = Render::additive;
	out.primaries = additive_primaries();
	out.saturation = settings.saturation;
	for(int32_t i = 0; i < curve_size; ++i)
		out.curves[i] = glm::vec3(scan_density(settings.dmax, scan_gamma, out.negative_gamma, curve_log_e(i)));
}

//RA5 Mono at these settings: its primaries the working space's own, summing to white, the
//channels all one.
void build_ra5_mono(const RA5MonoSettings& settings, Inverter& out)
{
	out.render = Render::additive;
	set_filter(out, mono_pan);
	for(int32_t i = 0; i < curve_size; ++i)
		out.curves[i] = glm::vec3(scan_density(settings.dmax, scan_gamma, out.negative_gamma, curve_log_e(i)));
}

//Where a paper comes from: its folder, or one of RA5's analytic ones from its settings.
enum class Source { folder, ra5_sub, ra5_add, ra5_mono };
//Which rolls the picker offers a paper on, only to keep the list short: every paper prints any
//negative, and Lightroom offers every profile on every DNG.
enum class Rolls { colour, both };

//What a paper is, which the picker groups by: colour paper, cinema print film, a scan (RA5
//Additive) and B&W, RA5's own with the stocks they stand for.
enum class Kind { paper, print_film, scan, bw };

//The papers offered, in UI order, grouped by kind, named with their maker as the profiles are. Folders under
//data/paper_archive say why they aren't here in their info.txt; moving one into data/paper
//and adding it here brings it back. 2383 and 2393 are cinema print films, viewed under D65
//like the paper and only offered printed to a lab's aim (lad in their paper.txt): anchored
//like paper they look flat, their contrast in shadows a monitor can't show.
struct Paper
{
	const char* name;
	Kind kind;
	Source source;
	const char* folder = nullptr;
	Rolls rolls = Rolls::colour;
};

const Paper papers[] = {
	{"RA5 Subtractive", Kind::paper, Source::ra5_sub},
	{"Kodak Endura Premier", Kind::paper, Source::folder, "kodak_endura_premier"},
	{"Fujifilm Crystal Archive", Kind::paper, Source::folder, "fujifilm_crystal_archive_typeii"},
	{"Kodak 2383 (LAD)", Kind::print_film, Source::folder, "kodak_2383"},
	{"Kodak 2393 (LAD)", Kind::print_film, Source::folder, "kodak_2393"},
	{"RA5 Additive", Kind::scan, Source::ra5_add},
	{"RA5 Mono", Kind::bw, Source::ra5_mono, nullptr, Rolls::both},
	{"Ilford Multigrade IV RC", Kind::bw, Source::folder, "ilford_multigrade_iv_rc", Rolls::both},
	{"Kodak Polycontrast IV RC", Kind::bw, Source::folder, "kodak_polycontrast_iv_rc", Rolls::both},
};
const int32_t paper_count = sizeof(papers) / sizeof(papers[0]);

bool offered(const Paper& paper, bool bw)
{
	return paper.rolls == Rolls::both || !bw;
}

//The first paper for a B&W roll or a colour one.
int32_t first_paper(bool bw)
{
	for(int32_t i = 0; i < paper_count; ++i)
		if(offered(papers[i], bw)) return i;
	return 0;
}

//A paper's Inverter, RA5's at ra5. false if its data is missing.
bool build_paper(const Paper& paper, const RA5Settings& ra5, Inverter& out)
{
	out = Inverter();
	switch(paper.source)
	{
		case Source::folder: if(!load_paper(paper.folder, paper_grade(ra5, paper.folder), out)) return false; break;
		case Source::ra5_sub: build_ra5_sub(ra5.sub, out); break;
		case Source::ra5_add: build_ra5_add(ra5.add, out); break;
		case Source::ra5_mono: build_ra5_mono(ra5.mono, out); break;
	}
	if(out.view_gain != 1.0f) out.view_rolloff = ra5.view_rolloff;
	if(out.filter >= 0) set_filter(out, ra5.filter);
	return true;
}

//Whether a paper's settings differ between a and b, so it needs rebuilding.
bool settings_changed(const Paper& paper, const RA5Settings& a, const RA5Settings& b)
{
	switch(paper.source)
	{
		case Source::ra5_sub: return !(a.sub == b.sub);
		case Source::ra5_add: return !(a.add == b.add);
		case Source::ra5_mono: return !(a.mono == b.mono);
		default: return paper_grade(a, paper.folder) != paper_grade(b, paper.folder);
	}
}

//Bakes a paper into a 3D lookup of print_stops over lut_lo to lut_hi on each axis, red
//fastest.
std::vector<glm::vec3> bake_lut(const Inverter& inverter)
{
	std::vector<glm::vec3> out(lut_size * lut_size * lut_size);
	//every texel stands alone, so the blue slabs are shared between threads, the live rebakes
	//being on the sliders' drag
	int32_t threads = std::max(1, std::min((int32_t)std::thread::hardware_concurrency(), lut_size));
	std::vector<std::thread> workers;
	for(int32_t t = 0; t < threads; ++t)
		workers.emplace_back([&, t]
		{
			for(int32_t b = t; b < lut_size; b += threads)
				for(int32_t g = 0; g < lut_size; ++g)
					for(int32_t r = 0; r < lut_size; ++r)
					{
						glm::vec3 stops = lut_lo + (lut_hi - lut_lo) * glm::vec3(r, g, b) / (float)(lut_size - 1);
						out[(b * lut_size + g) * lut_size + r] = print_stops(inverter, stops);
					}
		});
	for(std::thread& worker : workers) worker.join();
	return out;
}

//The baked lookup on the GPU, linear filtered and clamped so past the range it holds the
//print's ends.
uint32_t upload_lut(const std::vector<glm::vec3>& lut)
{
	uint32_t id;
	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_3D, id);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB32F, lut_size, lut_size, lut_size, 0, GL_RGB, GL_FLOAT, lut.data());
	return id;
}
