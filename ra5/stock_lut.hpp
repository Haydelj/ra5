#pragma once
#include "stdafx.hpp"
#include "color.hpp"
#include "dng.hpp"

//The paper stocks as the preview draws them. A stock's layer curves give a density per
//channel, and the print's dyes turn those densities into colour: cyan, magenta and yellow
//amounts, the spectrum they let through, and that spectrum seen under D65. The datasheet
//curves are Status A readings of that print, not display primaries, so they can't be
//used as colour directly.

//The spectral grid everything is resampled onto, 380 to 780 nm.
static const int32_t spectral_lo = 380; //nm
static const int32_t spectral_step = 5; //nm
static const int32_t spectral_count = 81;

//CIE 1931 2 degree colour matching functions, ybar peaking at 1 at 555 nm
static const glm::vec3 cie_1931_xyz[spectral_count] = {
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
static const float d65_spd[spectral_count] = {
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

//Reads one "nm, value" pair per line onto the spectral grid. Past the data's ends a curve
//holds its end value, or takes outside when that is given.
static bool load_spectrum(const std::filesystem::path& path, std::vector<float>& out, float outside = NAN)
{
	std::ifstream file(path);
	if(!file) return false;

	std::vector<std::pair<float, float>> samples;
	float x, y;
	char comma;
	while(file >> x >> comma >> y) samples.emplace_back(x, y);
	if(samples.size() < 2) return false;
	std::sort(samples.begin(), samples.end());

	out.assign(spectral_count, 0.0f);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		float nm = (float)(spectral_lo + i * spectral_step);
		if(nm < samples.front().first) { out[i] = std::isnan(outside) ? samples.front().second : outside; continue; }
		if(nm >= samples.back().first) { out[i] = std::isnan(outside) ? samples.back().second : outside; continue; }

		size_t hi = 1;
		while(samples[hi].first <= nm) ++hi;
		const auto& a = samples[hi - 1];
		const auto& b = samples[hi];
		out[i] = a.second + (nm - a.first) / (b.first - a.first) * (b.second - a.second);
	}
	return true;
}

//A stock's three dyes, and how its Status A readings relate to them.
struct PaperDyes
{
	std::vector<glm::vec3> density; //c, m, y spectral density of one unit of each dye
	glm::mat3 dye_to_status_a;
	glm::mat3 status_a_to_dye;
};

//The spectrum a print lets through for these dye amounts, under D65, as Rec.2020. Bare
//paper, no dye, is D65 itself and so exactly white: the D-min subtraction already has the
//eye adapted to the paper.
static glm::vec3 render_dyes(const PaperDyes& dyes, glm::vec3 amount)
{
	glm::vec3 xyz(0.0f);
	glm::vec3 white(0.0f);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		//the dyes stack in the emulsion, so their densities add and their transmittances multiply
		float transmittance = expf(-glm::dot(amount, dyes.density[i]) * log10_to_ln);
		xyz += d65_spd[i] * transmittance * cie_1931_xyz[i];
		white += d65_spd[i] * cie_1931_xyz[i];
	}
	return (xyz_to_rec2020 * xyz) / (xyz_to_rec2020 * white);
}

