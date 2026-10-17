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
	if(ImGui::Button("Reset")) settings = InvertSettings();
	ImGui::SliderFloat("Exposure", &settings.exposure, -3.0f, 3.0f);
	ImGui::SliderFloat("Contrast", &settings.contrast, -1.0f, 1.0f);
	ImGui::SliderFloat("Temp", &settings.temp, -1.5f, 1.5f);
	ImGui::SliderFloat("Tint", &settings.tint, -1.5f, 1.5f);
	ImGui::End();
}

//which of lut.hpp's papers prints, returns the new index. With RA5's analytic paper picked,
//show_ra5 toggles its window
int32_t pick_paper(int32_t index, bool& show_ra5)
{
	ImGui::Begin("Image");
	ImGui::SeparatorText("Paper");
	if(ImGui::BeginCombo("Paper", papers[index].name))
	{
		for(int32_t i = 0; i < paper_count; ++i)
			if(ImGui::Selectable(papers[i].name, i == index)) index = i;
		ImGui::EndCombo();
	}
	if(!papers[index].folder) ImGui::Checkbox("Show RA5 Paper", &show_ra5);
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

//done of total is a roll export's progress, total 0 when none is running
ExportClicks export_buttons(int32_t done, int32_t total)
{
	ExportClicks clicks;
	ImGui::Begin("Image");
	ImGui::SeparatorText("Export");
	clicks.frame = ImGui::Button("Export DNG");
	ImGui::SameLine();
	ImGui::BeginDisabled(total > 0);
	clicks.roll = ImGui::Button("Export Roll");
	ImGui::EndDisabled();
	ImGui::SameLine();
	clicks.profiles = ImGui::Button("Write Profiles");
	if(total > 0) ImGui::ProgressBar((float)done / (float)total, ImVec2(-1.0f, 0.0f), (std::to_string(done) + " / " + std::to_string(total)).c_str());
	ImGui::End();
	return clicks;
}

//RA5's analytic paper: D-max, gamma, the dyes' crossovers and slopes, and what they make, the
//transfer curve and the dye spectra. reference is a stock's dyes drawn faint behind RA5's,
//or null.
//open is the window's close button.
void edit_ra5(RA5Settings& settings, const Dyes* reference, bool& open)
{
	ImGui::Begin("RA5 Paper", &open);
	if(ImGui::Button("Reset")) settings = RA5Settings();
	//per layer, cyan magenta yellow
	ImGui::SliderFloat3("D-max", &settings.dmax.x, 1.6f, 4.0f, "%.2f");
	ImGui::SliderFloat("Gamma", &settings.gamma, 1.0f, 3.0f, "%.2f");
	ImGui::SliderFloat("Y/M Crossover", &settings.crossover.x, 440.0f, 540.0f, "%.0f nm");
	//log, a slope matters by its ratio
	ImGui::SliderFloat("Y/M Slope", &settings.slope.x, 8.0f, 256.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("M/C Crossover", &settings.crossover.y, 550.0f, 650.0f, "%.0f nm");
	ImGui::SliderFloat("M/C Slope", &settings.slope.y, 8.0f, 256.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("Blue Side Absorption", &settings.side.x, 0.0f, 0.2f, "%.2f");
	ImGui::SliderFloat("Cyan Side Absorption", &settings.side.y, 0.0f, 0.2f, "%.2f");
	//the formats only round what's drawn, snapped so what's shown is what prints
	settings.dmax = glm::round(settings.dmax * 100.0f) * 0.01f;
	settings.gamma = roundf(settings.gamma * 100.0f) * 0.01f;
	settings.crossover = glm::round(settings.crossover);
	settings.slope = glm::round(settings.slope);
	settings.side = glm::round(settings.side * 100.0f) * 0.01f;

	ImDrawList* draw = ImGui::GetWindowDrawList();
	const ImU32 background = IM_COL32(24, 24, 24, 255);
	const ImU32 grid = IM_COL32(48, 48, 48, 255);
	const ImU32 axis = IM_COL32(96, 96, 96, 255);

	//the transfer curve, print density against scene stops from mid grey, shadows on the left
	ImGui::SeparatorText("Transfer Curve");
	{
		const float stops_lo = -6.0f, stops_hi = 6.0f;
		const float top = 4.0f; //the slider's most, so D-max moves visibly
		ImVec2 size(ImGui::GetContentRegionAvail().x, 140.0f);
		ImVec2 origin = ImGui::GetCursorScreenPos();
		ImGui::Dummy(size);
		auto to_screen = [&](float stops, float density)
		{
			return ImVec2(origin.x + (stops - stops_lo) / (stops_hi - stops_lo) * size.x,
				origin.y + (1.0f - density / top) * size.y);
		};

		draw->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), background);
		for(float stops = stops_lo + 2.0f; stops < stops_hi; stops += 2.0f)
			draw->AddLine(to_screen(stops, 0.0f), to_screen(stops, top), grid);
		draw->AddLine(to_screen(0.0f, 0.0f), to_screen(0.0f, top), axis);
		draw->AddLine(to_screen(stops_lo, -log10f(0.18f)), to_screen(stops_hi, -log10f(0.18f)), axis);

		//a curve per layer, in its dye's colour
		const ImU32 colors[3] = {IM_COL32(60, 210, 230, 255), IM_COL32(225, 70, 200, 255), IM_COL32(235, 215, 60, 255)};
		const int32_t point_count = 128;
		for(int32_t k = 0; k < 3; ++k)
		{
			ImVec2 points[point_count];
			for(int32_t i = 0; i < point_count; ++i)
			{
				float stops = stops_lo + (stops_hi - stops_lo) * (float)i / (float)(point_count - 1);
				//through the negative, a brighter scene is less light on the paper
				float log_e = -film_gamma * stops * log10f(2.0f);
				points[i] = to_screen(stops, ra5_density(settings, log_e)[k]);
			}
			draw->AddPolyline(points, point_count, colors[k], 0, 1.5f);
		}
	}

	//the dyes, density against wavelength 380 to 780 nm, each scaled to peak at 1. Where they
	//overlap is the crosstalk
	ImGui::SeparatorText("Dyes");
	{
		ImVec2 size(ImGui::GetContentRegionAvail().x, 110.0f);
		ImVec2 origin = ImGui::GetCursorScreenPos();
		ImGui::Dummy(size);
		auto to_screen = [&](int32_t i, float density)
		{
			return ImVec2(origin.x + (float)i / (float)(spectral_count - 1) * size.x,
				origin.y + (1.0f - density / 1.05f) * size.y);
		};

		draw->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), background);
		//every 50 nm from 400
		for(int32_t i = (400 - spectral_lo) / spectral_step; i < spectral_count; i += 50 / spectral_step)
			draw->AddLine(to_screen(i, 0.0f), to_screen(i, 1.05f), grid);

		const ImU32 colors[3] = {IM_COL32(60, 210, 230, 255), IM_COL32(225, 70, 200, 255), IM_COL32(235, 215, 60, 255)};
		const ImU32 faint[3] = {IM_COL32(60, 210, 230, 90), IM_COL32(225, 70, 200, 90), IM_COL32(235, 215, 60, 90)};
		auto plot = [&](const Dyes& dyes, const ImU32* color, float thickness)
		{
			for(int32_t k = 0; k < 3; ++k)
			{
				float peak = 1e-6f;
				for(int32_t i = 0; i < spectral_count; ++i) peak = std::max(peak, dyes[i][k]);
				ImVec2 points[spectral_count];
				for(int32_t i = 0; i < spectral_count; ++i)
					points[i] = to_screen(i, dyes[i][k] / peak);
				draw->AddPolyline(points, spectral_count, color[k], 0, thickness);
			}
		};
		if(reference) plot(*reference, faint, 1.0f);
		plot(crossover_dyes(settings.crossover, settings.slope, settings.side), colors, 1.5f);
	}
	ImGui::End();
}
