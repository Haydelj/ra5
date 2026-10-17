#pragma once
#include "stdafx.hpp"
#include "color.hpp"

#define TINY_DNG_WRITER_IMPLEMENTATION
#include "tiny_dng_writer.h"

//The paper curve as Lightroom has to see it, and the two writers that carry it: a
//standalone DCP, and the linear DNG with the same profile embedded.

//Mid grey in log space, matches the shaders.
static const float log_grey = -1.71479842809f;

//paper density is log10, the curve works in natural log
static const float log10_to_ln = 2.30258509f;

//The paper curve from proccess.fs, kept in sync by hand.
static float paper_curve(float log_in, float dmax)
{
	float grey_t = 2.0f * log_grey / dmax + 1.0f;
	float grey = atanhf(grey_t);
	//mid grey slope held at 2.0 whatever the D-max, see proccess.fs
	const float paper_slope = 2.0f;
	float scale = paper_slope / (0.5f * dmax * (1.0f - grey_t * grey_t));
	float log_out = log_in * scale + grey;
	log_out = tanhf(log_out) * 0.5f - 0.5f;
	return log_out * dmax - log_grey;
}

//Lightroom runs BaselineExposure through its exposure operator rather than a multiply:
//white is held and the gain is given back through a shoulder, so a file tagged +3 renders
//its highlights well below 8x. Our tone curve is applied after that and has to undo it.
//Measured off a 256 patch chart carrying an identity tone curve at BaselineExposure 3,
//as the render against the post baseline value, log spaced in x over [0.004, 8.0].
//
//Gain upstream of the operator composes into it as a plain multiply, the Exposure slider
//included: charts at -1, 0 and +1 match the table read at x/2 and 2x to 0.044 stops. So
//one inverse covers every Exposure setting, and the slider moves the paper along its
//print exposure axis the way enlarger time does.
static const float lr_shoulder_x0 = 0.004f;
static const float lr_shoulder_x1 = 8.0f;
static const float lr_shoulder[] = {
	0.003109f, 0.003238f, 0.003358f, 0.003460f, 0.003594f, 0.003674f, 0.003799f, 0.003931f,
	0.004068f, 0.004210f, 0.004345f, 0.004498f, 0.004652f, 0.004816f, 0.004978f, 0.005142f,
	0.005316f, 0.005502f, 0.005686f, 0.005883f, 0.006078f, 0.006285f, 0.006492f, 0.006710f,
	0.006937f, 0.007164f, 0.007412f, 0.007661f, 0.007921f, 0.008181f, 0.008451f, 0.008733f,
	0.009025f, 0.009329f, 0.009644f, 0.009960f, 0.010288f, 0.010623f, 0.010972f, 0.011335f,
	0.011711f, 0.012098f, 0.012489f, 0.012891f, 0.013304f, 0.013729f, 0.014174f, 0.014632f,
	0.015100f, 0.015589f, 0.016081f, 0.016597f, 0.017123f, 0.017678f, 0.018244f, 0.018832f,
	0.019442f, 0.020063f, 0.020708f, 0.021372f, 0.022049f, 0.022754f, 0.023480f, 0.024232f,
	0.024997f, 0.025794f, 0.026613f, 0.027454f, 0.028327f, 0.029225f, 0.030149f, 0.031118f,
	0.032094f, 0.033111f, 0.034151f, 0.035233f, 0.036340f, 0.037489f, 0.038673f, 0.039887f,
	0.041148f, 0.042436f, 0.043754f, 0.045124f, 0.046530f, 0.047987f, 0.049487f, 0.051043f,
	0.052632f, 0.054275f, 0.055965f, 0.057708f, 0.059508f, 0.061364f, 0.063289f, 0.065266f,
	0.067302f, 0.069394f, 0.071550f, 0.073774f, 0.076063f, 0.078428f, 0.080861f, 0.083372f,
	0.085960f, 0.088624f, 0.091367f, 0.094199f, 0.097119f, 0.100129f, 0.103238f, 0.106442f,
	0.109744f, 0.113147f, 0.116649f, 0.120262f, 0.123974f, 0.127808f, 0.131754f, 0.135822f,
	0.140006f, 0.144318f, 0.148775f, 0.153348f, 0.158064f, 0.162938f, 0.167961f, 0.173136f,
	0.178455f, 0.183953f, 0.189617f, 0.195452f, 0.201444f, 0.207600f, 0.213947f, 0.220464f,
	0.227141f, 0.233979f, 0.240994f, 0.248180f, 0.255526f, 0.263036f, 0.270715f, 0.278564f,
	0.286582f, 0.294758f, 0.303105f, 0.311631f, 0.320324f, 0.329196f, 0.338243f, 0.347457f,
	0.356843f, 0.366400f, 0.376120f, 0.386000f, 0.396031f, 0.406199f, 0.416487f, 0.426888f,
	0.437379f, 0.447962f, 0.458615f, 0.469312f, 0.480054f, 0.490834f, 0.501629f, 0.512440f,
	0.523266f, 0.534094f, 0.544912f, 0.555728f, 0.566514f, 0.577273f, 0.588006f, 0.598700f,
	0.609339f, 0.619922f, 0.630447f, 0.640902f, 0.651278f, 0.661571f, 0.671772f, 0.681879f,
	0.691880f, 0.701766f, 0.711532f, 0.721178f, 0.730694f, 0.740072f, 0.749311f, 0.758404f,
	0.767345f, 0.776125f, 0.784746f, 0.793200f, 0.801485f, 0.809591f, 0.817520f, 0.825267f,
	0.832829f, 0.840204f, 0.847389f, 0.854383f, 0.861184f, 0.867790f, 0.874200f, 0.880414f,
	0.886433f, 0.892255f, 0.897881f, 0.903314f, 0.908552f, 0.913597f, 0.918449f, 0.923115f,
	0.927596f, 0.931893f, 0.936006f, 0.939942f, 0.943701f, 0.947290f, 0.950710f, 0.953969f,
	0.957066f, 0.960010f, 0.962801f, 0.965444f, 0.967945f, 0.970311f, 0.972544f, 0.974651f,
	0.976633f, 0.978498f, 0.980249f, 0.981894f, 0.983435f, 0.984877f, 0.986228f, 0.987492f,
	0.988672f, 0.989773f, 0.990804f, 0.991769f, 0.992671f, 0.993515f, 0.994308f, 0.995056f,
	0.995784f, 0.996470f, 0.997115f, 0.997708f, 0.998262f, 0.998770f, 0.999343f, 1.000000f
};

