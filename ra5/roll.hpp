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

//The roll's grey, what the scan reads where the positive is mid grey, so the roll prints at a
//meter's exposure and a white balance both, and the scanner's own exposure, which it picks per
//session and doesn't record, divides out. The darkest and brightest tenth of the thumbnails'
//pixels (by their channels' sum, so the same pixels in each) are left out: the film holder,
//clipped highlights and the rebate aren't picture. The balance is each channel's mean log of
//the rest, then moved until the near neutral pixels average neutral (grey world on them only,
//weighted by their chroma against neutral_chroma), so a roll of forest, desert or tungsten
//light isn't balanced away to grey; the exposure then puts their positive's arithmetic mean at
//grey, as a meter does,
//not the geometric mean, which sits lower the more contrasty the roll (a third of a stop to a
//stop on ours, at film gamma 0.6). The positive is taken at the roll's default film gamma, so
//Film Gamma pivots on this grey. The same under Status M, whose matrix maps a mean of zero
//density to zero. B&W grey. False until the sheet is done.
//how far from neutral a pixel's positive counts, natural log, about a third of a stop
const float neutral_chroma = 0.2f;

bool measure_grey(const ContactSheet& sheet, glm::vec3& out)
{
	std::vector<glm::vec3> logs;
	bool bw = false;
	for(const std::shared_future<Image>& future : sheet.images)
	{
		if(!is_ready(future)) return false;
		const Image& image = future.get();
		bw = image.channels == 1;
		for(size_t i = 0; i < (size_t)image.width * image.height; ++i)
		{
			glm::vec3 pixel;
			for(uint32_t c = 0; c < 3; ++c)
				pixel[c] = logf(std::max((float)image.pixels[i * image.channels + std::min(c, image.channels - 1)], 1.0f) / 65535.0f);
			logs.push_back(pixel);
		}
	}
	if(logs.empty()) return false;

	std::sort(logs.begin(), logs.end(), [](glm::vec3 a, glm::vec3 b) { return a.x + a.y + a.z < b.x + b.y + b.z; });
	size_t lo = logs.size() / 10, hi = logs.size() - lo;
	glm::dvec3 sum(0.0);
	for(size_t i = lo; i < hi; ++i) sum += glm::dvec3(logs[i]);
	glm::vec3 log_grey = glm::vec3(sum / (double)(hi - lo));

	float gamma = default_film_gamma(bw);
	//each pass weighs every pixel by how near neutral its positive is from the balance so far
	for(int32_t pass = 0; pass < 4; ++pass)
	{
		glm::dvec3 chroma_sum(0.0);
		double weight_sum = 0.0;
		for(size_t i = lo; i < hi; ++i)
		{
			glm::vec3 positive = -(logs[i] - log_grey) / gamma;
			glm::vec3 chroma = positive - (positive.x + positive.y + positive.z) / 3.0f;
			double weight = exp(-glm::dot(chroma, chroma) / (2.0f * neutral_chroma * neutral_chroma));
			chroma_sum += weight * glm::dvec3(chroma);
			weight_sum += weight;
		}
		log_grey -= gamma * glm::vec3(chroma_sum / weight_sum);
	}

	double mean = 0.0;
	for(size_t i = lo; i < hi; ++i)
	{
		glm::vec3 positive = glm::exp(-(logs[i] - log_grey) / gamma);
		mean += (positive.x + positive.y + positive.z) / 3.0f;
	}
	mean /= (double)(hi - lo);
	out = glm::exp(log_grey) * powf((float)mean, -gamma);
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
