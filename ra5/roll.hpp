#pragma once
#include "stdafx.hpp"
#include "raw.hpp"
#include "contact_sheet.hpp"
#include "invert.hpp"

//A roll is a folder under ./input, its files the frames. One is open at a time: its files,
//their prefetched decodes and its contact sheet.

//the folders under folder with any files in, sorted
std::vector<std::string> list_rolls(const std::string& folder)
{
	std::vector<std::string> rolls;
	for(const auto& entry : std::filesystem::directory_iterator(folder))
		if(entry.is_directory() && !list_files(entry.path().string()).empty())
			rolls.push_back(entry.path().string());
	std::sort(rolls.begin(), rolls.end());
	return rolls;
}

struct Roll
{
	std::vector<std::string> paths;
	ImageCache images;
	ContactSheet sheet;
	std::vector<Thumbnail> thumbnails;
	glm::vec3 grey = default_grey; //see measure_grey
	bool measured = false;
	uint32_t channels = 0; //1 for a B&W roll scanned in grey, 3 for colour, 0 until a frame decodes
};

void open_roll(Roll& roll, const std::string& folder)
{
	roll.paths = list_files(folder);
	start_contact_sheet(roll.sheet, roll.paths);
}

//The roll's grey, what the scan reads where the positive is mid grey: the roll's average, per
//channel, the mean log of every thumbnail's pixels, so the roll on average prints grey, which
//is its exposure and white balance both, and the scanner's own exposure, which it picks per
//session and doesn't record, divides out. The darkest and brightest tenth of each channel
//are left out: the film holder, clipped highlights and the rebate aren't picture. The same
//under Status M, whose matrix maps a mean of zero density to zero. B&W grey. False until the
//sheet is done.
bool measure_grey(const ContactSheet& sheet, glm::vec3& out)
{
	std::vector<float> logs[3];
	for(const std::shared_future<Image>& future : sheet.images)
	{
		if(!is_ready(future)) return false;
		const Image& image = future.get();
		for(size_t i = 0; i < (size_t)image.width * image.height; ++i)
			for(uint32_t c = 0; c < 3; ++c)
				logs[c].push_back(logf(std::max((float)image.pixels[i * image.channels + std::min(c, image.channels - 1)], 1.0f) / 65535.0f));
	}
	if(logs[0].empty()) return false;

	for(uint32_t c = 0; c < 3; ++c)
	{
		std::vector<float>& values = logs[c];
		std::sort(values.begin(), values.end());
		size_t lo = values.size() / 10, hi = values.size() - lo;
		double sum = 0.0;
		for(size_t i = lo; i < hi; ++i) sum += values[i];
		out[c] = expf((float)(sum / (double)(hi - lo)));
	}
	return true;
}

//Measures the roll's grey once the sheet allows.
void update_grey(Roll& roll)
{
	if(!roll.measured) roll.measured = measure_grey(roll.sheet, roll.grey);
}

//Whether the roll is B&W or colour, off whichever of its frames decodes first, the sheet's or
//the prefetch's.
void update_channels(Roll& roll)
{
	auto check = [&roll](const std::shared_future<Image>& image)
	{
		if(!roll.channels && image.valid() && is_ready(image) && !image.get().pixels.empty())
			roll.channels = image.get().channels;
	};
	for(const std::shared_future<Image>& image : roll.sheet.images) check(image);
	for(const auto& entry : roll.images) check(entry.second);
}

//Waits for the decodes underway, the sheet's and the prefetch's, before the files go.
void close_roll(Roll& roll)
{
	stop_contact_sheet(roll.sheet);
	roll.sheet.promises.clear();
	roll.sheet.images.clear();
	roll.sheet.workers.clear();
	roll.sheet.next = 0;
	for(Thumbnail& thumbnail : roll.thumbnails) delete_thumbnail(thumbnail);
	roll.thumbnails.clear();
	roll.images.clear();
	roll.paths.clear();
	roll.grey = default_grey;
	roll.measured = false;
	roll.channels = 0;
}