//Inverts the shoulder. u is what Lightroom hands the tone curve, the return is the post
//baseline value that produced it. The table is log spaced in x and close to a power law
//in the toe, so the whole thing interpolates in log-log.
static float lr_shoulder_inv(float u)
{
	const int count = (int)(sizeof(lr_shoulder) / sizeof(lr_shoulder[0]));
	const float log_x0 = logf(lr_shoulder_x0);
	const float step = (logf(lr_shoulder_x1) - log_x0) / (float)(count - 1);

	if(u <= 0.0f) return 0.0f;
	if(u >= lr_shoulder[count - 1]) return lr_shoulder_x1;

	//below the measured range the toe is a straight line in log-log, so run the first
	//segment's slope back out rather than clamping and flattening the black end
	if(u < lr_shoulder[0])
	{
		float slope = step / (logf(lr_shoulder[1]) - logf(lr_shoulder[0]));
		return expf(log_x0 + (logf(u) - logf(lr_shoulder[0])) * slope);
	}

	int lo = 0, hi = count - 1;
	while(hi - lo > 1)
	{
		int mid = (lo + hi) / 2;
		if(lr_shoulder[mid] <= u) lo = mid; else hi = mid;
	}
	float t = (logf(u) - logf(lr_shoulder[lo])) /
		(logf(lr_shoulder[hi]) - logf(lr_shoulder[lo]));
	return expf(log_x0 + ((float)lo + t) * step);
}

//Samples a paper curve as a ProfileToneCurve, a flat list of (x, y) pairs. curve maps log
//in to log out in the paper_curve convention.
//The curve sees Lightroom's render, not our linear value, so each sample is carried back
//through the shoulder first. Mid grey sits at 0.09 there against our 0.18, hence the
//doubling on the way out of the inverse.
template<typename Curve>
static std::vector<float> sample_tone_curve(Curve curve)
{
	const uint32_t point_count = 256;
	std::vector<float> samples;
	samples.reserve(point_count * 2);
	for(uint32_t i = 0; i < point_count; ++i)
	{
		//squared spacing, even spacing leaves the reader's spline to invent the toe
		float t = (float)i / (float)(point_count - 1);
		float x = t * t;

		//paper black, the curve asymptotes to this and never reaches 0
		float log_in = -1e3f;
		if(x > 0.0f) log_in = logf(lr_shoulder_inv(x) * 2.0f) - log_grey;
		float y = expf(curve(log_in) + log_grey);
		samples.push_back(x);
		samples.push_back(glm::clamp(y, 0.0f, 1.0f));
	}
	return samples;
}

static std::vector<float> paper_tone_curve(float dmax)
{
	return sample_tone_curve([dmax](float log_in) { return paper_curve(log_in, dmax); });
}

