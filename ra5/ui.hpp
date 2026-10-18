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

//which of lut.hpp's papers prints, of the B&W ones for a B&W roll or the colour ones for
//colour, returns the new index. show_paper toggles the paper's window
int32_t pick_paper(int32_t index, bool bw, bool& show_paper)
{
	ImGui::Begin("Image");
	ImGui::SeparatorText("Paper");
	if(ImGui::BeginCombo("Paper", papers[index].name))
	{
		for(int32_t i = 0; i < paper_count; ++i)
			if(papers[i].bw == bw && ImGui::Selectable(papers[i].name, i == index)) index = i;
		ImGui::EndCombo();
	}
	ImGui::Checkbox("Show Paper", &show_paper);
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

//The paper's window: its controls if it's RA5 Paper (ra5) or an RA5 Scan (scan, no saturation
//for the B&W ones), and what model makes of them, each layer's curve and the dyes. The settings are held to
//the hundredths, nm and slopes their profile names carry, so two never share a name.
//reference is a stock's dyes drawn faint behind the paper's. open is the window's close button.
void edit_paper(const Paper& paper, const PaperModel& model, RA5Settings& ra5, ScanSettings& scan,
	const Dyes& reference, bool& open)
{
	ImGui::Begin((std::string(paper.name) + "###paper").c_str(), &open);
	if(model.kind == PaperKind::ra5_paper)
	{
		if(ImGui::Button("Reset##ra5")) ra5 = RA5Settings();
		ImGui::SliderFloat("D-max", &ra5.dmax, 1.5f, 3.0f, "%.2f");
		ImGui::SliderFloat("Y/M Crossover", &ra5.crossover.x, 440.0f, 540.0f, "%.0f nm");
		ImGui::SliderFloat("M/C Crossover", &ra5.crossover.y, 550.0f, 650.0f, "%.0f nm");
		//log, a slope matters by its ratio
		ImGui::SliderFloat("Slope", &ra5.slope, 10.0f, 200.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
		ra5.dmax = roundf(ra5.dmax * 100.0f) * 0.01f;
		ra5.crossover = glm::round(ra5.crossover);
		ra5.slope = roundf(ra5.slope);
	}
	else if(model.kind == PaperKind::scan || model.kind == PaperKind::scan_bw)
	{
		if(ImGui::Button("Reset##scan")) scan = ScanSettings();
		ImGui::SliderFloat("D-max", &scan.dmax, 1.5f, 3.0f, "%.2f");
		if(model.kind == PaperKind::scan) ImGui::SliderFloat("Saturation", &scan.saturation, 0.0f, 2.0f, "%.2f");
		scan.saturation = roundf(scan.saturation * 100.0f) / 100.0f;
		scan.dmax = roundf(scan.dmax * 100.0f) / 100.0f;
	}

	ImDrawList* draw = ImGui::GetWindowDrawList();
	const ImU32 background = IM_COL32(24, 24, 24, 255);
	const ImU32 grid = IM_COL32(48, 48, 48, 255);
	const ImU32 axis = IM_COL32(96, 96, 96, 255);
	const ImU32 colors[3] = {IM_COL32(60, 210, 230, 255), IM_COL32(225, 70, 200, 255), IM_COL32(235, 215, 60, 255)};
	const ImU32 neutral = IM_COL32(220, 220, 220, 255);
	//one image, no layers: the silver papers and the scans, whose channels share the curve
	bool one_curve = model.kind != PaperKind::stock && model.kind != PaperKind::ra5_paper;

	//each layer's density against scene stops from mid grey, shadows on the left
	ImGui::SeparatorText("Transfer Curve");
	{
		const float stops_lo = -6.0f, stops_hi = 6.0f;
		const int32_t point_count = 128;
		glm::vec3 densities[point_count];
		//the D-max sliders' most, so D-max moves visibly
		float top = 4.0f;
		for(int32_t i = 0; i < point_count; ++i)
		{
			densities[i] = layer_density(model, stops_lo + (stops_hi - stops_lo) * (float)i / (float)(point_count - 1));
			top = std::max(top, std::max(densities[i].x, std::max(densities[i].y, densities[i].z)));
		}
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

		for(int32_t k = 0; k < (one_curve ? 1 : 3); ++k)
		{
			ImVec2 points[point_count];
			for(int32_t i = 0; i < point_count; ++i)
				points[i] = to_screen(stops_lo + (stops_hi - stops_lo) * (float)i / (float)(point_count - 1), densities[i][k]);
			draw->AddPolyline(points, point_count, one_curve ? neutral : colors[k], 0, 1.5f);
		}
	}

	//the dyes, density against wavelength 380 to 780 nm, each scaled to peak at 1. Where they
	//overlap is the crosstalk. The silver and the scans have none
	if(!one_curve)
	{
		ImGui::SeparatorText("Dyes");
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
		plot(reference, faint, 1.0f);
		plot(model.dyes, colors, 1.5f);
	}
	ImGui::End();
}