//Loads <stock_dir>/dye_density_{c,m,y}.csv and the Status A responsivities that measured
//the stock's curves.
static bool load_paper_dyes(const std::filesystem::path& stock_dir, const std::filesystem::path& status_a_dir, PaperDyes& dyes)
{
	const char* dye_files[3] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv"};
	const char* status_a_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};

	std::vector<float> dye[3], status_a[3];
	for(int32_t j = 0; j < 3; ++j)
	{
		if(!load_spectrum(stock_dir / dye_files[j], dye[j])) return false;
		if(!load_spectrum(status_a_dir / status_a_files[j], status_a[j], 0.0f)) return false;
	}

	dyes.density.resize(spectral_count);
	for(int32_t i = 0; i < spectral_count; ++i)
		dyes.density[i] = glm::vec3(dye[0][i], dye[1][i], dye[2][i]);

	//the Status A density of one unit of each dye, column per dye. Each filter's band is
	//narrow enough that a densitometer reading is close to linear in the dye amounts, so
	//this inverts to take a reading back to amounts
	for(int32_t k = 0; k < 3; ++k)
	{
		float weight = 0.0f;
		glm::vec3 reading(0.0f);
		for(int32_t i = 0; i < spectral_count; ++i)
		{
			weight += status_a[k][i];
			reading += status_a[k][i] * dyes.density[i];
		}
		for(int32_t j = 0; j < 3; ++j)
			dyes.dye_to_status_a[j][k] = reading[j] / weight;
	}
	dyes.status_a_to_dye = glm::inverse(dyes.dye_to_status_a);
	return true;
}

