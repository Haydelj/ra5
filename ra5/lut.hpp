#pragma once
#include "stdafx.hpp"

//The paper as the display draws it, baked from its datasheet: each layer's characteristic
//curve takes the positive to a dye amount, and the dyes take those amounts to the colour
//the print shows under D65. The curves are Status A readings, not colour, so they only
//decide how much of each dye goes down.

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

//XYZ (D65) to linear Rec.709, what the display shader encodes
const glm::mat3 xyz_to_rec709 = glm::transpose(glm::mat3(
	3.2404542f, -1.5371385f, -0.4985314f,
	-0.9692660f, 1.8760108f, 0.0415560f,
	0.0556434f, -0.2040259f, 1.0572252f
));

//The lookup's input on each axis, the positive in stops from mid grey, and its size. The
//print is flat well inside the range. Kept in sync with display.fs through lut_range.
const int32_t lut_size = 65; //a quarter stop and a bit per node
const float lut_lo = -10.0f;
const float lut_hi = 10.0f;

//The negative's contrast, which invert() undoes so the positive comes out at gamma 1 and the
//lookup redoes, so both read it (the shader through a uniform). Grey is the roll's own (see
//measure_grey), so no density is assumed for it. B&W is taken as the same: standard
//development aims at about 0.6 for both, and the print reads the negative's own density
//whatever it is, so only the positive's scale (the DNG, the sliders' stops) depends on it.
const float film_gamma = 0.6f;

//The enlarger's lamp, tungsten, CIE illuminant A as Planck at 2856 K. Only its shape
//matters, the densities below are ratios against the bare lamp.
float illuminant_a(float nm)
{
	const float c2 = 1.4388e-2f; //m K
	float m = nm * 1e-9f;
	return 1.0f / (powf(m, 5.0f) * (expf(c2 / (m * 2856.0f)) - 1.0f));
}

//The papers offered, in UI order, each a folder under data/paper, named with their maker as
//the profiles are. 2383 is cinema print film, viewed here under D65 like the paper, and only
//offered printed to a lab's aim: anchored like paper it looks flat (CLAUDE.md).
//lad, when set, is the density mid grey prints at, as a lab prints to its aim rather than a
//paper's 18%. A cinema lab prints 2383 so the LAD patch reads about 1.0 (Status A 1.09 / 1.06 /
//1.03), half a stop darker than paper, for a dark theatre: it puts grey on the stock's steep
//part. The theatre's eye then takes that grey as mid grey, so it's shown at 18%, the print's
//brighter tones going over paper white into a shoulder, see view_print.
//silver, when set, is a silver gelatin B&W paper's characteristic curve in its folder: one
//neutral image, no dyes (load_silver), at grade 2: Ilford's filter 2, Kodak's white light,
//which its ISO range puts at grade 2.
struct Paper
{
	const char* name;
	const char* folder;
	float lad = 0.0f;
	const char* silver = nullptr;
};

const Paper papers[] = {
	{"Kodak Endura Premier", "kodak_endura_premier"},
	{"Kodak 2383 (LAD)", "kodak_2383", 1.0f},
	{"Ilford Multigrade IV RC", "ilford_multigrade_iv_rc", 0.0f, "density_curve_2.csv"},
	{"Kodak Polymax II RC", "kodak_polymax_ii_rc", 0.0f, "density_curve_white.csv"},
};
const int32_t paper_count = sizeof(papers) / sizeof(papers[0]);

