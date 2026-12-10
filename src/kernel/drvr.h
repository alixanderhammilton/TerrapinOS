#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "logo.h"

#define IMG_WIDTH       512
#define IMG_HEIGHT      512
#define BYTES_PER_PIXEL 4

void draw_image_scaled(struct limine_framebuffer *fb, size_t start_x, size_t start_y,
                       size_t target_width, size_t target_height) {
    uint8_t *fb_bytes = (uint8_t *)fb->address;
    size_t fb_bytes_per_pixel = fb->bpp / 8;
    size_t total_bytes = sizeof(img_data);

    for (size_t y = 0; y < target_height; y++) {
        if (start_y + y >= fb->height) break;

        size_t src_y = (y * IMG_HEIGHT) / target_height;

        for (size_t x = 0; x < target_width; x++) {
            if (start_x + x >= fb->width) break;

            size_t src_x = (x * IMG_WIDTH) / target_width;

            size_t idx = (src_y * IMG_WIDTH + src_x) * BYTES_PER_PIXEL;
            if (idx + BYTES_PER_PIXEL > total_bytes) return;

            uint8_t r = img_data[idx + 0];
            uint8_t g = img_data[idx + 1];
            uint8_t b = img_data[idx + 2];

            if (BYTES_PER_PIXEL == 4 && img_data[idx + 3] == 0) {
                continue;
            }

            uint32_t pixel = (r << fb->red_mask_shift) |
                             (g << fb->green_mask_shift) |
                             (b << fb->blue_mask_shift);

            size_t fb_offset = (start_y + y) * fb->pitch + (start_x + x) * fb_bytes_per_pixel;
            *(uint32_t *)(fb_bytes + fb_offset) = pixel;
        }
    }
}

void draw_image(struct limine_framebuffer *fb, size_t start_x, size_t start_y) {
    draw_image_scaled(fb, start_x, start_y, IMG_WIDTH, IMG_HEIGHT);
}

void draw_image_center_scaled(struct limine_framebuffer *fb, size_t target_width, size_t target_height) {
    size_t center_x = (fb->width > target_width) ? (fb->width - target_width) / 2 : 0;
    size_t center_y = (fb->height > target_height) ? (fb->height - target_height) / 2 : 0;

    draw_image_scaled(fb, center_x, center_y, target_width, target_height);
}

void draw_image_center(struct limine_framebuffer *fb) {
    draw_image_center_scaled(fb, IMG_WIDTH, IMG_HEIGHT);
}
