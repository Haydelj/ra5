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
//A paper with no folder is one of RA5's analytic ones: RA5 Scan (ScanSettings) or, with
//ra5_paper set, RA5 Paper (RA5Settings).
//silver, when set, is a silver gelatin B&W paper's characteristic curve in its folder: one
//neutral image, no dyes (load_silver), at grade 2: Ilford's filter 2, the Kodak variable
//contrast papers' white light, which their ISO range puts at grade 2. Portra B&W, a
//chromogenic RA-4 paper, is read the same way through its Status A green curve, its dye image
//taken as neutral. It's panchromatic, made for printing colour negatives in B&W, so it's
//offered on colour rolls. Polymax II RC's and Panalure Select RC's data (their folders) load
//the same way but aren't offered: Polymax prints like Polycontrast, a little worse, and
//Panalure didn't print as nicely.
//bw papers print B&W rolls, the others colour ones.
//sensitivity, for a one-layer paper, is its log10 sensitivity's file in its folder, which it's
//exposed through (status_m_to_layer) rather than by the negative's luma: Portra B&W's,
//panchromatic. Without a folder it's under data/paper, and the paper is RA5 Pan: RA5 B&W
//at RA5 Paper's contrast (scan_gamma; a fit to Portra B&W's grey scale, 1.65, printed
//softer than wanted), exposed through Portra B&W's sensitivity, for colour rolls. The variable contrast papers' are blue-green only, and would print a colour
//negative's reds black, so they keep luma.
//grey_scale, set for a stock with dyes and sensitivities but no characteristic curves in its
//datasheet, is the folder of a stock whose neutral grey scale stands in for them
//(load_borrowed_stock).
//dyes, set for a stock with characteristic curves but no dyes or sensitivities in its
//datasheet, is the folder of a stock of the same family to take them from.
//Portra Endura and Supra Endura load (Supra with dyes "kodak_endura_premier") but aren't
//offered. Ultra Endura's and Crystal Archive Type CA's data (their folders) aren't either: Ultra's
//own cyan (631 nm, falling off past 660) printed its greys red-magenta, and with Premier's
//dyes it printed as Premier; Type CA's broader dyes printed it flat. Type CA would take
//grey_scale "kodak_endura_premier" and dmax_aim (2.00, 2.00, 1.95).
//dmax_aim, when set, is a Status A R, G, B black to print, for a stock whose borrowed curves
//would print another (aim_dmax). Crystal Archive's is its datasheet's printer calibration aim,
//2.12/2.18/2.05, its balance kept but scaled to Endura Premier's depth (2.57/2.42/2.37 as
//modelled, mean 2.45): the calibration aim printed it washed out beside Endura.
struct Paper
{
	const char* name;
	const char* folder;
	float lad = 0.0f;
	const char* silver = nullptr;
	bool bw = false;
	const char* grey_scale = nullptr;
	const char* dyes = nullptr;
	bool ra5_paper = false;
	glm::vec3 dmax_aim = glm::vec3(0.0f);
	const char* sensitivity = nullptr;
};

const Paper papers[] = {
	{"RA5 Paper", nullptr, 0.0f, nullptr, false, nullptr, nullptr, true},
	{"RA5 Scan", nullptr},
	{"RA5 Pan", nullptr, 0.0f, nullptr, false, nullptr, nullptr, false, glm::vec3(0.0f),
		"kodak_portra_bw/log_sensitivity.csv"},
	{"RA5 B&W", nullptr, 0.0f, nullptr, true},
	{"Kodak Endura Premier", "kodak_endura_premier"},
	{"Fujifilm Crystal Archive Type II", "fujifilm_crystal_archive_typeii", 0.0f, nullptr, false,
		"kodak_endura_premier", nullptr, false, glm::vec3(2.46f, 2.53f, 2.38f)},
	{"Kodak 2383 (LAD)", "kodak_2383", 1.0f},
	{"Kodak 2393 (LAD)", "kodak_2393", 1.0f},
	{"Kodak Portra B&W", "kodak_portra_bw", 0.0f, "density_curve_g.csv", false, nullptr, nullptr, false,
		glm::vec3(0.0f), "log_sensitivity.csv"},
	{"Ilford Multigrade IV RC", "ilford_multigrade_iv_rc", 0.0f, "density_curve_2.csv", true},
	{"Kodak Polycontrast IV RC", "kodak_polycontrast_iv_rc", 0.0f, "density_curve_white.csv", true},
};
const int32_t paper_count = sizeof(papers) / sizeof(papers[0]);

