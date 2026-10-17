#pragma once
#include "stdafx.hpp"
#include "shader.hpp"
#include "window.hpp"
#include "raw.hpp"

//Every file in input/ as a small print, to pick from. The thumbnails decode in the background,
//and print through the same invert and paper as the main image, so they follow the settings.

//How long a thumbnail's long edge is, in pixels.
const uint32_t thumbnail_size = 256;

//Background decoders: every hardware thread but the main one and the prefetch's (the current
//image and prefetch_reach either side), so the image being looked at never waits behind a
//thumbnail. At least one, and at most 8: each holds a full decode, about 300 MB for a 16 MP
//scan, while it works
uint32_t contact_sheet_workers()
{
	//0 when it can't tell
	uint32_t threads = std::thread::hardware_concurrency();
	uint32_t reserved = 1 + 2 * prefetch_reach + 1;
	return std::clamp(threads > reserved ? threads - reserved : 1u, 1u, 8u);
}

//The thumbnails' decoding, each file's result landing in its promise.
struct ContactSheet
{
	std::vector<std::promise<Image>> promises;
	std::vector<std::shared_future<Image>> images;
	std::atomic<int32_t> next{0}; //the next file a worker takes, past the end once stopped
	std::vector<std::thread> workers;
};

void start_contact_sheet(ContactSheet& sheet, const std::vector<std::string>& paths)
{
	sheet.promises.resize(paths.size());
	for(std::promise<Image>& promise : sheet.promises)
		sheet.images.push_back(promise.get_future().share());

	for(uint32_t w = 0, count = contact_sheet_workers(); w < count; ++w)
	{
		sheet.workers.emplace_back([&sheet, &paths]()
		{
			for(int32_t i = sheet.next++; i < (int32_t)paths.size(); i = sheet.next++)
				sheet.promises[i].set_value(downsample(load_raw(paths[i]), thumbnail_size));
		});
	}
}

//Lets the decodes underway finish, takes no more.
void stop_contact_sheet(ContactSheet& sheet)
{
	sheet.next = (int32_t)sheet.promises.size();
	for(std::thread& worker : sheet.workers) worker.join();
}

//A thumbnail on the GPU, the negative and its print.
struct Thumbnail
{
	Texture negative, print;
	uint32_t print_fbo = 0;
};

Thumbnail upload_thumbnail(const Image& image)
{
	Thumbnail out;
	out.negative = create_texture_16(image.width, image.height, image.channels, image.pixels.data());
	//display encoded already, what ImGui draws as is
	out.print = create_texture(image.width, image.height, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	out.print_fbo = create_framebuffer(out.print);
	//printed into every frame, its mipmaps would go stale. Drawn near its own size anyway
	glBindTexture(GL_TEXTURE_2D, out.print.id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	return out;
}

void delete_thumbnail(Thumbnail& thumbnail)
{
	delete_texture(thumbnail.negative);
	delete_texture(thumbnail.print);
	glDeleteFramebuffers(1, &thumbnail.print_fbo);
	thumbnail = Thumbnail();
}

//Uploads the thumbnails that have finished decoding, then prints them all. thumbnails is
//indexed like the sheet, an empty one not decoded yet.
void print_thumbnails(ContactSheet& sheet, std::vector<Thumbnail>& thumbnails, uint32_t display, uint32_t tri,
	uint32_t paper)
{
	thumbnails.resize(sheet.images.size());
	for(size_t i = 0; i < thumbnails.size(); ++i)
	{
		Thumbnail& thumbnail = thumbnails[i];
		if(!thumbnail.negative.id && is_ready(sheet.images[i]) && !sheet.images[i].get().pixels.empty())
			thumbnail = upload_thumbnail(sheet.images[i].get());
		if(!thumbnail.negative.id) continue;

		print(display, tri, thumbnail.negative, paper, thumbnail.print_fbo, thumbnail.print.width, thumbnail.print.height, 1.0f);
	}
}

//The sheet as a grid, a placeholder for each thumbnail still decoding, the current image
//outlined. Returns the index clicked, or index.
int32_t pick_from_sheet(const std::vector<Thumbnail>& thumbnails, int32_t index)
{
	const float cell = 160.0f;
	ImGui::Begin("Contact Sheet");
	ImGuiStyle& style = ImGui::GetStyle();
	int32_t columns = std::max(1, (int32_t)((ImGui::GetContentRegionAvail().x + style.ItemSpacing.x) / (cell + style.ItemSpacing.x)));
	for(int32_t i = 0; i < (int32_t)thumbnails.size(); ++i)
	{
		if(i % columns) ImGui::SameLine();
		ImGui::PushID(i);
		const Thumbnail& thumbnail = thumbnails[i];
		ImVec2 size(cell, cell * 2.0f / 3.0f);
		if(thumbnail.print.id)
		{
			//at the thumbnail's own aspect
			float aspect = (float)thumbnail.print.height / (float)thumbnail.print.width;
			size.y = cell * aspect;
			//GL's rows run bottom up, ImGui's top down
			if(ImGui::ImageButton("thumbnail", (ImTextureID)(intptr_t)thumbnail.print.id, size, ImVec2(0, 1), ImVec2(1, 0)))
				index = i;
		}
		else
		{
			ImGui::Button("...", ImVec2(size.x + 2.0f * style.FramePadding.x, size.y + 2.0f * style.FramePadding.y));
		}
		if(i == index)
		{
			ImVec2 lo = ImGui::GetItemRectMin(), hi = ImGui::GetItemRectMax();
			ImGui::GetWindowDrawList()->AddRect(lo, hi, IM_COL32(255, 255, 255, 255), 0.0f, 0, 2.0f);
		}
		ImGui::PopID();
	}
	ImGui::End();
	return index;
}
