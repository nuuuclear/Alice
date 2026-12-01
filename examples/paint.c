#include <stdint.h>
#include <math.h>

#define ALICE_IMPLEMENTATION
#include "alice.h"

#define ALICE_CHROMA_IMPLEMENTATION
#include "alice_chroma.h"

#define WIDTH  1000
#define HEIGHT 1000

typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    float zoom;
    float offset_x;
    float offset_y;
} CanvasView;

static Point screen_to_canvas(CanvasView *view, int x, int y) {
    Point point;

    point.x = (int)floorf((x - view->offset_x) / view->zoom);
    point.y = (int)floorf((y - view->offset_y) / view->zoom);

    return point;
}

static void zoom_at(CanvasView *view, int mouse_x, int mouse_y, float amount) {
    float old_zoom = view->zoom;
    float new_zoom = old_zoom * amount;

    if (new_zoom < 0.05f) new_zoom = 0.05f;
    if (new_zoom > 32.0f) new_zoom = 32.0f;

    float canvas_x = (mouse_x - view->offset_x) / old_zoom;
    float canvas_y = (mouse_y - view->offset_y) / old_zoom;

    view->zoom = new_zoom;
    view->offset_x = mouse_x - canvas_x * new_zoom;
    view->offset_y = mouse_y - canvas_y * new_zoom;
}

int main(void) {
    alice_config config = {
        .title      = "Alice Paint",
        .width      = WIDTH,
        .height     = HEIGHT,
        .scale      = 1,
        .resizable  = true,
        .stretch    = false
    };

    alice_window *window = alice_create(&config);
    if (!window) return 1;

    alice_surface *screen = alice_get_surface(window);
    alice_surface *canvas = alice_surface_create(WIDTH, HEIGHT);

    if (!canvas) {
        alice_destroy(window);
        return 1;
    }

    alice_clear(canvas, 0xFFFFFFFF);

    CanvasView view = {
        .zoom = 0.75f,
        .offset_x = 125.0f,
        .offset_y = 125.0f
    };

    uint32_t background = 0xFF404040;
    uint32_t paint_colour = 0xFF000000;
    uint32_t brush_colour = paint_colour;

    int brush_radius = 8;

    float hue = 0.0f;
    bool use_hue = false;

    bool panning = false;
    bool was_drawing = false;
    bool previous_r = false;

    Point previous_mouse = {0, 0};
    Point previous_canvas_mouse = {0, 0};

    bool running = true;
    while (running) {
        alice_event event;
        while (alice_poll_event(window, &event)) {
            if (event.type == ALICE_EVENT_QUIT) {
                running = false;
            }

            if (event.type == ALICE_EVENT_RESIZE) {
                alice_surface_resize(screen,
                    window->client_width,
                    window->client_height
                );
            }

            if (event.type == ALICE_EVENT_MOUSE_WHEEL) {
                bool control_key
                =   alice_key_down(window, ALICE_KEY_LEFT_CTRL)
                ||  alice_key_down(window, ALICE_KEY_RIGHT_CTRL);

                if (control_key) {
                    int mouse_x;
                    int mouse_y;

                    alice_get_mouse(window, &mouse_x, &mouse_y);

                    float factor = event.wheel > 0 ? 1.15f : 0.87f;

                    zoom_at(&view, mouse_x, mouse_y, factor);
                } else {
                    brush_radius += event.wheel;

                    if (brush_radius < 1) brush_radius = 1;
                    if (brush_radius > 256) brush_radius = 256;
                }
            }
        }
        if (!running) break;

        int mouse_x;
        int mouse_y;
        alice_get_mouse(window, &mouse_x, &mouse_y);

        bool left_down = alice_mouse_down(window, ALICE_MOUSE_LEFT);
        bool middle_down = alice_mouse_down(window, ALICE_MOUSE_MIDDLE);
        bool right_down = alice_mouse_down(window, ALICE_MOUSE_RIGHT);

        bool r_down = alice_key_down(window, 'R');

        if (r_down && !previous_r) {
            use_hue = !use_hue;
        }

        previous_r = r_down;

        hue += 0.2f;

        brush_colour = use_hue
            ? alice_hue((uint16_t)hue)
            : paint_colour;

        if (middle_down) {
            if (panning) {
                view.offset_x += mouse_x - previous_mouse.x;
                view.offset_y += mouse_y - previous_mouse.y;
            }

            panning = true;
        } else {
            panning = false;
        }

        Point mouse = screen_to_canvas(&view, mouse_x, mouse_y);
        bool drawing = (left_down || right_down) && !middle_down;

        if (drawing && !was_drawing) {
            previous_canvas_mouse = mouse;
        }

        if (drawing) {
            uint32_t colour = right_down
                ? 0xFFFFFFFF
                : brush_colour;

            alice_draw_line_thick(canvas,
                previous_canvas_mouse.x,
                previous_canvas_mouse.y,
                mouse.x,
                mouse.y,
                brush_radius,
                colour
            );
        }

        previous_canvas_mouse = mouse;
        was_drawing = drawing;
        
        alice_clear(screen, background);

        alice_draw_surface_stretched(screen,
            (int)view.offset_x,
            (int)view.offset_y,
            (int)(canvas->width * view.zoom),
            (int)(canvas->height * view.zoom),
            canvas,
            0, 0,
            canvas->width, canvas->height
        );

        if (mouse_x >= 0
        &&  mouse_y >= 0
        &&  mouse_x < screen->width
        &&  mouse_y < screen->height
        ) {
            uint32_t under = alice_get_pixel(screen, mouse_x, mouse_y);
            uint32_t preview_colour = alice_invert(under);

            int preview_radius = (int)(brush_radius * view.zoom);

            if (preview_radius < 1) preview_radius = 1;

            alice_draw_circle_outline(screen,
                mouse_x,
                mouse_y,
                preview_radius,
                preview_colour
            );
        }

        previous_mouse.x = mouse_x;
        previous_mouse.y = mouse_y;

        alice_present(window);
        alice_sleep(10);
    }

    alice_surface_destroy(canvas);
    alice_destroy(window);
    return 0;
}