//Silver papers print B&W rolls, the dye papers colour ones. The first of either kind.
int32_t first_paper(bool silver)
{
	for(int32_t i = 0; i < paper_count; ++i)
		if((papers[i].silver != nullptr) == silver) return i;
	return 0;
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
using Dyes = std::vector<glm::vec3>;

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

Dyes load_dyes(const std::filesystem::path& dir)
{
	const char* files[3] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv"};
	Dyes dyes(spectral_count);
	for(int32_t j = 0; j < 3; ++j)
	{
		std::vector<float> density = load_dye_spectrum(dir / files[j]);
		for(int32_t i = 0; i < spectral_count; ++i) dyes[i][j] = density[i];
	}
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

//The colour a print with these dye amounts shows under D65, linear Rec.709. Bare paper is
//D65 itself and so exactly white: taking D-min off the curves has the eye adapted to the
//paper.
glm::vec3 render_dyes(const Dyes& dyes, glm::vec3 amount)
{
	glm::vec3 xyz(0.0f), white(0.0f);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		//the dyes stack in the emulsion, so their densities add and their transmittances multiply
		float transmittance = powf(10.0f, -glm::dot(amount, dyes[i]));
		xyz += d65_spd[i] * transmittance * cie_1931_xyz[i];
		white += d65_spd[i] * cie_1931_xyz[i];
	}
	return (xyz_to_rec709 * xyz) / (xyz_to_rec709 * white);
}

//The dye amounts that print a neutral mid grey, the printer's filtration. Equal densities
//aren't neutral to the eye, so this is solved for. Newton in log, where the render is close
//to linear in the amounts.
glm::vec3 solve_grey_dyes(const Dyes& dyes, glm::vec3 guess)
{
	const glm::vec3 target(logf(0.18f));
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

//The negative's Status M densities to the log exposures the paper's layers get through it.
//Status M and the paper are both sensors on the negative's dyes, the paper's under the
//enlarger's tungsten, but they see the dyes' side absorptions differently. Densities add,
//so this is a 3x3: the paper's reading of each dye against Status M's, P S^-1. Rows are
//scaled to sum to 1 so a grey the inverter balanced stays grey at every density, only the
//separation changes.
glm::mat3 status_m_to_paper(const std::filesystem::path& negative_dir, const std::filesystem::path& status_m_dir,
	const std::filesystem::path& paper_dir)
{
	const char* status_m_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};
	const char* sensitivity_files[3] = {"log_sensitivity_r.csv", "log_sensitivity_g.csv", "log_sensitivity_b.csv"};

	std::vector<float> status_m[3], paper[3];
	for(int32_t k = 0; k < 3; ++k)
	{
		//Status M's spectral products already include their light
		status_m[k] = load_spectrum(status_m_dir / status_m_files[k], 0.0f);
		//log10 sensitivity, blind outside the trace
		paper[k] = load_spectrum(paper_dir / sensitivity_files[k], -30.0f);
		for(int32_t i = 0; i < spectral_count; ++i)
			paper[k][i] = powf(10.0f, paper[k][i]) * illuminant_a((float)(spectral_lo + i * spectral_step));
	}

	Dyes negative = load_dyes(negative_dir);
	glm::mat3 m = dye_densities(paper, negative) * glm::inverse(dye_densities(status_m, negative));

	glm::mat3 rows = glm::transpose(m);
	for(int32_t k = 0; k < 3; ++k) rows[k] /= rows[k].x + rows[k].y + rows[k].z;
	return glm::transpose(rows);
}

//The data the stocks are read through.
const char* negative_dyes_dir = "./data/film/negative/generic_a";
const char* status_a_dir = "./data/densitometer/status_A";
const char* status_m_dir = "./data/densitometer/status_M";

//A paper as the bake needs it, a stock off its datasheet.
struct PaperModel
{
	Dyes dyes;
	glm::mat3 to_paper; //status_m_to_paper, the negative's densities to the layers' log E
	float log_e_lo = 0.0f; //the curves' log E range, sampled evenly
	float log_e_hi = 0.0f;
	std::vector<glm::vec3> amount; //each layer's dye amount over that range
	glm::vec3 log_e_grey; //each layer's log E for its share of a neutral mid grey
	float view_gain = 1.0f; //how much brighter the print is shown, its aim grey to 18%
	bool silver = false; //amount is the silver's density, the same in all three, no dyes
};

//The print as the eye adapted to it sees it: scaled by gain, then above a knee rolled off
//toward white, so a print shown brighter than paper keeps its highlights instead of clipping.
//Slope 1 through the knee, nothing passes 1.
glm::vec3 view_print(glm::vec3 print, float gain)
{
	if(gain == 1.0f) return print;
	const float knee = 0.6f;
	glm::vec3 out = print * gain;
	for(int32_t k = 0; k < 3; ++k)
		if(out[k] > knee) out[k] = knee + (1.0f - knee) * (1.0f - expf(-(out[k] - knee) / (1.0f - knee)));
	return out;
}

//Each layer's dye amount at log E, between the curves' samples.
glm::vec3 sample_amount(const PaperModel& paper, glm::vec3 log_e)
{
	int32_t size = (int32_t)paper.amount.size();
	glm::vec3 out;
	for(int32_t k = 0; k < 3; ++k)
	{
		float x = glm::clamp((log_e[k] - paper.log_e_lo) / (paper.log_e_hi - paper.log_e_lo), 0.0f, 1.0f) * (float)(size - 1);
		int32_t i = std::min((int32_t)x, size - 2);
		out[k] = glm::mix(paper.amount[i][k], paper.amount[i + 1][k], x - (float)i);
	}
	return out;
}

//How many samples the curves get over their log E range, finer than the datasheet traces.
const int32_t curve_size = 1024;

//A stock off its datasheet: <paper_dir>'s density_curve_{r,g,b}, read through Status A,
//dye_density_{c,m,y} and log_sensitivity_{r,g,b}. false if any is missing.
bool load_stock(const std::filesystem::path& paper_dir, PaperModel& out)
{
	const char* curve_files[3] = {"density_curve_r.csv", "density_curve_g.csv", "density_curve_b.csv"};
	const char* status_a_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};
	const char* needed[] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv",
		"log_sensitivity_r.csv", "log_sensitivity_g.csv", "log_sensitivity_b.csv"};
	for(const char* file : needed)
		if(load_csv(paper_dir / file).size() < 2) return false;

	std::vector<glm::vec2> curve[3];
	std::vector<float> status_a[3];
	for(int32_t k = 0; k < 3; ++k)
	{
		curve[k] = load_csv(paper_dir / curve_files[k]);
		if(curve[k].size() < 2) return false;
		status_a[k] = load_spectrum(std::filesystem::path(status_a_dir) / status_a_files[k], 0.0f);
	}
	out.dyes = load_dyes(paper_dir);
	out.to_paper = status_m_to_paper(negative_dyes_dir, status_m_dir, paper_dir);

	//The datasheet is Status A readings of a grey scale, all three layers at the same log E
	//and each reading mixing all three dyes through the others' side absorptions. Unmixed at
	//each log E they become each layer's own dye amount for its own exposure, which is what
	//lets the layers be driven separately. D-min comes off first, so paper white is white.
	glm::mat3 status_a_to_dye = glm::inverse(dye_densities(status_a, out.dyes));
	out.log_e_lo = std::min({curve[0].front().x, curve[1].front().x, curve[2].front().x});
	out.log_e_hi = std::max({curve[0].back().x, curve[1].back().x, curve[2].back().x});
	out.amount.resize(curve_size);
	for(int32_t i = 0; i < curve_size; ++i)
	{
		float log_e = out.log_e_lo + (out.log_e_hi - out.log_e_lo) * (float)i / (float)(curve_size - 1);
		glm::vec3 density;
		for(int32_t k = 0; k < 3; ++k)
			density[k] = interpolate(curve[k], log_e) - curve[k].front().y;

		//datasheet traces wobble in the toe, and can dip under D-min. A layer's dye only
		//ever grows with its exposure
		out.amount[i] = glm::max(status_a_to_dye * density, 0.0f);
		if(i > 0) out.amount[i] = glm::max(out.amount[i], out.amount[i - 1]);
	}

	//each layer anchored at the exposure that puts down its share of a neutral mid grey, the
	//printer's filtration, so a grey card prints grey
	glm::vec3 grey = solve_grey_dyes(out.dyes, status_a_to_dye * glm::vec3(-log10f(0.18f)));
	for(int32_t k = 0; k < 3; ++k)
	{
		if(grey[k] <= 0.0f || grey[k] >= out.amount.back()[k]) return false;
		int32_t i = 1;
		while(out.amount[i][k] < grey[k]) ++i;
		float t = (grey[k] - out.amount[i - 1][k]) / (out.amount[i][k] - out.amount[i - 1][k]);
		out.log_e_grey[k] = out.log_e_lo + (out.log_e_hi - out.log_e_lo) * ((float)(i - 1) + t) / (float)(curve_size - 1);
	}
	return true;
}