//One layer of a paper's measured characteristic curve.
struct PaperCurve
{
	std::vector<float> log_e; //log10 paper exposure, ascending
	std::vector<float> density; //above this layer's D-min
	float log_e_grey; //the exposure that prints mid grey
};

//A paper stock, one curve per layer in r, g, b order. Green carries the tone, the other
//two only differ from it in the toe, which is where each stock's shadow tint comes from.
struct PaperStock
{
	std::string name;
	std::filesystem::path dir; //where the stock's spectral data lives, see stock_lut.hpp
	PaperCurve channels[3];
};

//The paper's log E is the negative's density turned around, so scene log E reaches it
//scaled by the negative's gamma. 0.6 is a typical C-41 green layer, which puts the stocks'
//mid slopes at 1.5 to 2.1 against the 2.0 of paper_curve.
static const float negative_gamma = 0.6f;

//The exposure that prints a density, the first crossing since toe traces can go flat.
static float log_e_at_density(const PaperCurve& curve, float density)
{
	for(size_t i = 1; i < curve.density.size(); ++i)
	{
		if(curve.density[i] >= density)
		{
			float t = (density - curve.density[i - 1]) / (curve.density[i] - curve.density[i - 1]);
			return curve.log_e[i - 1] + t * (curve.log_e[i] - curve.log_e[i - 1]);
		}
	}
	return curve.log_e.back();
}

//Reads one "log E, density" pair per line. D-min is taken off so paper white renders as
//white, the way the eye adapts to a print. Each layer is anchored at its own mid grey, as
//a printer's filtration is set so grey prints neutral.
static bool load_paper_curve(const std::filesystem::path& path, PaperCurve& curve)
{
	std::ifstream file(path);
	if(!file) return false;

	curve.log_e.clear();
	curve.density.clear();
	float x, y;
	char comma;
	while(file >> x >> comma >> y)
	{
		//datasheet traces wobble in the toe, a tone curve has to be monotonic
		if(!curve.density.empty()) y = std::max(y, curve.density.back());
		curve.log_e.push_back(x);
		curve.density.push_back(y);
	}
	if(curve.log_e.size() < 2) return false;

	float dmin = curve.density.front();
	for(float& d : curve.density) d -= dmin;

	//mid grey reflectance, 0.18, as a density
	const float grey_density = -log10f(0.18f);
	if(curve.density.back() < grey_density) return false;
	curve.log_e_grey = log_e_at_density(curve, grey_density);
	return true;
}

//The stocks offered, in UI order after the tanh, both printed through their dyes: the
//modern pro paper and cinema print film.
static const char* paper_stock_folders[] = {
	"kodak_endura_premier", "kodak_2383",
};

//What a stock folder needs: all three layer curves, and the dye spectra that turn their
//densities into colour.
static const char* paper_stock_files[] = {
	"density_curve_r.csv", "density_curve_g.csv", "density_curve_b.csv",
	"dye_density_c.csv", "dye_density_m.csv", "dye_density_y.csv",
};

//Loads <dir>/density_curve_{r,g,b}.csv, the dyes are read by stock_lut.hpp.
static bool load_paper_stock(const std::filesystem::path& dir, PaperStock& stock)
{
	const char* curves[3] = {"density_curve_r.csv", "density_curve_g.csv", "density_curve_b.csv"};
	for(int32_t c = 0; c < 3; ++c)
	{
		if(!load_paper_curve(dir / curves[c], stock.channels[c])) return false;
	}
	stock.dir = dir;

	//kodak_endura_premier -> RA5 Kodak Endura Premier
	stock.name = "RA5";
	std::string folder = dir.filename().string();
	bool word_start = true;
	for(char c : folder)
	{
		if(c == '_') { word_start = true; continue; }
		if(word_start) { stock.name += ' '; c = (char)toupper((unsigned char)c); }
		stock.name += c;
		word_start = false;
	}
	return true;
}

//The paper_stock_folders under data_dir, skipping any without the full paper_stock_files.
static std::vector<PaperStock> load_paper_stocks(const std::string& data_dir)
{
	std::vector<PaperStock> stocks;
	for(const char* folder : paper_stock_folders)
	{
		std::filesystem::path dir = std::filesystem::path(data_dir) / folder;
		bool complete = true;
		for(const char* file : paper_stock_files)
			complete = complete && std::filesystem::exists(dir / file);

		PaperStock stock;
		if(complete && load_paper_stock(dir, stock)) stocks.push_back(stock);
		else std::cout << "ERROR::PAPER::STOCK_LOAD_FAILED\n" << dir.string() << std::endl;
	}
	return stocks;
}

