#pragma once
#include "stdafx.hpp"

//every file in the folder, each taken to be a RAW, sorted so the frames run in order
std::vector<std::string> list_files(const std::string& folder)
{
	std::vector<std::string> paths;
	for(const auto& entry : std::filesystem::directory_iterator(folder))
		if(entry.is_regular_file()) paths.push_back(entry.path().string());
	std::sort(paths.begin(), paths.end());
	return paths;
}

struct Image
{
	uint32_t width = 0;
	uint32_t height = 0;
	uint32_t channels = 0; //1 (B&W) or 3
	std::vector<uint16_t> pixels; //interleaved, full range
};

//linear camera channels, no white balance, no colour matrix, no auto bright: LibRaw only
//demosaics. empty on failure
Image load_raw(const std::string& path)
{
	LibRaw raw;
	raw.imgdata.params.output_bps = 16;
	raw.imgdata.params.use_camera_wb = 0;
	raw.imgdata.params.use_auto_wb = 0;
	raw.imgdata.params.user_mul[0] = 1.0f;
	raw.imgdata.params.user_mul[1] = 1.0f;
	raw.imgdata.params.user_mul[2] = 1.0f;
	raw.imgdata.params.user_mul[3] = 1.0f;
	raw.imgdata.params.user_qual = 3; //AHD demosaic, much faster than DHT
	raw.imgdata.params.no_auto_bright = 1;
	raw.imgdata.params.output_color = 0; //raw
	raw.imgdata.params.gamm[0] = 1.0;
	raw.imgdata.params.gamm[1] = 0.0;

	Image out;
	if(raw.open_file(path.c_str()) != LIBRAW_SUCCESS)
	{
		printf("Failed to open %s\n", path.c_str());
		return out;
	}
	if(raw.unpack() != LIBRAW_SUCCESS)
	{
		printf("Failed to unpack %s\n", path.c_str());
		return out;
	}
	if(raw.dcraw_process() != LIBRAW_SUCCESS)
	{
		printf("Failed to process %s\n", path.c_str());
		return out;
	}

	int errcode;
	libraw_processed_image_t* image = raw.dcraw_make_mem_image(&errcode);
	if(!image) return out;

	out.width = image->width;
	out.height = image->height;
	out.channels = image->colors == 1 ? 1 : 3;
	const uint16_t* data = (const uint16_t*)image->data;

	if(image->colors == out.channels)
	{
		out.pixels.assign(data, data + out.width * out.height * out.channels);
	}
	else //R, G, B (drop G2)
	{
		out.pixels.resize(out.width * out.height * 3);
		for(uint32_t i = 0; i < out.width * out.height; ++i)
			for(uint32_t c = 0; c < 3; ++c)
				out.pixels[i * 3 + c] = data[i * image->colors + c];
	}

	LibRaw::dcraw_clear_mem(image);
	return out;
}

//A box filtered copy no longer than long_edge on either side, averaged in linear.
Image downsample(const Image& image, uint32_t long_edge)
{
	uint32_t factor = std::max(1u, (std::max(image.width, image.height) + long_edge - 1) / long_edge);
	Image out;
	out.width = image.width / factor;
	out.height = image.height / factor;
	out.channels = image.channels;
	out.pixels.resize(out.width * out.height * out.channels);
	for(uint32_t y = 0; y < out.height; ++y)
		for(uint32_t x = 0; x < out.width; ++x)
			for(uint32_t c = 0; c < out.channels; ++c)
			{
				uint64_t sum = 0;
				for(uint32_t j = 0; j < factor; ++j)
					for(uint32_t i = 0; i < factor; ++i)
						sum += image.pixels[((y * factor + j) * image.width + x * factor + i) * image.channels + c];
				out.pixels[(y * out.width + x) * out.channels + c] = (uint16_t)(sum / (factor * factor));
			}
	return out;
}

//Decoded images by index, each decoding on its own thread.
using ImageCache = std::map<int32_t, std::shared_future<Image>>;

bool is_ready(const std::shared_future<Image>& image)
{
	return image.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

//How far prefetch reaches either side of the current image.
const int32_t prefetch_reach = 2;

//Keeps index and its neighbours decoding or decoded, all at once, so stepping through finds
//the next one waiting. Finished ones out of reach are dropped, ones still decoding are left to
//finish: the last future of a std::async blocks until it's done.
void prefetch(ImageCache& cache, const std::vector<std::string>& paths, int32_t index)
{
	for(auto it = cache.begin(); it != cache.end();)
	{
		if(std::abs(it->first - index) > prefetch_reach && is_ready(it->second)) it = cache.erase(it);
		else ++it;
	}
	//nearest first, so the threads start on the likeliest next image
	for(int32_t step = 0; step <= prefetch_reach; ++step)
		for(int32_t i : {index + step, index - step})
			if(i >= 0 && i < (int32_t)paths.size() && !cache.count(i))
				cache[i] = std::async(std::launch::async, load_raw, paths[i]).share();
}
