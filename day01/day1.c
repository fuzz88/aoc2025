#include <furi.h>
#include <storage/storage.h>
#include <toolbox/stream/stream.h>
#include <toolbox/stream/file_stream.h>
#include <gui/gui.h>

#define TAG "Day1"
#define MAX_LINES 7
#define DIAL_START 50

//#define EXAMPLE

typedef struct {
    size_t count;
    FuriString** lines;
} ScreenLines;

static ScreenLines screen_lines;

static void app_draw_callback(Canvas* canvas, void* ctx) {
    UNUSED(ctx);

    canvas_clear(canvas);

    for(size_t i = 0; i < screen_lines.count; ++i) {
        canvas_draw_str(canvas, 10, (i + 1) * 10, furi_string_get_cstr(screen_lines.lines[i]));
    }
}

static void app_input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);

    FuriMessageQueue* event_queue = ctx;
    furi_message_queue_put(event_queue, input_event, FuriWaitForever);
}


int32_t day1_app(void* p) {
    UNUSED(p);
    
    int result = 0;

    FURI_LOG_I(TAG, "Advent of Code 2025: Day1");

    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));

    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, app_draw_callback, NULL);
    view_port_input_callback_set(view_port, app_input_callback, event_queue);

    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    Storage* storage = furi_record_open(RECORD_STORAGE);
    Stream* stream = file_stream_alloc(storage);
    FuriString* line = furi_string_alloc();

    screen_lines.lines = malloc(MAX_LINES * sizeof(FuriString*));
    if(!screen_lines.lines) {
        FURI_LOG_E(TAG, "malloc failed");
        result = 1;
        goto cleanup;
    }

    char hello[] = "Advent of Code 2025: Day1\n";
    FuriString* hello_s = furi_string_alloc_set_str(hello);
    screen_lines.lines[screen_lines.count++] = hello_s;
    
    size_t code = 0;
    size_t passed = 0;
    int dial = DIAL_START;
    bool left = false;
#ifndef EXAMPLE
    char* path = APP_ASSETS_PATH("input.txt");
#else
    char* path = APP_ASSETS_PATH("example.txt");
#endif

    if(file_stream_open(stream, path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        while(stream_read_line(stream, line)) {
            // let's check if we rotating the dial to the left or to the right.
            left = !furi_string_start_with_str(line, "R");
            // parse amount of rotation.
            int rotation = atoi((char*)(furi_string_get_cstr(line)+1));

            // do rotation.
            // dial is round.
            int times = rotation / 100;
            int shift = rotation % 100;

            //FURI_LOG_I(TAG, "dial: %d, shift: %d, times: %d, code: %d, passed: %d", dial, shift, times, code, passed);

            // left or right, passed or not.
            if(left) {
                int prev_dial = dial;
                dial -= shift;
                if(dial == 0) {
                    code++;
                    passed += times;
                    if(prev_dial == 0) passed -= 1;
                } else if(dial < 0) {
                    dial += 100;
                    passed += 1 + times;
                    if(prev_dial == 0) passed -= 1;
                }
            } 
            else {
                int prev_dial = dial;
                dial += shift;
                if(dial == 100) {
                    code++;
                    passed += times;
                    if(prev_dial == 0) passed -= 1;
                    dial = 0;
                } else if(dial > 100) {
                    dial -= 100;
                    passed += 1 + times;
                    if(prev_dial == 0) passed -= 1;
                }
            }
        }
    } else {
        FURI_LOG_E(TAG, "Failed to open file");
    }

    FURI_LOG_I(TAG, "Part 1: %zu", code);
    FURI_LOG_I(TAG, "Part 2: %zu", code + passed);

    char format[] = "part%zu: %zu\n";
    FuriString* answer = furi_string_alloc_printf(format, 1, code);
    screen_lines.lines[screen_lines.count++] = answer;

    FuriString* answer2 = furi_string_alloc_printf(format, 2, code + passed);
    screen_lines.lines[screen_lines.count++] = answer2;

    InputEvent event;

    // main gui loop
    bool running = true;
    while(running) {
        if(furi_message_queue_get(event_queue, &event, 100) == FuriStatusOk) {
            if((event.type == InputTypePress) || (event.type == InputTypeRepeat)) {
                switch(event.key) {
                case InputKeyBack:
                    running = false;
                    break;
                default:
                    break;
                }
            }
        }
    }

    
cleanup:
    furi_string_free(line);
    file_stream_close(stream);
    stream_free(stream);

    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);

    view_port_free(view_port);
    furi_message_queue_free(event_queue);

    for(size_t i = 0; i < screen_lines.count; ++i) {
        furi_string_free(screen_lines.lines[i]);
    }
    free(screen_lines.lines);

    furi_record_close(RECORD_GUI);

    return result;
}