//The density a stock layer prints for log in, natural log about mid grey. A brighter
//scene is a thinner negative and so less paper exposure, hence the sign flip. Past the
//datasheet's ends the curve holds at D-max and paper white.
static float stock_density(const PaperCurve& curve, float log_in)
{
	float x = curve.log_e_grey - negative_gamma * log_in / log10_to_ln;
	float d;
	if(x <= curve.log_e.front()) d = curve.density.front();
	else if(x >= curve.log_e.back()) d = curve.density.back();
	else
	{
		size_t hi = std::upper_bound(curve.log_e.begin(), curve.log_e.end(), x) - curve.log_e.begin();
		size_t lo = hi - 1;
		float t = (x - curve.log_e[lo]) / (curve.log_e[hi] - curve.log_e[lo]);
		d = curve.density[lo] + t * (curve.density[hi] - curve.density[lo]);
	}
	return d;
}

//A stock layer as a paper curve, log in and out both natural log about mid grey.
static float stock_curve(const PaperCurve& curve, float log_in)
{
	return -stock_density(curve, log_in) * log10_to_ln - log_grey;
}

//The Lightroom tone curve for a stock. A DCP has one curve for all channels, so this is
//green alone: the stock's tone travels to Lightroom, its shadow tint does not.
static std::vector<float> stock_tone_curve(const PaperStock& stock)
{
	const PaperCurve& green = stock.channels[1];
	return sample_tone_curve([&green](float log_in) { return stock_curve(green, log_in); });
}

//The name carries D-max and the dyes' crossovers and slopes, so profiles at different
//settings stay distinct in Lightroom instead of collapsing onto one another. It is the
//DCP's file name too, so no slashes.
static std::string paper_profile_name(float dmax, glm::vec2 crossover, glm::vec2 slope)
{
	char buffer[96];
	snprintf(buffer, sizeof(buffer), "RA5 (D-max %.1f, %.0fs%.0f %.0fs%.0f)", dmax,
		crossover.x, slope.x, crossover.y, slope.y);
	return buffer;
}

//A profile's LookTable: per node of hue, saturation and value, a hue shift in degrees, a
//saturation scale and a value scale, stored value slowest and saturation fastest. Lightroom
//applies it after exposure, before the tone curve, in linear ProPhoto; the value axis is
//sRGB encoded so the nodes crowd into the shadows. Empty means none.
struct LookTable
{
	uint32_t hues = 0;
	uint32_t sats = 0;
	uint32_t vals = 0;
	std::vector<float> data;
};

//One tag in the profile's IFD, with its value already in file order.
struct DcpEntry
{
	uint16_t tag;
	uint16_t type;
	uint32_t count;
	std::vector<uint8_t> data;
};

static void dcp_append(std::vector<uint8_t>& out, const void* src, size_t size)
{
	const uint8_t* bytes = (const uint8_t*)src;
	out.insert(out.end(), bytes, bytes + size);
}

static void dcp_add_string(std::vector<DcpEntry>& entries, uint16_t tag, const std::string& value)
{
	DcpEntry e = {tag, 2, (uint32_t)value.size() + 1, {}};
	dcp_append(e.data, value.c_str(), value.size() + 1);
	entries.push_back(e);
}

static void dcp_add_short(std::vector<DcpEntry>& entries, uint16_t tag, uint16_t value)
{
	DcpEntry e = {tag, 3, 1, {}};
	dcp_append(e.data, &value, sizeof(value));
	entries.push_back(e);
}

static void dcp_add_long(std::vector<DcpEntry>& entries, uint16_t tag, uint32_t value)
{
	DcpEntry e = {tag, 4, 1, {}};
	dcp_append(e.data, &value, sizeof(value));
	entries.push_back(e);
}

static void dcp_add_longs(std::vector<DcpEntry>& entries, uint16_t tag, const uint32_t* values, uint32_t count)
{
	DcpEntry e = {tag, 4, count, {}};
	dcp_append(e.data, values, count * sizeof(uint32_t));
	entries.push_back(e);
}

static void dcp_add_floats(std::vector<DcpEntry>& entries, uint16_t tag, const std::vector<float>& values)
{
	DcpEntry e = {tag, 11, (uint32_t)values.size(), {}};
	dcp_append(e.data, values.data(), values.size() * sizeof(float));
	entries.push_back(e);
}

static void dcp_add_srationals(std::vector<DcpEntry>& entries, uint16_t tag, const double* values, uint32_t count)
{
	DcpEntry e = {tag, 10, count, {}};
	for(uint32_t i = 0; i < count; ++i)
	{
		int32_t numerator = (int32_t)llround(values[i] * 10000.0);
		int32_t denominator = 10000;
		dcp_append(e.data, &numerator, sizeof(numerator));
		dcp_append(e.data, &denominator, sizeof(denominator));
	}
	entries.push_back(e);
}

