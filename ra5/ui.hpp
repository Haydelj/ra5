#pragma once
#include "stdafx.hpp"
#include "inverter.hpp"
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

//bw picks the film gamma Reset goes back to
void edit_invert(PrintSettings& settings, bool bw)
{
	ImGui::Begin("Image");
	ImGui::SeparatorText("Invert");
	if(ImGui::Button("Reset"))
	{
		//grey is the roll's, not a setting
		PrintSettings reset;
		reset.grey = settings.grey;
		reset.film_gamma = default_film_gamma(bw);
		settings = reset;
	}
	ImGui::SliderFloat("Film Gamma", &settings.film_gamma, 0.4f, 1.2f, "%.2f");
	ImGui::SliderFloat("Exposure", &settings.exposure, -3.0f, 3.0f);
	ImGui::SliderFloat("Temp", &settings.temp, -1.5f, 1.5f);
	ImGui::SliderFloat("Tint", &settings.tint, -1.5f, 1.5f);
	ImGui::End();
}

//which of inverter.hpp's papers prints, of those offered on a B&W roll or a colour one,
//returns the new index. show_paper toggles the paper's window
int32_t pick_paper(int32_t index, bool bw, bool& show_paper)
{
	ImGui::Begin("Image");
	ImGui::SeparatorText("Paper");
	if(ImGui::BeginCombo("Paper", papers[index].name))
	{
		//a line between kinds
		int32_t last = -1;
		for(int32_t i = 0; i < paper_count; ++i)
		{
			if(!offered(papers[i], bw)) continue;
			if(last >= 0 && papers[last].kind != papers[i].kind) ImGui::Separator();
			if(ImGui::Selectable(papers[i].name, i == index)) index = i;
			last = i;
		}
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

//The paper's window: its controls if it's one of RA5's own, and what model makes of them, each
//layer's curve and the dyes. The settings are held to the hundredths, nm and slopes their
//profile names carry, so two never share a name. reference is a stock's dyes drawn faint
//behind the paper's. open is the window's close button.
void edit_paper(const Paper& paper, const Inverter& model, RA5Settings& ra5, const Dyes& reference, bool& open)
{
	ImGui::Begin((std::string(paper.name) + "###paper").c_str(), &open);
	if(model.view_gain != 1.0f)
	{
		if(ImGui::Button("Reset##view")) ra5.view_rolloff = default_view_rolloff;
		ImGui::SliderFloat("Roll-off", &ra5.view_rolloff, 0.3f, 0.95f, "%.2f");
		ra5.view_rolloff = roundf(ra5.view_rolloff * 100.0f) / 100.0f;
	}
	if(paper.source == Source::ra5_sub)
	{
		RA5SubSettings& sub = ra5.sub;
		if(ImGui::Button("Reset##sub")) sub = RA5SubSettings();
		ImGui::SliderFloat("D-max", &sub.dmax, 1.6f, 3.0f, "%.2f");
		//interimage, 0 the clean read
		ImGui::SliderFloat("Saturation", &sub.saturation, -0.5f, 1.0f, "%+.2f");
		ImGui::Checkbox("Cool shadows", &sub.cool_shadows);
		sub.dmax = roundf(sub.dmax * 100.0f) / 100.0f;
		sub.saturation = roundf(sub.saturation * 100.0f) / 100.0f;
	}
	if(paper.source == Source::ra5_add)
	{
		RA5AddSettings& add = ra5.add;
		if(ImGui::Button("Reset##add")) add = RA5AddSettings();
		ImGui::SliderFloat("D-max", &add.dmax, 1.5f, 3.0f, "%.2f");
		ImGui::SliderFloat("Saturation", &add.saturation, 0.0f, 2.0f, "%.2f");
		add.saturation = roundf(add.saturation * 100.0f) / 100.0f;
		add.dmax = roundf(add.dmax * 100.0f) / 100.0f;
	}
	if(paper.source == Source::ra5_mono)
	{
		RA5MonoSettings& mono = ra5.mono;
		if(ImGui::Button("Reset##mono")) mono = RA5MonoSettings();
		ImGui::SliderFloat("D-max", &mono.dmax, 1.5f, 3.0f, "%.2f");
		mono.dmax = roundf(mono.dmax * 100.0f) / 100.0f;
	}
	if(model.grade >= 0)
	{
		if(ImGui::BeginCombo("Grade", model.grades[model.grade].c_str()))
		{
			for(int32_t i = 0; i < (int32_t)model.grades.size(); ++i)
				if(ImGui::Selectable(model.grades[i].c_str(), i == model.grade))
				{
					//the default isn't stored, so its name stays the paper's
					if(i == model.default_grade) ra5.grades.erase(paper.folder);
					else ra5.grades[paper.folder] = model.grades[i];
				}
			ImGui::EndCombo();
		}
	}
	if(model.filter >= 0)
	{
		if(ImGui::BeginCombo("Film/Filter", mono_filters[ra5.filter].name))
		{
			for(int32_t i = 0; i < mono_filter_count; ++i)
				if(ImGui::Selectable(mono_filters[i].name, i == ra5.filter)) ra5.filter = i;
			ImGui::EndCombo();
		}
		//the weights the paper is exposed by, on the negative's red, green and blue densities
		ImGui::Text("Weights R %.2f  G %.2f  B %.2f", model.m_to_sense[0].x, model.m_to_sense[1].x, model.m_to_sense[2].x);
	}

	ImDrawList* draw = ImGui::GetWindowDrawList();
	const ImU32 background = IM_COL32(24, 24, 24, 255);
	const ImU32 grid = IM_COL32(48, 48, 48, 255);
	const ImU32 axis = IM_COL32(96, 96, 96, 255);
	const ImU32 colors[3] = {IM_COL32(60, 210, 230, 255), IM_COL32(225, 70, 200, 255), IM_COL32(235, 215, 60, 255)};
	const ImU32 neutral = IM_COL32(220, 220, 220, 255);
	//one image, no layers to tell apart: the curves all one (the B&W papers), or no dyes
	bool one_curve = model.render == Render::additive || std::all_of(model.curves.begin(), model.curves.end(),
		[](glm::vec3 c) { return c.x == c.y && c.y == c.z; });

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
	//overlap is the crosstalk. The B&W papers and the additive ones have none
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
		plot(model.dye_spectra, colors, 1.5f);
	}
	ImGui::End();
}
