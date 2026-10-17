#pragma once
#include "stdafx.hpp"
#include "raw.hpp"
#include "contact_sheet.hpp"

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
};

void open_roll(Roll& roll, const std::string& folder)
{
	roll.paths = list_files(folder);
	start_contact_sheet(roll.sheet, roll.paths);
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
}