//Writes a DNG camera profile holding a tone curve, so Lightroom can apply the paper
//rendering to the linear DNGs instead of its own default. A DCP is a TIFF with magic
//0x4352 and no image data, bound to our files through UniqueCameraModel.
static bool write_dcp(const std::string& path, const std::string& name, const std::vector<float>& curve,
	const glm::mat3& layers_to_rec2020, const LookTable& look)
{
	std::vector<DcpEntry> entries;

	double color_matrix[9];
	profile_color_matrix(color_matrix, layers_to_rec2020);

	//CameraCalibrationSignature is omitted here and in the DNG, a profile only binds
	//to a file when the two signatures match
	dcp_add_string(entries, 50708, "RA5"); //UniqueCameraModel
	dcp_add_srationals(entries, 50721, color_matrix, 9); //ColorMatrix1
	dcp_add_short(entries, 50778, 21); //CalibrationIlluminant1, D65
	dcp_add_string(entries, 50936, name); //ProfileName
	dcp_add_floats(entries, 50940, curve); //ProfileToneCurve
	dcp_add_long(entries, 50941, 0); //ProfileEmbedPolicy, allow copying
	if(!look.data.empty())
	{
		const uint32_t dims[3] = {look.hues, look.sats, look.vals};
		dcp_add_longs(entries, 50981, dims, 3); //ProfileLookTableDims
		dcp_add_floats(entries, 50982, look.data); //ProfileLookTableData
		dcp_add_long(entries, 51108, 1); //ProfileLookTableEncoding, sRGB
	}

	std::sort(entries.begin(), entries.end(),
		[](const DcpEntry& a, const DcpEntry& b) { return a.tag < b.tag; });

	//header, then the IFD, then the values too big to sit inline
	const uint32_t header_size = 8;
	uint32_t ifd_size = 2 + (uint32_t)entries.size() * 12 + 4;
	uint32_t data_offset = header_size + ifd_size;

	std::vector<uint8_t> ifd;
	std::vector<uint8_t> data;
	uint16_t entry_count = (uint16_t)entries.size();
	dcp_append(ifd, &entry_count, sizeof(entry_count));

	for(uint32_t i = 0; i < entries.size(); ++i)
	{
		const DcpEntry& e = entries[i];
		dcp_append(ifd, &e.tag, sizeof(e.tag));
		dcp_append(ifd, &e.type, sizeof(e.type));
		dcp_append(ifd, &e.count, sizeof(e.count));

		if(e.data.size() <= 4)
		{
			uint8_t inline_value[4] = {0, 0, 0, 0};
			memcpy(inline_value, e.data.data(), e.data.size());
			dcp_append(ifd, inline_value, 4);
		}
		else
		{
			uint32_t offset = data_offset + (uint32_t)data.size();
			dcp_append(ifd, &offset, sizeof(offset));
			dcp_append(data, e.data.data(), e.data.size());
			if(data.size() & 1) data.push_back(0); //values start on even offsets
		}
	}
	uint32_t next_ifd = 0;
	dcp_append(ifd, &next_ifd, sizeof(next_ifd));

	std::ofstream file(path, std::ios::binary);
	if(!file)
	{
		std::cout << "ERROR::DCP::OPEN_FAILED\n" << path << std::endl;
		return false;
	}

	const uint16_t byte_order = 0x4949;
	const uint16_t magic = 0x4352; //not 42, this is what marks the file as a profile
	const uint32_t ifd_offset = header_size;
	file.write((const char*)&byte_order, sizeof(byte_order));
	file.write((const char*)&magic, sizeof(magic));
	file.write((const char*)&ifd_offset, sizeof(ifd_offset));
	file.write((const char*)ifd.data(), ifd.size());
	file.write((const char*)data.data(), data.size());
	return file.good();
}

//The profile for the analytic paper curve, the one the app previews.
static bool write_paper_dcp(const std::string& path, const std::string& name, float dmax,
	const glm::mat3& layers_to_rec2020, const LookTable& look)
{
	return write_dcp(path, name, paper_tone_curve(dmax * log10_to_ln), layers_to_rec2020, look);
}

//One profile per stock. They bind to every RA5 DNG like the D-max profile, so a print
//stock can be picked in Lightroom as well as here, each with its own dyes' primaries.
static void write_stock_dcps(const std::vector<PaperStock>& stocks, const std::vector<glm::mat3>& primaries,
	const std::vector<LookTable>& looks, const std::string& out_dir)
{
	for(size_t i = 0; i < stocks.size(); ++i)
		write_dcp(out_dir + "/" + stocks[i].name + ".dcp", stocks[i].name, stock_tone_curve(stocks[i]), primaries[i], looks[i]);
}