//A silver B&W paper off its datasheet: one characteristic curve, reflection density over log
//lux-s, D-min off so paper white is white. The silver is taken as neutral, its warm or cool
//tone isn't in the data. Anchored where it prints 18%. false if missing or it can't reach grey.
bool load_silver(const std::filesystem::path& curve_path, PaperModel& out)
{
	std::vector<glm::vec2> curve = load_csv(curve_path);
	if(curve.size() < 2) return false;
	out.silver = true;
	out.log_e_lo = curve.front().x;
	out.log_e_hi = curve.back().x;
	out.amount.resize(curve_size);
	for(int32_t i = 0; i < curve_size; ++i)
	{
		float log_e = out.log_e_lo + (out.log_e_hi - out.log_e_lo) * (float)i / (float)(curve_size - 1);
		//traced by hand or off a PDF, it can wobble; density only grows with exposure
		float density = std::max(interpolate(curve, log_e) - curve.front().y, 0.0f);
		if(i > 0) density = std::max(density, out.amount[i - 1].x);
		out.amount[i] = glm::vec3(density);
	}

	float grey = -log10f(0.18f);
	if(out.amount.back().x <= grey) return false;
	int32_t i = 1;
	while(out.amount[i].x < grey) ++i;
	float t = (grey - out.amount[i - 1].x) / (out.amount[i].x - out.amount[i - 1].x);
	out.log_e_grey = glm::vec3(out.log_e_lo + (out.log_e_hi - out.log_e_lo) * ((float)(i - 1) + t) / (float)(curve_size - 1));
	return true;
}