//The first paper for a B&W roll or a colour one.
int32_t first_paper(bool bw)
{
	for(int32_t i = 0; i < paper_count; ++i)
		if(papers[i].bw == bw) return i;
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
//The layers' log10 sensitivities are the files in sensitivity, one per row.
glm::mat3 status_m_to_layers(const std::filesystem::path& negative_dir, const std::filesystem::path& status_m_dir,
	const std::filesystem::path sensitivity[3])
{
	const char* status_m_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};

	std::vector<float> status_m[3], paper[3];
	for(int32_t k = 0; k < 3; ++k)
	{
		//Status M's spectral products already include their light
		status_m[k] = load_spectrum(status_m_dir / status_m_files[k], 0.0f);
		//log10 sensitivity, its flanks carried on past the trace
		paper[k] = load_log_sensitivity(sensitivity[k]);
		for(int32_t i = 0; i < spectral_count; ++i)
			paper[k][i] = powf(10.0f, paper[k][i]) * illuminant_a((float)(spectral_lo + i * spectral_step));
	}

	Dyes negative = load_dyes(negative_dir);
	glm::mat3 m = dye_densities(paper, negative) * glm::inverse(dye_densities(status_m, negative));

	glm::mat3 rows = glm::transpose(m);
	for(int32_t k = 0; k < 3; ++k) rows[k] /= rows[k].x + rows[k].y + rows[k].z;
	return glm::transpose(rows);
}

//A colour paper's, its layers' sensitivities log_sensitivity_{r,g,b} in paper_dir.
glm::mat3 status_m_to_paper(const std::filesystem::path& negative_dir, const std::filesystem::path& status_m_dir,
	const std::filesystem::path& paper_dir)
{
	const std::filesystem::path sensitivity[3] = {paper_dir / "log_sensitivity_r.csv",
		paper_dir / "log_sensitivity_g.csv", paper_dir / "log_sensitivity_b.csv"};
	return status_m_to_layers(negative_dir, status_m_dir, sensitivity);
}

//A one-layer paper's log E per unit of each of the negative's Status M densities, from its log10
//sensitivity at sensitivity_path: one row of status_m_to_layers, summing to 1.
glm::vec3 status_m_to_layer(const std::filesystem::path& negative_dir, const std::filesystem::path& status_m_dir,
	const std::filesystem::path& sensitivity_path)
{
	const std::filesystem::path sensitivity[3] = {sensitivity_path, sensitivity_path, sensitivity_path};
	glm::mat3 m = status_m_to_layers(negative_dir, status_m_dir, sensitivity);
	return glm::vec3(m[0][0], m[1][0], m[2][0]);
}

//RA5 Scan, the negative read the way a scanner does rather than a paper: each channel's
//density straight through its own curve to a transmittance, which drives one additive primary.
//No dyes, no crosstalk, the channels as Status M reads them. Each curve is a tanh in density
//from 0 at paper white to dmax, mid grey's 0.745 put on it by exposure with its slope held at
//scan_gamma whatever the D-max. Its middle is dmax / 2, so grey sits below it, in the toe, as on
//a paper. Saturation, after the curves, spreads the channels' densities from the neutral of the
//same luminance through the primaries, so it holds lightness as a digital edit would
//(spread_density); its default 1 is the look, scan_primaries carrying the rest. RA5 B&W is the
//same curve on one channel, the negative's three summed as the silver papers sum them, printed
//neutral; saturation unused.
struct ScanSettings
{
	float dmax = 2.6f;
	float saturation = 1.0f;
};
//the print's contrast against the scene at mid grey, log print over log scene, Endura
//Premier's; the curve's own slope over the paper's log E is this over film_gamma
const float scan_gamma = 2.09f;
//RA5 B&W's, the tanh least squares fitted to Multigrade IV RC's grade 2 grey scale as
//load_silver reads it (rms 0.054 density, at D-max 2.25). Multigrade's own slope right at grey
//is steeper, 2.14, but it runs nearly straight into hard ends, which a tanh can only meet
//halfway: matched at grey alone it prints far softer everywhere else. Kept at the default
//D-max 2.6 it still holds Multigrade's midtones, a stop either side of grey
const float scan_bw_gamma = 1.371f;