//Bit writer for the entropy coded segment, MSB first. Any 0xff byte is followed by a
//stuffed 0x00 so the reader does not take it for a marker.
static void ljpeg_put_bits(std::vector<uint8_t>& out, uint32_t& buffer, int& count, uint32_t bits, int size)
{
	buffer = (buffer << size) | (bits & ((1u << size) - 1u));
	count += size;
	while(count >= 8)
	{
		uint8_t byte = (uint8_t)(buffer >> (count - 8));
		out.push_back(byte);
		if(byte == 0xff) out.push_back(0x00);
		count -= 8;
	}
}

static void ljpeg_put_u16(std::vector<uint8_t>& out, uint32_t value)
{
	out.push_back((uint8_t)(value >> 8));
	out.push_back((uint8_t)(value & 0xff));
}

//Encodes interleaved 16-bit samples as one lossless JPEG (SOF3) frame, the compression DNG
//readers expect for integer data. The lj92 encoder in tiny_dng_writer.h is not used: it
//does not wrap differences at 16 bits, writes extra bits for ssss 16 where the spec writes
//none, and does not limit codes to 16 bits, so full range data comes out corrupt.
//Returns empty when the image does not fit the 16-bit frame header.
static std::vector<uint8_t> ljpeg_encode(const uint16_t* samples, uint32_t width, uint32_t height,
	uint32_t components)
{
	std::vector<uint8_t> out;
	if(width == 0 || height == 0 || width > 65535 || height > 65535 || components > 255)
		return out;

	const int32_t step = (int32_t)components;
	const int32_t stride = (int32_t)(width * components);

	//predictor 6, each sample predicted from its own channel in the interleaved row. The
	//spec falls back to left on the first row and to above in the first column.
	auto difference = [&](uint32_t y, uint32_t x) -> int32_t
	{
		const uint16_t* p = samples + (size_t)y * (size_t)stride + x;
		int32_t predicted;
		if(y == 0 && x < components) predicted = 32768;
		else if(y == 0) predicted = p[-step];
		else if(x < components) predicted = p[-stride];
		else predicted = p[-stride] + ((p[-step] - p[-stride - step]) >> 1);

		//differences are modulo 2^16, folded to [-32768, 32767] so a plain add decodes
		//them whenever the unwrapped difference would have fit
		int32_t d = ((int32_t)*p - predicted) & 0xffff;
		return d >= 32768 ? d - 65536 : d;
	};
	auto magnitude_bits = [](int32_t d) -> int
	{
		int ssss = 0;
		for(uint32_t a = (uint32_t)(d < 0 ? -d : d); a; a >>= 1) ++ssss;
		return ssss;
	};

	//symbol 17 is the reserved one of Annex K.2, it takes the all ones code so no real
	//code is all ones
	uint64_t freq[18] = {};
	freq[17] = 1;
	for(uint32_t y = 0; y < height; ++y)
		for(uint32_t x = 0; x < (uint32_t)stride; ++x)
			++freq[magnitude_bits(difference(y, x))];

	//Huffman code sizes, Annex K.2
	int code_size[18] = {};
	int others[18];
	for(int i = 0; i < 18; ++i) others[i] = -1;
	while(true)
	{
		//least frequent, ties to the larger symbol so the reserved one ends up longest
		int v1 = -1, v2 = -1;
		for(int i = 0; i < 18; ++i)
			if(freq[i] && (v1 < 0 || freq[i] <= freq[v1])) v1 = i;
		for(int i = 0; i < 18; ++i)
			if(freq[i] && i != v1 && (v2 < 0 || freq[i] <= freq[v2])) v2 = i;
		if(v2 < 0) break;

		freq[v1] += freq[v2];
		freq[v2] = 0;
		while(true)
		{
			++code_size[v1];
			if(others[v1] < 0) break;
			v1 = others[v1];
		}
		others[v1] = v2;
		while(true)
		{
			++code_size[v2];
			if(others[v2] < 0) break;
			v2 = others[v2];
		}
	}

	//JPEG caps codes at 16 bits, Annex K.3
	int bits[33] = {};
	for(int i = 0; i < 18; ++i)
		if(code_size[i]) ++bits[code_size[i]];
	for(int i = 32; i > 16; --i)
	{
		while(bits[i] > 0)
		{
			int j = i - 2;
			while(bits[j] == 0) --j;
			bits[i] -= 2;
			bits[i - 1] += 1;
			bits[j + 1] += 2;
			bits[j] -= 1;
		}
	}
	int longest = 16;
	while(bits[longest] == 0) --longest;
	bits[longest] -= 1; //the reserved symbol's code

	std::vector<uint8_t> huffval;
	for(int size = 1; size <= 32; ++size)
		for(int i = 0; i < 17; ++i)
			if(code_size[i] == size) huffval.push_back((uint8_t)i);

	//canonical codes, Annex C
	uint32_t code_of[17] = {};
	int size_of[17] = {};
	uint32_t code = 0;
	size_t k = 0;
	for(int size = 1; size <= 16; ++size)
	{
		for(int n = 0; n < bits[size]; ++n, ++k)
		{
			code_of[huffval[k]] = code++;
			size_of[huffval[k]] = size;
		}
		code <<= 1;
	}

	out.reserve((size_t)stride * height);

	ljpeg_put_u16(out, 0xffd8); //SOI

	ljpeg_put_u16(out, 0xffc3); //SOF3, lossless Huffman
	ljpeg_put_u16(out, 8 + 3 * components);
	out.push_back(16);
	ljpeg_put_u16(out, height);
	ljpeg_put_u16(out, width);
	out.push_back((uint8_t)components);
	for(uint32_t c = 0; c < components; ++c)
	{
		out.push_back((uint8_t)c);
		out.push_back(0x11); //no subsampling
		out.push_back(0); //no quantisation in lossless
	}

	ljpeg_put_u16(out, 0xffc4); //DHT, one DC table shared by every component
	ljpeg_put_u16(out, 2 + 1 + 16 + (uint32_t)huffval.size());
	out.push_back(0x00);
	for(int size = 1; size <= 16; ++size) out.push_back((uint8_t)bits[size]);
	out.insert(out.end(), huffval.begin(), huffval.end());

	ljpeg_put_u16(out, 0xffda); //SOS
	ljpeg_put_u16(out, 6 + 2 * components);
	out.push_back((uint8_t)components);
	for(uint32_t c = 0; c < components; ++c)
	{
		out.push_back((uint8_t)c);
		out.push_back(0x00);
	}
	out.push_back(6); //predictor
	out.push_back(0);
	out.push_back(0); //no point transform

	uint32_t buffer = 0;
	int count = 0;
	for(uint32_t y = 0; y < height; ++y)
	{
		for(uint32_t x = 0; x < (uint32_t)stride; ++x)
		{
			int32_t d = difference(y, x);
			int ssss = magnitude_bits(d);
			ljpeg_put_bits(out, buffer, count, code_of[ssss], size_of[ssss]);

			//negatives go as d - 1 in ssss bits, and 16 carries no bits, it can only be -32768
			if(ssss > 0 && ssss < 16)
				ljpeg_put_bits(out, buffer, count, (uint32_t)(d < 0 ? d - 1 : d), ssss);
		}
	}
	if(count > 0) ljpeg_put_bits(out, buffer, count, 0xff, 8 - count); //pad with ones

	ljpeg_put_u16(out, 0xffd9); //EOI
	return out;
}