//The dye amounts that print a neutral mid grey, the printer's filtration. Equal Status A
//densities aren't neutral to the eye, so this is solved for rather than taken as 0.745
//on every layer. Newton in log, where the render is close to linear in the amounts.
static glm::vec3 solve_grey_dyes(const PaperDyes& dyes)
{
	const glm::vec3 target(logf(0.18f));
	glm::vec3 amount = dyes.status_a_to_dye * glm::vec3(-log10f(0.18f));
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

//The print's three primaries as a linear 3x3, layer transmittance to Rec.2020: the film
//path's channels are the layers, and this is what tells the preview and Lightroom what
//colour each one stands for. The matrix works on the positive, where a layer's bottom end
//is the paper's black, so a primary is its layer at D-min, clear above the base, and the
//other two at D-max, the most saturated colour the print makes. Its xy is the dyes' own,
//kept as it is, outside Rec.2020 or not (RA4's blue under D65 is a violet just past it).
//dmax_amount is each dye's amount in the paper's D-max black, dmax each layer's D-max in
//log10 density. A layer only gets down to 10^-dmax, so the matrix is solved to send
//(1, t, t), not (1, 0, 0), to the primary's chromaticity, with all three clear as white.
static glm::mat3 solve_primaries(glm::mat3 primary, glm::vec3 dmax);
static glm::mat3 dye_primaries(const PaperDyes& dyes, glm::vec3 dmax_amount, glm::vec3 dmax)
{
	glm::mat3 primary;
	for(int32_t k = 0; k < 3; ++k)
	{
		glm::vec3 amount = dmax_amount;
		amount[k] = 0.0f;
		primary[k] = render_dyes(dyes, amount);
	}
	return solve_primaries(primary, dmax);
}

//The matrix sending (1, t, t) to each column's chromaticity, t = 10^-dmax per layer, and
//(1,1,1) to white. Only the columns' chromaticities matter, not their scale.
static glm::mat3 solve_primaries(glm::mat3 primary, glm::vec3 dmax)
{
	//the layer values each primary is printed at, column per primary
	glm::vec3 floor = glm::exp(-dmax * log10_to_ln);
	glm::mat3 at(floor, floor, floor);
	for(int32_t k = 0; k < 3; ++k) at[k][k] = 1.0f;
	//matrix = primary * diag(s) * inverse(at), keeping each primary's chromaticity, with s
	//solved so (1,1,1) lands on white
	glm::vec3 c = glm::inverse(at) * glm::vec3(1.0f);
	glm::vec3 s = (glm::inverse(primary) * glm::vec3(1.0f)) / c;
	for(int32_t k = 0; k < 3; ++k) primary[k] *= s[k];
	return primary * glm::inverse(at);
}

//The tanh's dyes: ideal ones, split like a speaker's crossover. Yellow is the low pass,
//cyan the high pass, magenta the band between, crossing over at crossover.x (yellow to
//magenta) and crossover.y (magenta to cyan), in nm. Each pass is 1 / (1 + (e / w)^slope),
//on log wavelength as a crossover is on log frequency, so the three always sum to a flat
//density: equal amounts are a neutral grey at every density and the black reaches D-max,
//where dyes with gaps between them, Gaussians, never did. The slopes are the crosstalk:
//shallower overlaps more, so each dye also cuts its neighbours' light, more the denser the
//print, and the shadows desaturate the way a real print's do. Endura Premier's dyes fit at
//494 / 585 nm, slopes 30 / 40.
static PaperDyes crossover_dyes(glm::vec2 crossover, glm::vec2 slope)
{
	PaperDyes dyes;
	dyes.density.resize(spectral_count);
	for(int32_t i = 0; i < spectral_count; ++i)
	{
		float wavelength = (float)(spectral_lo + i * spectral_step);
		float low = 1.0f / (1.0f + powf(crossover.x / wavelength, slope.x));
		float high = 1.0f / (1.0f + powf(crossover.y / wavelength, slope.y));
		//with unequal slopes the band can dip just under 0 far from both crossovers
		dyes.density[i] = glm::vec3(high, std::max(low - high, 0.0f), 1.0f - low);
	}
	//never read through a densitometer, only solve_grey_dyes' starting guess uses these
	dyes.dye_to_status_a = glm::mat3(1.0f);
	dyes.status_a_to_dye = glm::mat3(1.0f);
	return dyes;
}

//A scan read through Status M taken to what a paper's own layers would read off the same
//negative. Both are sensors on the same light, the light through the negative, so this is
//linear, a 3x3 on the transmittances. It would be exact if the paper's sensitivities were
//a mix of Status M's; they're broader, so it is fitted over the light a negative passes:
//generic C-41 dyes on a grid of amounts, weighted to relative error, as density is what
//the print responds to. Rows sum to 1 so the bare backlight reads white to both, as it
//does by definition. Status M's responsivities are ISO 5-3 spectral products, the
//densitometer's tungsten source already in them; the paper is exposed by an enlarger's
//tungsten lamp too, so its sensitivities are weighted by illuminant A here. The lamp's
//overall colour is the filter pack's job, only its slope within each band matters.
static bool status_m_to_paper(const std::filesystem::path& paper_dir, const std::filesystem::path& negative_dir,
	const std::filesystem::path& status_m_dir, glm::mat3& out)
{
	const char* dye_files[3] = {"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv"};
	const char* status_m_files[3] = {"responsivity_r.csv", "responsivity_g.csv", "responsivity_b.csv"};
	const char* paper_files[3] = {"log_sensitivity_r.csv", "log_sensitivity_g.csv", "log_sensitivity_b.csv"};

	std::vector<float> dye[3], status_m[3], paper[3];
	glm::vec3 status_m_sum(0.0f), paper_sum(0.0f);
	for(int32_t j = 0; j < 3; ++j)
	{
		if(!load_spectrum(negative_dir / dye_files[j], dye[j])) return false;
		if(!load_spectrum(status_m_dir / status_m_files[j], status_m[j], 0.0f)) return false;
		//log10, and blind past the traced range
		if(!load_spectrum(paper_dir / paper_files[j], paper[j], -30.0f)) return false;
		for(int32_t i = 0; i < spectral_count; ++i)
		{
			//illuminant A, Planck at 2856 K, c2 = 1.4388e7 nm K
			double nm = spectral_lo + i * spectral_step;
			double tungsten = 1.0 / (pow(nm / 560.0, 5.0) * (exp(1.4388e7 / (nm * 2856.0)) - 1.0));
			paper[j][i] = powf(10.0f, paper[j][i]) * (float)tungsten;
		}
		for(int32_t i = 0; i < spectral_count; ++i)
		{
			status_m_sum[j] += status_m[j][i];
			paper_sum[j] += paper[j][i];
		}
	}

	//per output row k, the weighted normal equations for the two off-diagonal entries, the
	//diagonal being 1 minus them: paper_k - scan_k = x0 (scan_o0 - scan_k) + x1 (scan_o1 - scan_k)
	glm::dmat2 normal[3] = {glm::dmat2(0.0), glm::dmat2(0.0), glm::dmat2(0.0)};
	glm::dvec2 rhs[3] = {glm::dvec2(0.0), glm::dvec2(0.0), glm::dvec2(0.0)};
	const int32_t steps = 13;
	for(int32_t n = 0; n < steps * steps * steps; ++n)
	{
		//0.1 to 2.5 of each dye, the span of a negative from thin to dense
		glm::vec3 amount = 0.1f + 2.4f / (float)(steps - 1) * glm::vec3(n % steps, n / steps % steps, n / (steps * steps));
		glm::vec3 scan(0.0f), print(0.0f);
		for(int32_t i = 0; i < spectral_count; ++i)
		{
			float transmittance = expf(-(amount[0] * dye[0][i] + amount[1] * dye[1][i] + amount[2] * dye[2][i]) * log10_to_ln);
			for(int32_t k = 0; k < 3; ++k)
			{
				scan[k] += status_m[k][i] * transmittance;
				print[k] += paper[k][i] * transmittance;
			}
		}
		scan /= status_m_sum;
		print /= paper_sum;

		for(int32_t k = 0; k < 3; ++k)
		{
			int32_t o0 = (k + 1) % 3, o1 = (k + 2) % 3;
			glm::dvec2 a(scan[o0] - scan[k], scan[o1] - scan[k]);
			double b = print[k] - scan[k];
			double weight = 1.0 / ((double)print[k] * print[k]);
			normal[k] += weight * glm::outerProduct(a, a);
			rhs[k] += weight * b * a;
		}
	}

	for(int32_t k = 0; k < 3; ++k)
	{
		int32_t o0 = (k + 1) % 3, o1 = (k + 2) % 3;
		glm::dvec2 x = glm::inverse(normal[k]) * rhs[k];
		//glm is column major, out[column][row]
		out[o0][k] = (float)x[0];
		out[o1][k] = (float)x[1];
		out[k][k] = (float)(1.0 - x[0] - x[1]);
	}
	return true;
}

//The 1D curves lookups, log in over [lo, hi] to each layer's dye amount, or to its Status A
//density for the curve plot.
static const int32_t curve_lut_size = 1024; //finer than the datasheet traces themselves
static const float curve_lut_lo = -12.0f; //about 17 stops either side of mid grey, the
static const float curve_lut_hi = 12.0f;  //curves are flat well inside that

//The 3D dye lookup, dye amount over [0, dye_max] on each axis to Rec.2020. The render is
//smooth in the amounts, 33 nodes keep trilinear within about 0.3 dE76 on the papers.
static const int32_t dye_lut_size = 33;

//A stock baked for the preview.
struct StockLut
{
	std::vector<glm::vec3> curves; //curve_lut_size, each layer's dye amount
	std::vector<glm::vec3> densities; //curve_lut_size, each layer's Status A density, for the plot
	std::vector<glm::vec3> dyes; //dye_lut_size^3, cyan fastest, Rec.2020 linear
	float dye_max; //the most of any dye the stock puts down, the top of the dye lookup
	glm::mat3 primaries; //its own dyes at its own layers' D-max, see dye_primaries
	PaperDyes spectra; //the dyes themselves, for the plot and the LookTable
};

//The colour each mix of dye amounts prints, over [0, dye_max] on each axis, cyan fastest.
static void build_dye_lut(const PaperDyes& dyes, float dye_max, std::vector<glm::vec3>& out)
{
	const float step = dye_max / (float)(dye_lut_size - 1);
	out.resize(dye_lut_size * dye_lut_size * dye_lut_size);
	for(int32_t y = 0; y < dye_lut_size; ++y)
		for(int32_t m = 0; m < dye_lut_size; ++m)
			for(int32_t c = 0; c < dye_lut_size; ++c)
				out[(y * dye_lut_size + m) * dye_lut_size + c] = render_dyes(dyes, glm::vec3(c, m, y) * step);
}

//The datasheet curves are Status A readings of a grey scale, each one mixing all three
//dyes through the others' side absorptions. Unmixed along that scale they become each
//layer's own dye amount for its own exposure, which is what lets the layers be driven
//separately: a saturated colour is one layer at its toe and the others well up theirs.
static bool build_stock_lut(const PaperStock& stock, const std::filesystem::path& status_a_dir, StockLut& lut)
{
	PaperDyes dyes;
	if(!load_paper_dyes(stock.dir, status_a_dir, dyes)) return false;

	//each layer anchored at its share of the neutral grey, not at 0.745
	glm::vec3 grey_density = dyes.dye_to_status_a * solve_grey_dyes(dyes);
	PaperCurve curves[3];
	for(int32_t c = 0; c < 3; ++c)
	{
		curves[c] = stock.channels[c];
		if(grey_density[c] <= 0.0f || grey_density[c] >= curves[c].density.back()) return false;
		curves[c].log_e_grey = log_e_at_density(curves[c], grey_density[c]);
	}

	//each layer's own D-max, above D-min, as its Status A reading of the black
	glm::vec3 dmax_density(curves[0].density.back(), curves[1].density.back(), curves[2].density.back());
	lut.primaries = dye_primaries(dyes, glm::max(dyes.status_a_to_dye * dmax_density, 0.0f), dmax_density);

	lut.curves.resize(curve_lut_size);
	lut.densities.resize(curve_lut_size);
	lut.dye_max = 0.0f;
	for(int32_t i = 0; i < curve_lut_size; ++i)
	{
		float log_in = curve_lut_lo + (curve_lut_hi - curve_lut_lo) * (float)i / (float)(curve_lut_size - 1);
		glm::vec3 density(0.0f);
		for(int32_t c = 0; c < 3; ++c)
		{
			density[c] = stock_density(curves[c], log_in);
			//the plot shows the datasheet as it is, each layer at 0.745 for grey, the anchor
			//load_paper_curve gave it
			lut.densities[i][c] = stock_density(stock.channels[c], log_in);
		}

		//datasheet noise can dip a layer just under zero at paper white
		lut.curves[i] = glm::max(dyes.status_a_to_dye * density, 0.0f);
		lut.dye_max = std::max(lut.dye_max, std::max(lut.curves[i].x, std::max(lut.curves[i].y, lut.curves[i].z)));
	}

	build_dye_lut(dyes, lut.dye_max, lut.dyes);
	lut.spectra = dyes;
	return true;
}

//Reads a curves lookup at log in, holding its ends.
static glm::vec3 sample_curves(const std::vector<glm::vec3>& curves, float log_in)
{
	float x = (log_in - curve_lut_lo) / (curve_lut_hi - curve_lut_lo) * (float)(curve_lut_size - 1);
	x = glm::clamp(x, 0.0f, (float)(curve_lut_size - 1));
	int32_t lo = std::min((int32_t)x, curve_lut_size - 2);
	return glm::mix(curves[lo], curves[lo + 1], x - (float)lo);
}

//The tanh print of a scene-linear positive, as proccess.fs renders it at saturation and
//contrast 1. dmax in log10 density, dye_scale the tanh's dye amount per unit density.
static glm::vec3 tanh_print(const PaperDyes& dyes, glm::vec3 dye_scale, float dmax, glm::vec3 positive)
{
	float dmax_ln = dmax * log10_to_ln;
	//paper_range in proccess.fs
	float grey_t = 2.0f * log_grey / dmax_ln + 1.0f;
	float scale = 2.0f / (0.5f * dmax_ln * (1.0f - grey_t * grey_t));
	float lo = (-4.0f - atanhf(grey_t)) / scale;
	float hi = (4.0f - atanhf(grey_t)) / scale;

	glm::vec3 amount;
	for(int32_t c = 0; c < 3; ++c)
	{
		float log_in = glm::clamp(logf(std::max(positive[c], 1e-30f)) - log_grey, lo, hi);
		amount[c] = -(paper_curve(log_in, dmax_ln) + log_grey) / log10_to_ln * dye_scale[c];
	}
	return render_dyes(dyes, amount);
}

//A stock's print of a scene-linear positive, stock_print in proccess.fs without the lookups'
//rounding: its curves, then its dyes rendered exactly.
static glm::vec3 stock_print(const StockLut& lut, glm::vec3 positive)
{
	glm::vec3 amount;
	for(int32_t c = 0; c < 3; ++c)
	{
		float log_in = glm::clamp(logf(std::max(positive[c], 1e-30f)) - log_grey, curve_lut_lo, curve_lut_hi);
		amount[c] = sample_curves(lut.curves, log_in)[c];
	}
	return render_dyes(lut.spectra, amount);
}

//Rec.2020 to Lightroom's working space, linear ProPhoto, Bradford adapted D65 to D50.
static const glm::mat3 rec2020_to_prophoto = glm::transpose(glm::mat3(
	0.83519325f, 0.04886531f, 0.11594144f,
	0.05403457f, 0.92890990f, 0.01705553f,
	-0.00234204f, 0.03633215f, 0.96600989f
));

//Hue in [0, 6), as the DNG SDK has it.
static glm::vec3 rgb_to_hsv(glm::vec3 rgb)
{
	float v = std::max(rgb.r, std::max(rgb.g, rgb.b));
	float gap = v - std::min(rgb.r, std::min(rgb.g, rgb.b));
	if(gap <= 0.0f) return glm::vec3(0.0f, 0.0f, v);
	float h;
	if(rgb.r == v)
	{
		h = (rgb.g - rgb.b) / gap;
		if(h < 0.0f) h += 6.0f;
	}
	else if(rgb.g == v) h = 2.0f + (rgb.b - rgb.r) / gap;
	else h = 4.0f + (rgb.r - rgb.g) / gap;
	return glm::vec3(h, gap / v, v);
}

static glm::vec3 hsv_to_rgb(glm::vec3 hsv)
{
	float h = hsv.x, s = hsv.y, v = hsv.z;
	int32_t i = (int32_t)h;
	float f = h - (float)i;
	float p = v * (1.0f - s), q = v * (1.0f - s * f), t = v * (1.0f - s * (1.0f - f));
	switch(i % 6)
	{
		case 0: return glm::vec3(v, t, p);
		case 1: return glm::vec3(q, v, p);
		case 2: return glm::vec3(p, v, t);
		case 3: return glm::vec3(p, q, v);
		case 4: return glm::vec3(t, p, v);
		default: return glm::vec3(v, p, q);
	}
}

//Lightroom applies a ProfileToneCurve hue preserving: the largest and smallest channels go
//through the curve, the middle one keeps its place between them. This undoes that, taking
//the colour Lightroom should show to the one it has to be handed.
static glm::vec3 inverse_rgb_tone(const std::vector<float>& curve, glm::vec3 out)
{
	auto inverse = [&curve](float y)
	{
		size_t count = curve.size() / 2;
		if(y <= curve[1]) return curve[0];
		if(y >= curve[count * 2 - 1]) return curve[count * 2 - 2];
		size_t lo = 0, hi = count - 1;
		while(hi - lo > 1)
		{
			size_t mid = (lo + hi) / 2;
			if(curve[mid * 2 + 1] <= y) lo = mid; else hi = mid;
		}
		float t = (y - curve[lo * 2 + 1]) / (curve[hi * 2 + 1] - curve[lo * 2 + 1]);
		return curve[lo * 2] + t * (curve[hi * 2] - curve[lo * 2]);
	};

	int32_t order[3] = {0, 1, 2};
	std::sort(order, order + 3, [&out](int32_t a, int32_t b) { return out[a] < out[b]; });
	float lo = out[order[0]], mid = out[order[1]], hi = out[order[2]];

	glm::vec3 in;
	in[order[0]] = inverse(lo);
	in[order[2]] = inverse(hi);
	float t = hi > lo ? (mid - lo) / (hi - lo) : 0.0f;
	in[order[1]] = in[order[0]] + t * (in[order[2]] - in[order[0]]);
	return in;
}

static const uint32_t look_hues = 72;
static const uint32_t look_sats = 24;
static const uint32_t look_vals = 24;

//The LookTable that carries a paper's dyes into Lightroom, which otherwise only has its
//additive matrix. Each node is a colour as Lightroom holds it ahead of the tone curve; the
//file value that gives it is printed through the dyes, as the preview does, and the node
//moved to whatever the tone curve turns into that print. print takes a scene-linear
//positive, in the layers, to Rec.2020 linear.
template<typename Print>
static LookTable build_look_table(const glm::mat3& layers_to_rec2020, const std::vector<float>& tone_curve, Print print)
{
	LookTable look;
	look.hues = look_hues;
	look.sats = look_sats;
	look.vals = look_vals;
	look.data.resize(look_hues * look_sats * look_vals * 3);

	glm::mat3 to_prophoto = rec2020_to_prophoto * layers_to_rec2020;
	glm::mat3 to_layers = glm::inverse(to_prophoto);
	float black = tone_curve[1];
	auto encode = [](float v) { return v <= 0.0031308f ? v * 12.92f : 1.055f * powf(v, 1.0f / 2.4f) - 0.055f; };

	for(uint32_t v = 0; v < look_vals; ++v)
		for(uint32_t h = 0; h < look_hues; ++h)
			for(uint32_t s = 0; s < look_sats; ++s)
			{
				float* node = &look.data[((v * look_hues + h) * look_sats + s) * 3];
				//the value axis is sRGB encoded. Black has no colour to move, so the bottom row
				//takes the one above's
				float encoded = std::max((float)v, 1.0f) / (float)(look_vals - 1);
				float value = encoded <= 0.04045f ? encoded / 12.92f : powf((encoded + 0.055f) / 1.055f, 2.4f);
				glm::vec3 hsv(6.0f * (float)h / (float)look_hues, (float)s / (float)(look_sats - 1), value);
				glm::vec3 rgb = hsv_to_rgb(hsv);

				//the table sits after the exposure shoulder, so back through it to the post
				//baseline value, then the file's, which is the positive over 2 (mid grey 0.09
				//against our 0.18)
				glm::vec3 post(lr_shoulder_inv(rgb.r), lr_shoulder_inv(rgb.g), lr_shoulder_inv(rgb.b));
				glm::vec3 positive = glm::max(to_layers * post * 2.0f, 0.0f);

				glm::vec3 target = glm::clamp(rec2020_to_prophoto * print(positive), black, 1.0f);
				glm::vec3 wanted = inverse_rgb_tone(tone_curve, target);

				glm::vec3 got = rgb_to_hsv(wanted);
				float shift = (got.x - hsv.x) * 60.0f;
				if(shift > 180.0f) shift -= 360.0f;
				if(shift < -180.0f) shift += 360.0f;
				node[0] = s > 0 ? shift : 0.0f;
				node[1] = s > 0 ? got.y / hsv.y : 1.0f;
				//an sRGB encoded table scales the encoded value, measured off Lightroom
				node[2] = encode(got.z) / encoded;
			}

	//a grey has no hue to shift or saturation to scale, so the first column takes the
	//next one's, and interpolation toward grey doesn't pull a near grey's hue or
	//saturation halfway back
	for(uint32_t v = 0; v < look_vals; ++v)
		for(uint32_t h = 0; h < look_hues; ++h)
		{
			float* node = &look.data[((v * look_hues + h) * look_sats) * 3];
			node[0] = node[3];
			node[1] = node[4];
		}
	return look;
}