bool operator==(const ScanSettings& a, const ScanSettings& b)
{
	return a.dmax == b.dmax && a.saturation == b.saturation;
}

//A channel's density at log E from mid grey's, gamma its contrast at grey, see ScanSettings.
//RA5 Paper's layers take the same curve.
float scan_density(float dmax, float gamma, float log_e)
{
	const float grey = -log10f(0.18f);
	float grey_t = 2.0f * grey / dmax - 1.0f;
	float slope = 2.0f * (gamma / film_gamma) / (dmax * (1.0f - grey_t * grey_t));
	return 0.5f * dmax * (1.0f + tanhf(slope * log_e + atanhf(grey_t)));
}

//RA5 Scan's saturation, after its curves: each channel's density spread from a neutral density
//(1 as printed, 0 that grey), so neutrals never move, held between paper white and dmax.
glm::vec3 spread_density(glm::vec3 density, float neutral, float saturation, float dmax)
{
	return glm::clamp(neutral + saturation * (density - neutral), 0.0f, dmax);
}

//RA5 Paper, RA5's analytic dye paper, its controls. Every layer's curve is RA5 Scan's tanh
//(scan_density at scan_gamma, Endura Premier's grey scale slope) to the one dmax, in units of
//the layer's share of the neutral grey, so equal densities are neutral. The dyes are
//crossover_dyes at crossover and slope, which is its saturation too: no slider, the crosstalk
//between the dyes sets it as on a real paper. The defaults were swept printing the
//ColorChecker's spectra through Portra 400's sensitivities against the chart's own colours:
//crossovers 480 and 590 nm, the closest hues (rms 6.1 degrees against Endura Premier's 9.5;
//Crystal Archive Type II's dyes, each over its peak, cross at 584), and slope 40, as close as
//any but less saturated than 50 (chroma 1.22 of the scene's, 50 1.26, Endura 1.11). Below 30
//the hues go and it prints like Endura: a least squares fit to Endura Premier's dyes put them at
//494 and 585 with slopes 30 and 40.
struct RA5Settings
{
	float dmax = 2.6f; //RA5 Scan's
	glm::vec2 crossover = glm::vec2(480.0f, 590.0f); //Y/M, M/C in nm
	float slope = 40.0f;
};
//Where yellow's short side and cyan's long side are cut, in nm: Endura Premier's yellow and
//cyan fall to half their peak there (390, its sheet 0.59 at 400, and 695)
const glm::vec2 ra5_cuts(390.0f, 695.0f);
//The M/C edge is this much steeper than the slope: less overlap between magenta and cyan,
//mostly redder reds (chroma 55 to 60 at slope 50), yellow, blue and greys untouched. Past
//2 green drifts toward yellow
const float ra5_mc_bias = 1.5f;

bool operator==(const RA5Settings& a, const RA5Settings& b)
{
	return a.dmax == b.dmax && a.crossover == b.crossover && a.slope == b.slope;
}

//RA5 Paper's layer densities at a paper log E, relative to mid grey's.
glm::vec3 ra5_density(const RA5Settings& settings, float log_e)
{
	return glm::vec3(scan_density(settings.dmax, scan_gamma, log_e));
}

