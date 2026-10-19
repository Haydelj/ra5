#include "stdafx.hpp"
#include "shader.hpp"
#include "window.hpp"
#include "raw.hpp"
#include "ui.hpp"
#include "inverter.hpp"
#include "contact_sheet.hpp"
#include "roll.hpp"
#include "dng.hpp"

int main()
{
    GLFWwindow* window = open_window("RA5", 1280, 720);
    if(!window) return 1;

    std::vector<std::string> rolls = list_rolls("./input");
    if(rolls.empty()) return 1;
    uint32_t display = load_program("./shaders/pass-through.vs", "./shaders/display.fs");
    uint32_t tri = create_screen_tri();

    //every paper baked up front, switching is just a texture. RA5's own are rebuilt from ra5
    //as its sliders move, baked is what they were last built at
    RA5Settings ra5, baked;
    std::vector<Inverter> models(paper_count);
    uint32_t paper_luts[paper_count];
    for(int32_t i = 0; i < paper_count; ++i)
    {
        if(!build_paper(papers[i], ra5, models[i])) return 1;
        paper_luts[i] = upload_lut(bake_lut(models[i]));
    }
    //the paper last picked for colour rolls and for B&W ones
    int32_t papers_picked[2] = {first_paper(false), first_paper(true)};
    bool show_paper = false;
    //drawn faint behind the paper's dyes for reference, Endura Premier's
    Dyes endura_dyes = load_dyes(paper_data_dir / "kodak_endura_premier");

    PrintSettings print_settings;
    uint32_t channels = 0; //the roll's, as last seen, to set its film gamma once known
    Texture negative;
    std::shared_future<Image> current; //what negative holds, kept for export
    int32_t roll_index = 0;
    Roll roll;
    open_roll(roll, rolls[roll_index]);

    RollExport roll_export;
    int32_t index = 0, loaded = -1;
    while(!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        //the last image stays up until the new one has decoded
        prefetch(roll.images, roll.paths, index);
        if(index != loaded && is_ready(roll.images[index]))
        {
            delete_texture(negative);
            current = roll.images[index];
            const Image& image = current.get();
            negative = create_texture_16(image.width, image.height, image.channels, image.pixels.data());
            loaded = index;
        }

        //the roll's average prints grey: its exposure and white balance
        update_grey(roll);
        print_settings.grey = roll.grey;
        //colour until a frame says otherwise, the film gamma following
        update_channels(roll);
        bool mono = roll.channels == 1;
        if(roll.channels != channels)
        {
            channels = roll.channels;
            print_settings.film_gamma = default_film_gamma(mono);
        }

        begin_ui();
        int32_t picked = pick_roll(rolls, roll_index);
        if(picked != roll_index)
        {
            close_roll(roll);
            open_roll(roll, rolls[picked]);
            roll_index = picked;
            index = 0;
            loaded = -1;
            delete_texture(negative);
            current = std::shared_future<Image>();
        }
        index = browse(roll.paths, index);
        index = pick_from_sheet(roll.thumbnails, index);
        edit_invert(print_settings, mono);
        papers_picked[mono] = pick_paper(papers_picked[mono], mono, show_paper);
        int32_t paper = papers_picked[mono];
        if(show_paper) edit_paper(papers[paper], models[paper], ra5, endura_dyes, show_paper);
        //RA5's own rebuilt and rebaked as their settings move, and the print films' view roll-off
        //and the one-layer papers' film/filter, set on the model without reloading its data
        for(int32_t i = 0; i < paper_count; ++i)
        {
            bool rebuild = settings_changed(papers[i], ra5, baked);
            if(rebuild && !build_paper(papers[i], ra5, models[i])) continue;
            bool rolloff = models[i].view_gain != 1.0f && models[i].view_rolloff != ra5.view_rolloff;
            if(rolloff) models[i].view_rolloff = ra5.view_rolloff;
            bool filter = models[i].filter >= 0 && models[i].filter != ra5.filter;
            if(filter) set_filter(models[i], ra5.filter);
            if(rebuild || rolloff || filter)
            {
                glDeleteTextures(1, &paper_luts[i]);
                paper_luts[i] = upload_lut(bake_lut(models[i]));
            }
        }
        baked = ra5;
        finish_roll_export(roll_export);
        ExportClicks export_clicks = export_buttons(roll_export.done, roll_running(roll_export) ? roll_export.total : 0, roll.measured);
        if(export_clicks.profiles) write_profiles(ra5);
        if(export_clicks.roll) start_roll_export(roll_export, roll.paths, print_settings, papers[paper], ra5);

        if(export_clicks.frame && loaded >= 0 && roll.measured)
            export_dng(current.get(), roll.paths[loaded], print_settings, papers[paper], ra5);

        set_invert(display, print_settings);
        print_thumbnails(roll.sheet, roll.thumbnails, display, tri, paper_luts[paper]);
        if(loaded >= 0) present(window, display, tri, negative, paper_luts[paper]);
        else //nothing decoded yet
        {
            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        end_ui(window);
    }

    stop_roll_export(roll_export);
    close_roll(roll);
    close_window(window);
    return 0;
}
