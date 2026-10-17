#include "stdafx.hpp"
#include "shader.hpp"
#include "window.hpp"
#include "raw.hpp"
#include "ui.hpp"
#include "lut.hpp"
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

    //every paper baked up front, switching is just a texture
    uint32_t paper_luts[paper_count];
    for(int32_t i = 0; i < paper_count; ++i)
    {
        PaperModel model;
        if(!load_paper(papers[i], model)) return 1;
        paper_luts[i] = upload_lut(bake_paper(model));
    }
    //the paper last picked for colour rolls and for B&W ones, by whether it's silver
    int32_t papers_picked[2] = {first_paper(false), first_paper(true)};

    InvertSettings invert_settings;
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
        invert_settings.grey = roll.grey;
        //colour until a frame says otherwise
        update_channels(roll);
        bool mono = roll.channels == 1;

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
        edit_invert(invert_settings);
        papers_picked[mono] = pick_paper(papers_picked[mono], mono);
        int32_t paper = papers_picked[mono];
        finish_roll_export(roll_export);
        ExportClicks export_clicks = export_buttons(roll_export.done, roll_running(roll_export) ? roll_export.total : 0, roll.measured);
        if(export_clicks.profiles) write_profiles();
        if(export_clicks.roll) start_roll_export(roll_export, roll.paths, invert_settings, papers[paper]);

        if(export_clicks.frame && loaded >= 0 && roll.measured)
            export_dng(current.get(), roll.paths[loaded], invert_settings, papers[paper]);

        set_invert(display, invert_settings);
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