//RA5 Paper's dyes, split like a speaker crossover on log wavelength: yellow a low pass,
//magenta the band, cyan a high pass, each edge a logistic at slope (steeper overlaps less,
//the crosstalk that desaturates). Between the cuts they sum to a flat density, so equal
//amounts are neutral there. Past them, as a real dye's band ends, yellow is cut below cuts.x
//and cyan above cuts.y at the same slope, so the far violet and deep red pass; the grey balance
//makes up the difference.
Dyes crossover_dyes(glm::vec2 crossover, float slope, glm::vec2 cuts)
{
	auto pass_above = [&](float edge, float nm, float steepness) { return 1.0f / (1.0f + powf(edge / nm, steepness)); };
	Dyes dyes(spectral_count);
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
	//a one-layer paper's log E per unit of each Status M density (status_m_to_layer), or zero
	//to be exposed by the negative's luma
	glm::vec3 layer_weights = glm::vec3(0.0f);
	bool scan = false; //RA5 Scan: scan_curve and primaries below, no dyes or curves above
	bool scan_bw = false; //RA5 B&W and RA5 Pan, one channel printed neutral, no primaries
	float bw_gamma = scan_bw_gamma; //its curve's, RA5 Pan's scan_gamma
	ScanSettings scan_curve;
	glm::mat3 primaries; //linear Rec.709, a column per channel, summing to paper white
	bool ra5_paper = false; //RA5 Paper, a dye paper like the stocks, made at ra5
	RA5Settings ra5;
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
const int32_t curve_size = 2048;
//How far either side of mid grey every paper's curves are sampled, in log E, the same for all:
//past anything a print reaches (the LUT's 10 stops are 1.8 through the negative).
const float curve_reach = 3.0f;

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

//Where layer k's sampled amount first reaches amount, in log E. Its amounts only grow.
float find_log_e(const PaperModel& paper, int32_t k, float amount)
{
	int32_t i = 1;
	while(paper.amount[i][k] < amount) ++i;
	float t = (amount - paper.amount[i - 1][k]) / (paper.amount[i][k] - paper.amount[i - 1][k]);
	return paper.log_e_lo + (paper.log_e_hi - paper.log_e_lo) * ((float)(i - 1) + t) / (float)(curve_size - 1);
}

//A stock off its datasheet: <paper_dir>'s density_curve_{r,g,b}, read through Status A,
//dye_density_{c,m,y} and log_sensitivity_{r,g,b}, the last two from dye_dir instead when it's
//given. false if any is missing.
bool load_stock(const std::filesystem::path& paper_dir, PaperModel& out, std::filesystem::path dye_dir = {})
{
	if(dye_dir.empty()) dye_dir = paper_dir;
	const char* curve_files[3] = {"density_curve_r.csv", "density_curve_g.csv", "density_curve_b.csv"};
	const char* status_a_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};
	const char* needed[] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv",
		"log_sensitivity_r.csv", "log_sensitivity_g.csv", "log_sensitivity_b.csv"};
	for(const char* file : needed)
		if(load_csv(dye_dir / file).size() < 2) return false;

	std::vector<glm::vec2> curve[3];
	std::vector<float> status_a[3];
	for(int32_t k = 0; k < 3; ++k)
	{
		curve[k] = load_csv(paper_dir / curve_files[k]);
		if(curve[k].size() < 2) return false;
		status_a[k] = load_spectrum(std::filesystem::path(status_a_dir) / status_a_files[k], 0.0f);
	}
	out.dyes = load_dyes(dye_dir);
	out.to_paper = status_m_to_paper(negative_dyes_dir, status_m_dir, dye_dir);

	//The datasheet is Status A readings of a grey scale, all three layers at the same log E
	//and each reading mixing all three dyes through the others' side absorptions. Unmixed at
	//each log E they become each layer's own dye amount for its own exposure, which is what
	//lets the layers be driven separately. D-min comes off first, so paper white is white.
	glm::mat3 status_a_to_dye = glm::inverse(dye_densities(status_a, out.dyes));
	auto sample = [&](float lo, float hi)
	{
		out.log_e_lo = lo;
		out.log_e_hi = hi;
		out.amount.resize(curve_size);
		for(int32_t i = 0; i < curve_size; ++i)
		{
			float log_e = lo + (hi - lo) * (float)i / (float)(curve_size - 1);
			glm::vec3 density;
			for(int32_t k = 0; k < 3; ++k)
				density[k] = sample_curve(curve[k], log_e) - curve[k].front().y;

			//datasheet traces wobble in the toe, and can dip under D-min. A layer's dye only
			//ever grows with its exposure
			out.amount[i] = glm::max(status_a_to_dye * density, 0.0f);
			if(i > 0) out.amount[i] = glm::max(out.amount[i], out.amount[i - 1]);
		}
	};

	//each layer anchored at the exposure that puts down its share of a neutral mid grey, the
	//printer's filtration, so a grey card prints grey
	glm::vec3 grey = solve_grey_dyes(out.dyes, status_a_to_dye * glm::vec3(-log10f(0.18f)));
	auto anchor = [&]()
	{
		for(int32_t k = 0; k < 3; ++k)
		{
			if(grey[k] <= 0.0f || grey[k] >= out.amount.back()[k]) return false;
			out.log_e_grey[k] = find_log_e(out, k, grey[k]);
		}
		return true;
	};
	//over the traces first to find grey, then over curve_reach either side of it, as every
	//paper is
	sample(std::min({curve[0].front().x, curve[1].front().x, curve[2].front().x}),
		std::max({curve[0].back().x, curve[1].back().x, curve[2].back().x}));
	if(!anchor()) return false;
	float centre = (out.log_e_grey.x + out.log_e_grey.y + out.log_e_grey.z) / 3.0f;
	sample(centre - curve_reach, centre + curve_reach);
	return anchor();
}

