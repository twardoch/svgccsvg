// this_file: src/svgccsvg.cpp
//
// svgccsvg: SVG Colorfont Converter using Cairo & librsvg
// Reads an SVG from stdin, calculates its actual ink bounding box, and writes
// a cleanly cropped SVG to stdout. Fixes the "floating glyph" problem in color fonts.

#include <librsvg/rsvg.h>
#include <cairo/cairo.h>
#include <cairo/cairo-svg.h>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <string>

// Callback to pipe Cairo's SVG output directly to a file stream (stdout).
// This avoids buffering the entire output in memory.
static cairo_status_t write_stdout(void* closure, const unsigned char* data, unsigned int length) {
    FILE* out = static_cast<FILE*>(closure);
    return std::fwrite(data, 1, length, out) == length ? CAIRO_STATUS_SUCCESS
                                                       : CAIRO_STATUS_WRITE_ERROR;
}

int main() {
    // 1. Slurp the entire SVG from stdin.
    std::string svg_data(
        (std::istreambuf_iterator<char>(std::cin)),
        std::istreambuf_iterator<char>());
    if (svg_data.empty()) {
        std::cerr << "Input empty. Expected SVG on stdin.\n"
                     "Usage: cat in.svg | svgccsvg > out.svg\n"
                  << std::endl;
        return 1;
    }

    // 2. Parse the SVG data using librsvg.
    GError* error = nullptr;
    RsvgHandle* handle = rsvg_handle_new_from_data(
        reinterpret_cast<const guint8*>(svg_data.data()),
        svg_data.size(),
        &error);

    if (error || !handle) {
        if (error) {
            std::cerr << "librsvg failed to parse input: " << error->message << std::endl;
            g_error_free(error);
        } else {
            std::cerr << "librsvg failed to parse input (unknown error)." << std::endl;
        }
        return 1;
    }

    // 3. Extract the original SVG dimensions.
    // If the SVG lacks a defined width/height, we fall back to the viewBox.
    gdouble width = 0.0;
    gdouble height = 0.0;
    gboolean has_viewbox = FALSE;
    RsvgRectangle viewbox = {0.0, 0.0, 0.0, 0.0};
    rsvg_handle_get_intrinsic_dimensions(
        handle, nullptr, nullptr, nullptr, nullptr, &has_viewbox, &viewbox);

    const bool has_intrinsic_pixels = rsvg_handle_get_intrinsic_size_in_pixels(handle, &width, &height);
    if (!has_intrinsic_pixels) {
        if (!has_viewbox || viewbox.width <= 0.0 || viewbox.height <= 0.0) {
            std::cerr << "Cannot determine SVG size.\n"
                         "Input must have an explicit width/height or a valid viewBox."
                      << std::endl;
            g_object_unref(handle);
            return 1;
        }
        width = viewbox.width;
        height = viewbox.height;
    }

    width = std::ceil(width);
    height = std::ceil(height);

    // 4. Measure the actual "ink" (painted pixels).
    // We render the SVG onto an invisible Cairo recording surface.
    // This tells us exactly where the artwork lives, ignoring the canvas size.
    RsvgRectangle viewport = {0.0, 0.0, width, height};
    cairo_surface_t* recording = cairo_recording_surface_create(CAIRO_CONTENT_COLOR_ALPHA, nullptr);
    cairo_t* rec_cr = cairo_create(recording);
    GError* measure_error = nullptr;
    
    if (!rsvg_handle_render_document(handle, rec_cr, &viewport, &measure_error)) {
        std::cerr << "librsvg failed during bounding box measurement."
                  << (measure_error ? "\nReason: " : "")
                  << (measure_error ? measure_error->message : "")
                  << std::endl;
        if (measure_error) {
            g_error_free(measure_error);
        }
        cairo_destroy(rec_cr);
        cairo_surface_destroy(recording);
        g_object_unref(handle);
        return 1;
    }

    // If the SVG didn't have strict bounds, add a 1% safety margin to prevent clipping.
    const double padding_ratio = (has_intrinsic_pixels || has_viewbox) ? 0.0 : 0.01;
    double ink_x = 0.0;
    double ink_y = 0.0;
    double ink_w = 0.0;
    double ink_h = 0.0;
    cairo_recording_surface_ink_extents(recording, &ink_x, &ink_y, &ink_w, &ink_h);
    cairo_destroy(rec_cr);
    cairo_surface_destroy(recording);

    // If the SVG is blank (no ink), we just use the original width/height.
    if (ink_w > 0.0 && ink_h > 0.0) {
        const double pad_x = ink_w * padding_ratio;
        const double pad_y = ink_h * padding_ratio;
        ink_x -= pad_x;
        ink_y -= pad_y;
        ink_w += pad_x * 2.0;
        ink_h += pad_y * 2.0;
        width = std::ceil(ink_w);
        height = std::ceil(ink_h);
    }

    // 5. Render the final, cropped SVG to stdout.
    // We create a new SVG surface sized exactly to the measured ink.
    cairo_surface_t* surface = cairo_svg_surface_create_for_stream(
        write_stdout, stdout, width, height);
    cairo_t* cr = cairo_create(surface);
    
    // Shift the canvas so the top-left of the ink aligns with 0,0.
    if (ink_w > 0.0 && ink_h > 0.0) {
        cairo_translate(cr, -ink_x, -ink_y);
    }

    // 6. Draw the artwork.
    GError* render_error = nullptr;
    if (!rsvg_handle_render_document(handle, cr, &viewport, &render_error)) {
        std::cerr << "librsvg failed during final render."
                  << (render_error ? "\nReason: " : "")
                  << (render_error ? render_error->message : "")
                  << std::endl;
        if (render_error) {
            g_error_free(render_error);
        }
    } else {
        std::fflush(stdout);
    }

    // 7. Clean up memory.
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    g_object_unref(handle);

    return 0;
}
