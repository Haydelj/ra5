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
    RA5Settings ra5, ra5_baked;
    uint32_t paper_luts[paper_count];
    for(int32_t i = 0; i < paper_count; ++i)
    {
        PaperModel model;
        if(!load_paper(papers[i], ra5, model)) return 1;
        paper_luts[i] = upload_lut(bake_paper(model));
    }
    int32_t paper = 0; //Endura Premier
    bool show_ra5 = false;
    //drawn faint behind RA5's dyes, the stock they started from
    Dyes endura_dyes = load_dyes("./data/paper/kodak_endura_premier");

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
        paper = pick_paper(paper, show_ra5);
        finish_roll_export(roll_export);
        ExportClicks export_clicks = export_buttons(roll_export.done, roll_running(roll_export) ? roll_export.total : 0);
        if(export_clicks.profiles) write_profiles(ra5_baked);
        if(export_clicks.roll) start_roll_export(roll_export, roll.paths, invert_settings, papers[paper], ra5_baked);
        if(!papers[paper].folder && show_ra5) edit_ra5(ra5, &endura_dyes, show_ra5);

        //the analytic paper rebaked once a slider is let go, a bake is too slow to drag
        if(!papers[paper].folder && !(ra5 == ra5_baked) && !ImGui::IsAnyItemActive())
        {
            PaperModel model;
            load_paper(papers[paper], ra5, model);
            glDeleteTextures(1, &paper_luts[paper]);
            paper_luts[paper] = upload_lut(bake_paper(model));
            ra5_baked = ra5;
        }

        if(export_clicks.frame && loaded >= 0)
            export_dng(current.get(), roll.paths[loaded], invert_settings, papers[paper], ra5_baked);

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
