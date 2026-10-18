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
    //the RA5 Scans' settings, one per paper, and RA5 Paper's. The models are kept so a scan
    //can rebake without reloading
    ScanSettings scans[paper_count];
    RA5Settings ra5;
    PaperModel models[paper_count];
    uint32_t paper_luts[paper_count];
    for(int32_t i = 0; i < paper_count; ++i)
    {
        if(!load_paper(papers[i], scans[i], ra5, models[i])) return 1;
        paper_luts[i] = upload_lut(bake_paper(models[i]));
    }
    //the paper last picked for colour rolls and for B&W ones
    int32_t papers_picked[2] = {first_paper(false), first_paper(true)};
    bool show_paper = false;
    //drawn faint behind the paper's dyes, the stock RA5 Paper's defaults were fitted to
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
        papers_picked[mono] = pick_paper(papers_picked[mono], mono, show_paper);
        int32_t paper = papers_picked[mono];
        if(show_paper) edit_paper(papers[paper], models[paper], ra5, scans[paper], endura_dyes, show_paper);
        //the analytic papers rebaked as their settings move: RA5 Paper remade, a scan's model
        //only taking the new curve
        bool rebake = false;
        PaperKind kind = models[paper].kind;
        if(kind == PaperKind::ra5_paper)
        {
            rebake = !(ra5 == models[paper].ra5);
            if(rebake) load_ra5_paper(ra5, models[paper]);
        }
        else if(kind == PaperKind::scan || kind == PaperKind::scan_bw)
        {
            rebake = !(scans[paper] == models[paper].scan_curve);
            models[paper].scan_curve = scans[paper];
        }
        if(rebake)
        {
            glDeleteTextures(1, &paper_luts[paper]);
            paper_luts[paper] = upload_lut(bake_paper(models[paper]));
        }
        finish_roll_export(roll_export);
        ExportClicks export_clicks = export_buttons(roll_export.done, roll_running(roll_export) ? roll_export.total : 0, roll.measured);
        if(export_clicks.profiles) write_profiles(scans, ra5);
        if(export_clicks.roll) start_roll_export(roll_export, roll.paths, invert_settings, papers[paper], scans[paper], ra5);

        if(export_clicks.frame && loaded >= 0 && roll.measured)
            export_dng(current.get(), roll.paths[loaded], invert_settings, papers[paper], scans[paper], ra5);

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
