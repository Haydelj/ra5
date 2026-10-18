#pragma once
#include "stdafx.hpp"
#include "profile.hpp"
#include "raw.hpp"
#include "invert.hpp"

#define TINY_DNG_WRITER_IMPLEMENTATION
#include "tiny_dng_writer.h"

//The positive as a linear DNG, with the paper's profile embedded so the print travels with
//the file.

//Bit writer for the entropy coded segment, MSB first. Any 0xff byte is followed by a
//stuffed 0x00 so the reader does not take it for a marker.
void ljpeg_put_bits(std::vector<uint8_t>& out, uint32_t& buffer, int& count, uint32_t bits, int size)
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

void ljpeg_put_u16(std::vector<uint8_t>& out, uint32_t value)
{
	out.push_back((uint8_t)(value >> 8));
	out.push_back((uint8_t)(value & 0xff));
}

//Encodes interleaved 16-bit samples as one lossless JPEG (SOF3) frame, the compression DNG
//readers expect for integer data. The lj92 encoder in tiny_dng_writer.h is not used: it
//does not wrap differences at 16 bits, writes extra bits for ssss 16 where the spec writes
//none, and does not limit codes to 16 bits, so full range data comes out corrupt.
//Returns empty when the image does not fit the 16-bit frame header.
std::vector<uint8_t> ljpeg_encode(const uint16_t* samples, uint32_t width, uint32_t height,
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


//Writes a profile's tags into the DNG, through the same values a DCP is written from.
bool embed_profile(tinydngwriter::DNGImage& image, const std::vector<ProfileTag>& profile)
{
	bool ok = true;
	for(const ProfileTag& t : profile)
	{
		std::vector<double> values = t.values;
		if(t.type == 2) ok = image.SetTagString(t.tag, t.text.c_str()) && ok;
		else if(t.type == 3)
		{
			std::vector<unsigned short> shorts(values.begin(), values.end());
			ok = image.SetTagShort(t.tag, shorts.data(), (unsigned int)shorts.size()) && ok;
		}
		else if(t.type == 4)
		{
			std::vector<unsigned int> longs(values.begin(), values.end());
			ok = image.SetTagLong(t.tag, longs.data(), (unsigned int)longs.size()) && ok;
		}
		else if(t.type == 10) ok = image.SetTagSrational(t.tag, values.data(), (unsigned int)values.size()) && ok;
		else if(t.type == 11)
		{
			std::vector<float> floats(values.begin(), values.end());
			ok = image.SetTagFloat(t.tag, floats.data(), (unsigned int)floats.size()) && ok;
		}
		else ok = false;
	}
	return ok;
}

//BaselineExposure is fixed rather than fitted to the image: the profile's tone curve undoes
//Lightroom's highlight shoulder, which was measured at +3. Three stops plus the one the scale
//carries (Lightroom's mid grey is 0.09 against our 0.18) clip the file at 16.0 linear, 6.47
//stops over mid grey.
const double dng_baseline_exposure = 3.0;
const float dng_scale = 1.0f / 16.0f;

//The negative inverted to the DNG's samples, the positive at dng_scale, RGB interleaved. Each
//channel of the inversion only reads its own, and the scan is 16 bit, so it's a table per
//channel of every possible input, filled by invert itself, then a lookup per sample.
std::vector<uint16_t> positive_samples(const Image& image, const InvertSettings& settings)
{
	std::vector<glm::u16vec3> table(65536);
	for(uint32_t v = 0; v < 65536; ++v)
	{
		//as the GPU reads it, 16 bit normalised
		glm::vec3 positive = invert(glm::vec3((float)v / 65535.0f), settings);
		table[v] = glm::u16vec3(glm::clamp(positive * dng_scale, 0.0f, 1.0f) * 65535.0f + 0.5f);
	}

	size_t count = (size_t)image.width * image.height;
	std::vector<uint16_t> samples(count * 3);
	for(size_t i = 0; i < count; ++i)
	{
		//B&W is grey in all three, its grey measured grey too
		const uint16_t* p = &image.pixels[i * image.channels];
		for(uint32_t c = 0; c < 3; ++c)
			samples[i * 3 + c] = table[p[image.channels == 3 ? c : 0]][c];
	}
	return samples;
}

//The profile's matrices declare the channels linear ProPhoto (see profile.hpp), and the
//neutral is (1, 1, 1) so grey stays grey. White balance in Lightroom is then plain channel
//gains, a filter pack, like Temp and Tint here.
bool write_dng(const std::string& path, const std::vector<uint16_t>& samples, uint32_t width, uint32_t height,
	const std::vector<ProfileTag>& profile)
{
	double baseline_exposure = dng_baseline_exposure;

	//one strip, one JPEG frame
	std::vector<uint8_t> encoded = ljpeg_encode(samples.data(), width, height, 3);
	if(encoded.empty())
	{
		printf("Failed to compress %s (%ux%u)\n", path.c_str(), width, height);
		return false;
	}

	tinydngwriter::DNGImage image;
	image.SetBigEndian(false);
	image.SetDNGVersion(1, 4, 0, 0);
	unsigned char backward_version[4] = {1, 1, 0, 0};
	image.SetTagByte(tinydngwriter::TIFFTAG_DNG_BACKWARD_VERSION, backward_version, 4);
	image.SetSoftware("RA5");

	image.SetSubfileType(false, false, false); //full resolution image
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

	//the profile carries UniqueCameraModel, the file won't load without it
	bool ok = embed_profile(image, profile);
	ok = image.SetTagString(50934, find_tag(profile, 50936)->text.c_str()) && ok; //AsShotProfileName
	const double identity[9] = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
	ok = image.SetCameraCalibration1(3, identity) && ok;
	const double analog_balance[3] = {1.0, 1.0, 1.0};
	ok = image.SetAnalogBalance(3, analog_balance) && ok;
	//the balance is baked in, a negative scan has no reference neutral to record
	const double as_shot_neutral[3] = {1.0, 1.0, 1.0};
	ok = image.SetAsShotNeutral(3, as_shot_neutral) && ok;
	ok = image.SetTagSrational(tinydngwriter::TIFFTAG_BASELINE_EXPOSURE, &baseline_exposure, 1) && ok;

	//tells raw readers the data needs no more noise reduction, 1 being the full amount
	double noise_reduction_applied = 1.0;
	ok = image.SetTagRational(50935, &noise_reduction_applied, 1) && ok; //NoiseReductionApplied

	//develop settings Lightroom reads on import: noise reduction off, so the film's grain comes
	//through as scanned
	//without a ProcessVersion Lightroom reads them as the 2003 process and flags them legacy;
	//15.4 is Process Version 6, the current one
	std::string xmp =
		"<x:xmpmeta xmlns:x=\"adobe:ns:meta/\">"
		"<rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">"
		"<rdf:Description rdf:about=\"\" xmlns:crs=\"http://ns.adobe.com/camera-raw-settings/1.0/\""
		" crs:ProcessVersion=\"15.4\" crs:HasSettings=\"True\" crs:LuminanceSmoothing=\"0\" crs:ColorNoiseReduction=\"0\"/>"
		"</rdf:RDF></x:xmpmeta>";
	ok = image.SetTagByte(700, (unsigned char*)xmp.data(), (unsigned int)xmp.size()) && ok; //XMP
	ok = image.SetImageData(encoded.data(), encoded.size()) && ok;
	if(!ok)
	{
		printf("Failed to tag %s: %s\n", path.c_str(), image.Error().c_str());
		return false;
	}

	tinydngwriter::DNGWriter writer(false);
	writer.AddImage(&image); //keeps the pointer, image has to outlive the write
	std::string err;
	if(!writer.WriteToFile(path.c_str(), &err))
	{
		printf("Failed to write %s: %s\n", path.c_str(), err.c_str());
		return false;
	}
	return true;
}

//./output/<the input's roll>/<the input's name>.dng, making the roll's folder
std::string export_path(const std::string& input)
{
	std::filesystem::path in(input);
	std::filesystem::path folder = std::filesystem::path("./output") / in.parent_path().filename();
	std::filesystem::create_directories(folder);
	return (folder / (in.stem().string() + ".dng")).string();
}

//The negative inverted at settings and printed through paper, written under input's name in
//./output, RA5 Scan at scan and RA5 Paper at ra5. No GL, so it can run on any thread.
bool export_dng(const Image& negative, const std::string& input, const InvertSettings& settings, const Paper& paper,
	const ScanSettings& scan, const RA5Settings& ra5)
{
	PaperModel model;
	if(negative.pixels.empty() || !load_paper(paper, scan, ra5, model)) return false;
	return write_dng(export_path(input), positive_samples(negative, settings), negative.width, negative.height,
		build_profile(paper, model));
}

//Every file of a roll exported in the background at the settings and paper it started with,
// so the sliders can move on meanwhile. Each worker decodes, inverts and writes a whole
//frame, no GL. One per core but one, left for the UI: a decode is single threaded, so this is
//what keeps them all busy. A 16 MP scan peaks around 350 MB in flight.
uint32_t roll_workers()
{
	//0 when it can't tell
	return std::max(2u, std::thread::hardware_concurrency()) - 1;
}

struct RollExport
{
	std::atomic<int32_t> next{0}; //the next file a worker takes, past the end once stopped
	std::atomic<int32_t> done{0};
	int32_t total = 0;
	std::vector<std::thread> workers;
};

//Does nothing if one is already running.
void start_roll_export(RollExport& roll, const std::vector<std::string>& paths, const InvertSettings& settings,
	const Paper& paper, const ScanSettings& scan, const RA5Settings& ra5)
{
	PaperModel model;
	if(!roll.workers.empty() || !load_paper(paper, scan, ra5, model)) return;
	//every frame carries the same profile, built once
	auto profile = std::make_shared<const std::vector<ProfileTag>>(build_profile(paper, model));
	roll.next = 0;
	roll.done = 0;
	roll.total = (int32_t)paths.size();
	uint32_t workers = std::min(roll_workers(), (uint32_t)paths.size());
	for(uint32_t w = 0; w < workers; ++w)
	{
		roll.workers.emplace_back([&roll, paths, settings, profile]()
		{
			for(int32_t i = roll.next++; i < (int32_t)paths.size(); i = roll.next++)
			{
				Image negative = load_raw(paths[i]);
				if(!negative.pixels.empty())
					write_dng(export_path(paths[i]), positive_samples(negative, settings), negative.width, negative.height, *profile);
				++roll.done;
			}
		});
	}
}

bool roll_running(const RollExport& roll)
{
	return !roll.workers.empty();
}

//Joins the workers once every frame is written, call each frame.
void finish_roll_export(RollExport& roll)
{
	if(!roll.workers.empty() && roll.done == roll.total)
	{
		for(std::thread& worker : roll.workers) worker.join();
		roll.workers.clear();
	}
}

//Lets the frames underway finish, takes no more.
void stop_roll_export(RollExport& roll)
{
	roll.next = roll.total;
	for(std::thread& worker : roll.workers) worker.join();
	roll.workers.clear();
}

//Writes a profile as a standalone DCP: a TIFF with magic 0x4352 and no image, the same tags
//the DNG embeds, the same encodings. Rationals go through the DNG writer's own conversion so
//the two carry identical values.
bool write_dcp(const std::string& path, const std::vector<ProfileTag>& profile)
{
	struct Entry
	{
		uint16_t tag;
		uint16_t type;
		uint32_t count;
		std::vector<uint8_t> data;
	};
	auto append = [](std::vector<uint8_t>& out, const void* src, size_t size)
	{
		const uint8_t* bytes = (const uint8_t*)src;
		out.insert(out.end(), bytes, bytes + size);
	};

	std::vector<Entry> entries;
	for(const ProfileTag& t : profile)
	{
		Entry e = {t.tag, t.type, (uint32_t)t.values.size(), {}};
		if(t.type == 2)
		{
			e.count = (uint32_t)t.text.size() + 1;
			append(e.data, t.text.c_str(), t.text.size() + 1);
		}
		for(double v : t.values)
		{
			if(t.type == 3) { uint16_t x = (uint16_t)v; append(e.data, &x, sizeof(x)); }
			else if(t.type == 4) { uint32_t x = (uint32_t)v; append(e.data, &x, sizeof(x)); }
			else if(t.type == 11) { float x = (float)v; append(e.data, &x, sizeof(x)); }
			else if(t.type == 10)
			{
				double numerator, denominator;
				if(tinydngwriter::DoubleToRational(v, &numerator, &denominator) != 0) return false;
				int32_t x[2] = {(int32_t)numerator, (int32_t)denominator};
				append(e.data, x, sizeof(x));
			}
		}
		entries.push_back(e);
	}
	std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.tag < b.tag; });

	//header, then the IFD, then the values too big to sit inline
	const uint32_t header_size = 8;
	uint32_t data_offset = header_size + 2 + (uint32_t)entries.size() * 12 + 4;
	std::vector<uint8_t> ifd, data;
	uint16_t entry_count = (uint16_t)entries.size();
	append(ifd, &entry_count, sizeof(entry_count));
	for(const Entry& e : entries)
	{
		append(ifd, &e.tag, sizeof(e.tag));
		append(ifd, &e.type, sizeof(e.type));
		append(ifd, &e.count, sizeof(e.count));
		if(e.data.size() <= 4)
		{
			uint8_t inline_value[4] = {0, 0, 0, 0};
			memcpy(inline_value, e.data.data(), e.data.size());
			append(ifd, inline_value, 4);
		}
		else
		{
			uint32_t offset = data_offset + (uint32_t)data.size();
			append(ifd, &offset, sizeof(offset));
			append(data, e.data.data(), e.data.size());
			if(data.size() & 1) data.push_back(0); //values start on even offsets
		}
	}
	uint32_t next_ifd = 0;
	append(ifd, &next_ifd, sizeof(next_ifd));

	std::ofstream file(path, std::ios::binary);
	if(!file)
	{
		printf("Failed to write %s\n", path.c_str());
		return false;
	}
	const uint16_t byte_order = 0x4949; //little endian
	const uint16_t magic = 0x4352; //not 42, this is what marks the file as a profile
	file.write((const char*)&byte_order, sizeof(byte_order));
	file.write((const char*)&magic, sizeof(magic));
	file.write((const char*)&header_size, sizeof(header_size));
	file.write((const char*)ifd.data(), ifd.size());
	file.write((const char*)data.data(), data.size());
	return file.good();
}

//Every paper's DCP into ./output, named as the profile, the RA5 Scans' at scans (one per paper),
//RA5 Paper's at ra5. Imported into Lightroom, any exported DNG can switch between them.
void write_profiles(const ScanSettings* scans, const RA5Settings& ra5)
{
	for(int32_t i = 0; i < paper_count; ++i)
	{
		const Paper& paper = papers[i];
		PaperModel model;
		if(!load_paper(paper, scans[i], ra5, model)) continue;
		write_dcp("./output/" + profile_name(paper, model) + ".dcp", build_profile(paper, model));
	}
}