//A stock whose datasheet has its dyes and sensitivities but no characteristic curves: each
//layer takes another stock's neutral grey scale instead (grey_dir's, read by load_stock), as
//one curve, the visual density of that stock's grey print at each log E from its mid grey, the
//same for all three so none of the other stock's per layer tints come along. In units of each
//layer's share of a neutral mid grey through this stock's own dyes, so equal densities print
//neutral and grey prints 18%: the tone is the other stock's, the colour all this one's. false
//if either's data is missing.
bool load_borrowed_stock(const std::filesystem::path& paper_dir, const std::filesystem::path& grey_dir,
	PaperModel& out)
{
	const char* needed[] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv",
		"log_sensitivity_r.csv", "log_sensitivity_g.csv", "log_sensitivity_b.csv"};
	for(const char* file : needed)
		if(load_csv(paper_dir / file).size() < 2) return false;
	PaperModel lender;
	if(!load_stock(grey_dir, lender)) return false;
	out.dyes = load_dyes(paper_dir);
	out.to_paper = status_m_to_paper(negative_dyes_dir, status_m_dir, paper_dir);

	const glm::vec3 luma(0.2126f, 0.7152f, 0.0722f);
	const float grey = -log10f(0.18f);
	glm::vec3 dye_scale = solve_grey_dyes(out.dyes, glm::vec3(grey)) / grey;
	out.log_e_lo = -curve_reach;
	out.log_e_hi = curve_reach;
	out.log_e_grey = glm::vec3(0.0f);
	out.amount.resize(curve_size);
	for(int32_t i = 0; i < curve_size; ++i)
	{
		float log_e = out.log_e_lo + (out.log_e_hi - out.log_e_lo) * (float)i / (float)(curve_size - 1);
		glm::vec3 print = render_dyes(lender.dyes, sample_amount(lender, lender.log_e_grey + glm::vec3(log_e)));
		out.amount[i] = -log10f(glm::dot(luma, print)) * dye_scale;
	}
	return true;
}

