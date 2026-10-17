#pragma once
#include "stdafx.hpp"
#include "lut.hpp"
#include "invert.hpp"

//which roll is open, by its folder's name, returns the new index
int32_t pick_roll(const std::vector<std::string>& rolls, int32_t index)
{
	auto name = [&](int32_t i) { return std::filesystem::path(rolls[i]).filename().string(); };
	ImGui::Begin("Image");
	if(ImGui::BeginCombo("Roll", name(index).c_str()))
	{
		for(int32_t i = 0; i < (int32_t)rolls.size(); ++i)
			if(ImGui::Selectable(name(i).c_str(), i == index)) index = i;
		ImGui::EndCombo();
	}
	ImGui::End();
	return index;
}

//previous / next through the files, returns the new index
int32_t browse(const std::vector<std::string>& paths, int32_t index)
{
	const std::string& path = paths[index];
	ImGui::Begin("Image");
	ImGui::Text("%s", path.substr(path.find_last_of("/\\") + 1).c_str());
	if(ImGui::Button("Previous")) index--;
	ImGui::SameLine();
	if(ImGui::Button("Next")) index++;
	ImGui::End();
	return std::clamp(index, 0, (int32_t)paths.size() - 1);
}

void edit_invert(InvertSettings& settings)
{
	ImGui::Begin("Image");
	ImGui::SeparatorText("Invert");
	if(ImGui::Button("Reset"))
	{
		//grey is the roll's, not a setting
		InvertSettings reset;
		reset.grey = settings.grey;
		settings = reset;
	}
	ImGui::SliderFloat("Exposure", &settings.exposure, -3.0f, 3.0f);
	ImGui::SliderFloat("Contrast", &settings.contrast, -1.0f, 1.0f);
	ImGui::SliderFloat("Temp", &settings.temp, -1.5f, 1.5f);
	ImGui::SliderFloat("Tint", &settings.tint, -1.5f, 1.5f);
	ImGui::End();
}

//which of lut.hpp's papers prints, of the silver ones for a B&W roll or the dye ones for
//colour, returns the new index
int32_t pick_paper(int32_t index, bool silver)
{
	ImGui::Begin("Image");
	ImGui::SeparatorText("Paper");
	if(ImGui::BeginCombo("Paper", papers[index].name))
	{
		for(int32_t i = 0; i < paper_count; ++i)
			if((papers[i].silver != nullptr) == silver && ImGui::Selectable(papers[i].name, i == index)) index = i;
		ImGui::EndCombo();
	}
	ImGui::End();
	return index;
}

//which export buttons were clicked this frame: the current image, every image, or every
//paper's profile
struct ExportClicks
{
	bool frame = false;
	bool roll = false;
	bool profiles = false;
};

//done of total is a roll export's progress, total 0 when none is running. The images can't
//export until ready, the roll's grey measured
ExportClicks export_buttons(int32_t done, int32_t total, bool ready)
{
	ExportClicks clicks;
	ImGui::Begin("Image");
	ImGui::SeparatorText("Export");
	ImGui::BeginDisabled(!ready);
	clicks.frame = ImGui::Button("Export DNG");
	ImGui::EndDisabled();
	ImGui::SameLine();
	ImGui::BeginDisabled(total > 0 || !ready);
	clicks.roll = ImGui::Button("Export Roll");
	ImGui::EndDisabled();
	ImGui::SameLine();
	clicks.profiles = ImGui::Button("Write Profiles");
	if(total > 0) ImGui::ProgressBar((float)done / (float)total, ImVec2(-1.0f, 0.0f), (std::to_string(done) + " / " + std::to_string(total)).c_str());
	ImGui::End();
	return clicks;
}