//The print of a positive, in stops from mid grey per channel, linear Rec.709. The chain:
//  positive -> the negative's Status M densities relative to grey, undoing invert()
//  -> the log exposures the paper's layers get, through the paper's own sensitivities
//  -> each layer's dye amount, through its characteristic curve
//  -> the colour those dyes show under D65.
glm::vec3 print_stops(const PaperModel& paper, glm::vec3 stops)
{
	//a denser negative passes less light, so the paper's exposure falls as the negative's
	//density rises
	if(paper.silver)
	{
		//one emulsion exposed by the light through all three of the negative's channels,
		//summed. It weighs them as the eye would, Rec.709's luma: a B&W negative is the same in
		//all three, so for one the weights don't matter, and the paper's own sensitivity is
		//blue-green only, which would print a colour negative's reds black. Grey passes 1 in
		//each so it lands on the paper's grey. The print is the silver's reflectance
		const glm::vec3 luma(0.2126f, 0.7152f, 0.0722f);
		glm::vec3 transmission = glm::pow(glm::vec3(10.0f), -film_gamma * stops * log10f(2.0f));
		glm::vec3 log_e = paper.log_e_grey + glm::vec3(log10f(glm::dot(luma, transmission)));
		return glm::vec3(powf(10.0f, -sample_amount(paper, log_e).x));
	}
	//the negative's grey sits at 0.63 above D-min, which cancels; the round trip is kept
	//because without it the floats move by an ulp, the profiles' contents change and
	//Lightroom shows every one twice
	const float grey_density = 0.63f;
	glm::vec3 negative = grey_density + film_gamma * stops * log10f(2.0f);
	glm::vec3 log_e = paper.log_e_grey - paper.to_paper * (negative - grey_density);
	return view_print(render_dyes(paper.dyes, sample_amount(paper, log_e)), paper.view_gain);
}

//A paper by its entry in papers. false if its data is missing.
bool load_paper(const Paper& paper, PaperModel& out)
{
	std::filesystem::path dir = std::filesystem::path("./data/paper") / paper.folder;
	if(paper.silver) return load_silver(dir / paper.silver, out);
	if(!load_stock(dir, out)) return false;

	//the printer lights: each layer's exposure moved until grey prints neutral at the aim. A
	//layer mostly sets its own dye's colour, and the paper's slope near grey is around 3, so
	//each step takes a third of the error in log, a few dozen settle it
	if(paper.lad > 0.0f)
	{
		float aim = powf(10.0f, -paper.lad);
		for(int32_t i = 0; i < 60; ++i)
			out.log_e_grey += glm::log(print_stops(out, glm::vec3(0.0f)) / aim) / logf(10.0f) / 3.0f;
		out.view_gain = 0.18f / aim;
	}
	return true;
}

//Bakes a paper into a 3D lookup of print_stops over lut_lo to lut_hi on each axis, red
//fastest.
std::vector<glm::vec3> bake_paper(const PaperModel& paper)
{
	std::vector<glm::vec3> out(lut_size * lut_size * lut_size);
	for(int32_t b = 0; b < lut_size; ++b)
		for(int32_t g = 0; g < lut_size; ++g)
			for(int32_t r = 0; r < lut_size; ++r)
			{
				glm::vec3 stops = lut_lo + (lut_hi - lut_lo) * glm::vec3(r, g, b) / (float)(lut_size - 1);
				out[(b * lut_size + g) * lut_size + r] = print_stops(paper, stops);
			}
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