//Moves a stock's black to a Status A D-max aim (R, G, B) without moving grey or anything
//lighter: each layer's dye amount above grey's is stretched by a factor easing in from 1 at
//grey (a smoothstep, so the curve keeps its slope there) to what reaches the aim at the black.
//The blacks are solved together, each Status A reading seeing all three dyes. Paper white is
//density 0 here, D-min off, so the aim is taken above it.
void aim_dmax(PaperModel& out, glm::vec3 aim)
{
	const char* status_a_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};
	std::vector<float> status_a[3];
	for(int32_t k = 0; k < 3; ++k)
		status_a[k] = load_spectrum(std::filesystem::path(status_a_dir) / status_a_files[k], 0.0f);
	auto read = [&](glm::vec3 amount)
	{
		glm::vec3 density;
		for(int32_t k = 0; k < 3; ++k)
		{
			float bare = 0.0f, through = 0.0f;
			for(int32_t i = 0; i < spectral_count; ++i)
			{
				bare += status_a[k][i];
				through += status_a[k][i] * powf(10.0f, -glm::dot(amount, out.dyes[i]));
			}
			density[k] = -log10f(through / bare);
		}
		return density;
	};

	glm::vec3 grey = sample_amount(out, out.log_e_grey);
	glm::vec3 black = out.amount.back();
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

	for(glm::vec3& amount : out.amount)
		for(int32_t k = 0; k < 3; ++k)
		{
			if(amount[k] <= grey[k]) continue;
			float t = std::min((amount[k] - grey[k]) / (black[k] - grey[k]), 1.0f);
			amount[k] *= 1.0f + (target[k] / black[k] - 1.0f) * t * t * (3.0f - 2.0f * t);
		}
}

//A silver B&W paper off its datasheet: one characteristic curve, reflection density over log
//lux-s, D-min off so paper white is white. The silver is taken as neutral, its warm or cool
//tone isn't in the data. Anchored where it prints 18%. false if missing or it can't reach grey.
bool load_silver(const std::filesystem::path& curve_path, PaperModel& out)
{
	std::vector<glm::vec2> curve = load_csv(curve_path);
	if(curve.size() < 2) return false;
	out.silver = true;
	auto sample = [&](float lo, float hi)
	{
		out.log_e_lo = lo;
		out.log_e_hi = hi;
		out.amount.resize(curve_size);
		for(int32_t i = 0; i < curve_size; ++i)
		{
			float log_e = lo + (hi - lo) * (float)i / (float)(curve_size - 1);
			//traced by hand or off a PDF, it can wobble; density only grows with exposure
			float density = std::max(sample_curve(curve, log_e) - curve.front().y, 0.0f);
			if(i > 0) density = std::max(density, out.amount[i - 1].x);
			out.amount[i] = glm::vec3(density);
		}
	};

	//over the trace first to find grey, then over curve_reach either side of it
	float grey = -log10f(0.18f);
	sample(curve.front().x, curve.back().x);
	if(out.amount.back().x <= grey) return false;
	float log_e_grey = find_log_e(out, 0, grey);
	sample(log_e_grey - curve_reach, log_e_grey + curve_reach);
	out.log_e_grey = glm::vec3(find_log_e(out, 0, grey));
	return true;
}

//How saturated RA5 Scan's primaries are, each mixed this far from a grey of its own luminance:
//the look the saturation slider's 0.8 used to give, so the slider starts at 1
const float scan_primary_saturation = 0.8f;
//How far RA5 Scan's green primary is turned toward yellow about the neutral axis, in degrees
//(its hue 147 to about 142): Endura's primaries print yellows weak, 0.73 of the scene's chroma
//on the ColorChecker through Portra 400, and this lifts them to 0.81 with the reds unmoved and
//the hues a little closer overall (rms 6.1 to 5.8 degrees). Further costs skin and greens
const float scan_green_turn = -5.0f;