//Writes the scene-linear positive as a 16-bit linear DNG. BaselineExposure is fixed, not
//fitted to the image: the shoulder lr_shoulder_inv undoes moves with it, so it has to be
//the one the table was measured at. Three stops, plus the stop the scale carries for the
//0.18 -> 0.09 mid grey difference, clips the file at 16.0 linear, 6.47 stops over mid
//grey. The paper curve is within 0.003 density of its white by then.
//profile_name, tone_curve and look are the embedded profile, and have to be the same set the
//matching DCP is written with: paper_profile_name/paper_tone_curve or a stock's.
static bool write_linear_dng(const std::string& path, const std::vector<glm::vec3>& positive,
    uint32_t width, uint32_t height, const std::string& profile_name, const std::vector<float>& tone_curve,
    const glm::mat3& layers_to_rec2020, const LookTable& look)
{
	double baseline_exposure = 3.0;
	const float scale = 0.0625f;

	std::vector<uint16_t> samples;
	samples.resize(positive.size() * 3);
	for(uint32_t i = 0; i < positive.size(); ++i)
	{
		glm::vec3 color = glm::clamp(positive[i] * scale, 0.0f, 1.0f) * 65535.0f + 0.5f;
		samples[i * 3 + 0] = (uint16_t)color.r;
		samples[i * 3 + 1] = (uint16_t)color.g;
		samples[i * 3 + 2] = (uint16_t)color.b;
	}

	tinydngwriter::DNGImage image;
	image.SetBigEndian(false);

	image.SetDNGVersion(1, 4, 0, 0);
	unsigned char backward_version[4] = {1, 1, 0, 0};
	image.SetTagByte(tinydngwriter::TIFFTAG_DNG_BACKWARD_VERSION, backward_version, 4);
	image.SetUniqueCameraModel("RA5"); //load bearing, the file will not load without it
	image.SetSoftware("RA5");

	image.SetSubfileType(false, false, false); //NewSubfileType = 0, full resolution image
	image.SetImageWidth(width);
	image.SetImageLength(height);
	image.SetRowsPerStrip(height);
	image.SetOrientation(1);

	//mandatory baseline TIFF tags, readers reject the file without them
	image.SetXResolution(1.0);
	image.SetYResolution(1.0);
	image.SetResolutionUnit(tinydngwriter::RESUNIT_NONE);
	image.SetPhotometric(tinydngwriter::PHOTOMETRIC_LINEARRAW);
	image.SetPlanarConfig(tinydngwriter::PLANARCONFIG_CONTIG);
	image.SetCompression(tinydngwriter::COMPRESSION_NEW_JPEG); //lossless, samples are unchanged
	image.SetSamplesPerPixel(3);

	const unsigned short bits_per_sample[3] = {16, 16, 16};
	image.SetBitsPerSample(3, bits_per_sample);

	const unsigned short sample_format[3] = {tinydngwriter::SAMPLEFORMAT_UINT,
		tinydngwriter::SAMPLEFORMAT_UINT, tinydngwriter::SAMPLEFORMAT_UINT};
	image.SetSampleFormat(3, sample_format);

	const unsigned short black_level[3] = {0, 0, 0};
	image.SetBlackLevel(3, black_level);
	const double white_level[3] = {65535.0, 65535.0, 65535.0};
	image.SetWhiteLevelRational(3, white_level);

	double color_matrix[9];
	profile_color_matrix(color_matrix, layers_to_rec2020);

	bool ok = image.SetColorMatrix1(3, color_matrix);
	image.SetCalibrationIlluminant1(21); //D65

	const double identity[9] = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
	ok = image.SetCameraCalibration1(3, identity) && ok;
	const double analog_balance[3] = {1.0, 1.0, 1.0};
	ok = image.SetAnalogBalance(3, analog_balance) && ok;

	//the balance is already baked in, a negative scan has no reference neutral to record
	const double as_shot_neutral[3] = {1.0, 1.0, 1.0};
	ok = image.SetAsShotNeutral(3, as_shot_neutral) && ok;
	ok = image.SetTagSrational(tinydngwriter::TIFFTAG_BASELINE_EXPOSURE, &baseline_exposure, 1) && ok;

	//embedded, so the look travels with the file instead of needing the dcp installed on
	//every machine. the two names bind to each other and have to stay identical
	ok = image.SetTagString(tinydngwriter::TIFFTAG_PROFILE_NAME, profile_name.c_str()) && ok;
	ok = image.SetTagString(tinydngwriter::TIFFTAG_AS_SHOT_PROFILE_NAME, profile_name.c_str()) && ok;
	ok = image.SetTagFloat(tinydngwriter::TIFFTAG_PROFILE_TONE_CURVE,
		tone_curve.data(), (unsigned int)tone_curve.size()) && ok;
	if(!look.data.empty())
	{
		const unsigned int dims[3] = {look.hues, look.sats, look.vals};
		const unsigned int encoding = 1; //sRGB
		ok = image.SetTagLong(50981, dims, 3) && ok; //ProfileLookTableDims
		ok = image.SetTagFloat(50982, look.data.data(), (unsigned int)look.data.size()) && ok; //ProfileLookTableData
		ok = image.SetTagLong(51108, &encoding, 1) && ok; //ProfileLookTableEncoding
	}

	//one strip, one JPEG frame
	std::vector<uint8_t> encoded = ljpeg_encode(samples.data(), width, height, 3);
	if(encoded.empty())
	{
		std::cout << "ERROR::DNG::COMPRESS_FAILED\n" << width << "x" << height << std::endl;
		return false;
	}
	image.SetImageData(encoded.data(), encoded.size());

	if(!ok)
	{
		std::cout << "ERROR::DNG::TAG_FAILED\n" << image.Error() << std::endl;
		return false;
	}

	tinydngwriter::DNGWriter writer(false);
	writer.AddImage(&image); //retains the pointer, image must outlive the write

	std::string err;
	if(!writer.WriteToFile(path.c_str(), &err))
	{
		std::cout << "ERROR::DNG::WRITE_FAILED\n" << err << std::endl;
		return false;
	}
	return true;
}
