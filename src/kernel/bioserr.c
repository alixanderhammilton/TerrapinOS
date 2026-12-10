
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "limine.h"
#include "tpnerr_bitmap.h"

/* =========================================
   Limine requests
   ========================================= */

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] =
    LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] =
    LIMINE_REQUESTS_END_MARKER;


/* =========================================
   Serial console (COM1)
   115200 baud, 8N1
   ========================================= */

#define SERIAL_COM1 0x3F8

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

static void serial_init(void) {
    outb(SERIAL_COM1 + 1, 0x00); // Disable UART interrupts
    outb(SERIAL_COM1 + 3, 0x80); // Enable divisor latch
    outb(SERIAL_COM1 + 0, 0x01); // Divisor low
    outb(SERIAL_COM1 + 1, 0x00); // Divisor high
    outb(SERIAL_COM1 + 3, 0x03); // 8 data bits, no parity, 1 stop
    outb(SERIAL_COM1 + 2, 0xC7); // Enable and clear FIFO
    outb(SERIAL_COM1 + 4, 0x0B); // Modem control
}

static void serial_putc(char c) {
    while ((inb(SERIAL_COM1 + 5) & 0x20) == 0) {
        __asm__ volatile ("pause");
    }

    outb(SERIAL_COM1, (uint8_t)c);
}

static void serial_print(const char *str) {
    while (*str) {
        if (*str == '\n') {
            serial_putc('\r');
        }

        serial_putc(*str++);
    }
}


/* =========================================
   CPU halt
   ========================================= */

static void hcf(void) {
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}


/* =========================================
   Framebuffer pixel conversion
   ========================================= */

static uint32_t pack_channel(
    uint8_t value,
    uint8_t size,
    uint8_t shift
) {
    if (size == 0 || size > 8 || shift + size > 32) {
        return 0;
    }

    uint32_t maximum = (1u << size) - 1u;

    uint32_t scaled =
        ((uint32_t)value * maximum + 127u) / 255u;

    return scaled << shift;
}

static uint32_t pack_rgb(
    struct limine_framebuffer *fb,
    uint8_t r,
    uint8_t g,
    uint8_t b
) {
    return
        pack_channel(r, fb->red_mask_size, fb->red_mask_shift) |
        pack_channel(g, fb->green_mask_size, fb->green_mask_shift) |
        pack_channel(b, fb->blue_mask_size, fb->blue_mask_shift);
}


/* =========================================
   Clear framebuffer
   Background: #C0C0C0
   ========================================= */

static void clear_background(struct limine_framebuffer *fb) {
    uint32_t grey = pack_rgb(fb, 192, 192, 192);

    for (uint64_t y = 0; y < fb->height; y++) {
        uint32_t *row = (uint32_t *)(
            (uint8_t *)fb->address + y * fb->pitch
        );

        for (uint64_t x = 0; x < fb->width; x++) {
            row[x] = grey;
        }
    }
}


/* =========================================
   Draw centered 420x420 error bitmap
   ========================================= */

static void draw_error_image(struct limine_framebuffer *fb) {

    int64_t start_x =
        ((int64_t)fb->width - TPNERR_WIDTH) / 2;

    int64_t start_y =
        ((int64_t)fb->height - TPNERR_HEIGHT) / 2;

    for (uint32_t y = 0; y < TPNERR_HEIGHT; y++) {

        int64_t dst_y = start_y + y;

        if (dst_y < 0 || (uint64_t)dst_y >= fb->height) {
            continue;
        }

        uint32_t *row = (uint32_t *)(
            (uint8_t *)fb->address + dst_y * fb->pitch
        );

        for (uint32_t x = 0; x < TPNERR_WIDTH; x++) {

            int64_t dst_x = start_x + x;

            if (dst_x < 0 || (uint64_t)dst_x >= fb->width) {
                continue;
            }

            uint32_t rgb = tpnerr_pixels[
                y * TPNERR_WIDTH + x
            ];

            uint8_t r = (rgb >> 16) & 0xFF;
            uint8_t g = (rgb >> 8) & 0xFF;
            uint8_t b = rgb & 0xFF;

            row[dst_x] = pack_rgb(fb, r, g, b);
        }
    }
}


/* =========================================
   BIOS error entry point
   ========================================= */

void bioserr_main(void) {

    /* Initialize serial before anything else. */
    serial_init();

    serial_print("\n");
    serial_print("========================================\n");
    serial_print("             TERRAPINOS\n");
    serial_print("========================================\n");
    serial_print("\n");
    serial_print("FATAL BOOT ERROR\n");
    serial_print("\n");
    serial_print("Terrapin has detected BIOS firmware which is unsupported.\n");
    serial_print("TerrapinOS requires UEFI firmware.\n");
    serial_print("\n");
    serial_print("Legacy BIOS boot is not supported. You may turn off legacy boot\n");
    serial_print("\n");
    serial_print("System halted.\n");
    serial_print("========================================\n");

    /* Verify Limine base revision. */
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        serial_print("ERROR: Unsupported Limine base revision.\n");
        hcf();
    }

    /* Verify framebuffer availability. */
    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count < 1) {

        serial_print("ERROR: No framebuffer available.\n");
        hcf();
    }

    struct limine_framebuffer *fb =
        framebuffer_request.response->framebuffers[0];

    /* Validate framebuffer format. */
    if (fb == NULL ||
        fb->address == NULL ||
        fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
        fb->bpp != 32 ||
        fb->pitch < fb->width * sizeof(uint32_t) ||
        fb->red_mask_size == 0 ||
        fb->green_mask_size == 0 ||
        fb->blue_mask_size == 0) {

        serial_print("ERROR: Unsupported framebuffer format.\n");
        hcf();
    }

    clear_background(fb);
    draw_error_image(fb);

    /* Permanently halt the processor. */
    hcf();
}