//RA5 Scan's primaries, the RA4 ones: Endura Premier's colours with one layer clear and the
//other two at their most dye, only their chromaticity kept, green turned by scan_green_turn,
//each scaled so the three sum to paper white, then desaturated to scan_primary_saturation,
//each keeping its luminance, so they still sum to white.
glm::mat3 scan_primaries(const PaperModel& endura)
{
	const glm::vec3 luma(0.2126f, 0.7152f, 0.0722f);
	glm::mat3 colours;
	for(int32_t k = 0; k < 3; ++k)
	{
		glm::vec3 amount = endura.amount.back();
		amount[k] = 0.0f;
		colours[k] = render_dyes(endura.dyes, amount);
	}
	//turned about the grey of its own luminance, Rodrigues' rotation; scaling to white
	//after puts its luminance back where it belongs
	glm::vec3 axis = glm::normalize(glm::vec3(1.0f));
	glm::vec3 chroma = colours[1] / glm::dot(luma, colours[1]) - glm::vec3(1.0f);
	float angle = glm::radians(scan_green_turn);
	colours[1] = glm::vec3(1.0f) + chroma * cosf(angle) + glm::cross(axis, chroma) * sinf(angle)
		+ axis * glm::dot(axis, chroma) * (1.0f - cosf(angle));
	glm::vec3 scale = glm::inverse(colours) * glm::vec3(1.0f);
	for(int32_t k = 0; k < 3; ++k) colours[k] *= scale[k];
	for(int32_t k = 0; k < 3; ++k)
	{
		glm::vec3 grey(glm::dot(luma, colours[k]));
		colours[k] = grey + scan_primary_saturation * (colours[k] - grey);
	}
	return colours;
}

//RA5 Scan, or RA5 B&W when bw, at these settings. false if Endura Premier's data, for
//the colour one's primaries, is missing.
bool load_scan(const ScanSettings& settings, bool bw, PaperModel& out)
{
	out.scan = true;
	out.scan_bw = bw;
	out.scan_curve = settings;
	if(bw) return true;
	PaperModel endura;
	if(!load_stock("./data/paper/kodak_endura_premier", endura)) return false;
	out.primaries = scan_primaries(endura);
	return true;
}

//RA5 Paper at these settings. It reads the negative exactly as Status M does, no crosstalk
//(Crystal Archive Type II's matrix was tried and taken out).
void load_ra5_paper(const RA5Settings& settings, PaperModel& out)
{
	out.ra5_paper = true;
	out.ra5 = settings;
	out.dyes = crossover_dyes(settings.crossover, settings.slope, ra5_cuts);
	out.to_paper = glm::mat3(1.0f);

	//each layer's density times its dye amount per unit density in the neutral grey
	const float grey = -log10f(0.18f);
	glm::vec3 dye_scale = solve_grey_dyes(out.dyes, glm::vec3(grey)) / grey;

	out.log_e_lo = -curve_reach;
	out.log_e_hi = curve_reach;
	out.log_e_grey = glm::vec3(0.0f);
	out.amount.resize(curve_size);
	for(int32_t i = 0; i < curve_size; ++i)
	{
		float log_e = out.log_e_lo + (out.log_e_hi - out.log_e_lo) * (float)i / (float)(curve_size - 1);
		out.amount[i] = ra5_density(settings, log_e) * dye_scale;
	}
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
	//the silver papers' and RA5 B&W's exposure: one emulsion exposed by the light through
	//all three of the negative's channels, summed. It weighs them as the eye would, Rec.709's
	//luma: a B&W negative is the same in all three, so for one the weights don't matter, and a
	//silver paper's own sensitivity is blue-green only, which would print a colour negative's
	//reds black. Grey passes 1 in each so it lands on the paper's grey
	const glm::vec3 luma(0.2126f, 0.7152f, 0.0722f);
	if(paper.scan_bw)
	{
		//RA5 Pan through its own sensitivity, as Portra B&W is (below)
		float log_e;
		if(paper.layer_weights != glm::vec3(0.0f))
			log_e = -glm::dot(paper.layer_weights, film_gamma * stops * log10f(2.0f));
		else
		{
			glm::vec3 transmission = glm::pow(glm::vec3(10.0f), -film_gamma * stops * log10f(2.0f));
			log_e = log10f(glm::dot(luma, transmission));
		}
		return glm::vec3(powf(10.0f, -scan_density(paper.scan_curve.dmax, paper.bw_gamma, log_e)));
	}
	if(paper.scan)
	{
		//each channel on its own, no crosstalk, its transmittance driving its primary. Grey
		//passes 0.18 in each, which the primaries sum to a neutral 0.18
		glm::vec3 log_e = -film_gamma * stops * log10f(2.0f);
		glm::vec3 density;
		for(int32_t k = 0; k < 3; ++k) density[k] = scan_density(paper.scan_curve.dmax, scan_gamma, log_e[k]);
		//the neutral of the same luminance: each primary's luminance its weight
		glm::vec3 weights = glm::transpose(paper.primaries) * luma;
		float neutral = -log10f(glm::dot(weights, glm::pow(glm::vec3(10.0f), -density)));
		density = spread_density(density, neutral, paper.scan_curve.saturation, paper.scan_curve.dmax);
		return paper.primaries * glm::pow(glm::vec3(10.0f), -density);
	}
	if(paper.silver)
	{
		//exposed as above, or through the paper's own sensitivity when it has one (Portra B&W,
		//panchromatic), as a colour stock's layer is: its log E falls with the negative's
		//densities, weighted. The print the image's reflectance, neutral
		glm::vec3 log_e;
		if(paper.layer_weights != glm::vec3(0.0f))
			log_e = paper.log_e_grey - glm::vec3(glm::dot(paper.layer_weights, film_gamma * stops * log10f(2.0f)));
		else
		{
			glm::vec3 transmission = glm::pow(glm::vec3(10.0f), -film_gamma * stops * log10f(2.0f));
			log_e = paper.log_e_grey + glm::vec3(log10f(glm::dot(luma, transmission)));
		}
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

//Each layer's density printing a neutral scene, stops from mid grey, in units of its share of
//the grey print (0.745 at grey, wherever a LAD paper's aim puts it), for the paper window's plot. A
//silver paper's or a scan's channels are all the one curve.
glm::vec3 layer_density(const PaperModel& paper, float stops)
{
	//through the negative, a brighter scene is less light on the paper
	float log_e = -film_gamma * stops * log10f(2.0f);
	if(paper.scan) return glm::vec3(scan_density(paper.scan_curve.dmax, paper.scan_bw ? paper.bw_gamma : scan_gamma, log_e));
	if(paper.silver) return glm::vec3(sample_amount(paper, paper.log_e_grey + glm::vec3(log_e)).x);
	const float grey = -log10f(0.18f);
	glm::vec3 amount = sample_amount(paper, paper.log_e_grey + paper.to_paper * glm::vec3(log_e));
	return amount / sample_amount(paper, paper.log_e_grey) * grey;
}

//A paper by its entry in papers, RA5 Scan at scan, RA5 Paper at ra5. false if its data is
//missing.
bool load_paper(const Paper& paper, const ScanSettings& scan, const RA5Settings& ra5, PaperModel& out)
{
	if(paper.ra5_paper)
	{
		load_ra5_paper(ra5, out);
		return true;
	}
	if(!paper.folder && paper.sensitivity)
	{
		//RA5 Pan: RA5 Paper's curve on one channel, exposed through the sensitivity
		load_scan(scan, true, out);
		out.bw_gamma = scan_gamma;
		out.layer_weights = status_m_to_layer(negative_dyes_dir, status_m_dir, std::filesystem::path("./data/paper") / paper.sensitivity);
		return true;
	}
	if(!paper.folder) return load_scan(scan, paper.bw, out);
	std::filesystem::path dir = std::filesystem::path("./data/paper") / paper.folder;
	if(paper.silver)
	{
		if(paper.sensitivity) out.layer_weights = status_m_to_layer(negative_dyes_dir, status_m_dir, dir / paper.sensitivity);
		return load_silver(dir / paper.silver, out);
	}
	if(paper.grey_scale)
	{
		if(!load_borrowed_stock(dir, std::filesystem::path("./data/paper") / paper.grey_scale, out)) return false;
	}
	else if(!load_stock(dir, out, paper.dyes ? std::filesystem::path("./data/paper") / paper.dyes : std::filesystem::path())) return false;
	if(paper.dmax_aim.x > 0.0f) aim_dmax(out, paper.dmax_aim);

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
