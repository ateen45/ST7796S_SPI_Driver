#include <stdio.h>
#include "st7796s.h"
#include "freertos/task.h"
// #include "esp_heap_caps.h"

gpio_config_t st7796_gpio;
spi_bus_config_t spi_bus;
spi_device_interface_config_t st7796_dev;
spi_device_handle_t st7796_handle;

void gpio_setup() {
    gpio_config_t io = {
        .pin_bit_mask = ((1ULL << ST7796_DC) | (1ULL << ST7796_RST) | (1ULL << ST7796_BKLT)),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = true,
    };
    st7796_gpio = io;
}

void spi_bus_setup() {
    spi_bus_config_t bus = {
        .miso_io_num = ST7796_MISO,
        .mosi_io_num = ST7796_MOSI,
        .sclk_io_num = ST7796_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 2*320*480 + 8,
    };
    spi_bus = bus;
}

void spi_callback(spi_transaction_t* t) {
    int dc_level = (int)t->user;
    gpio_set_level(ST7796_DC, dc_level);
}

void spi_dev_setup() {
    spi_device_interface_config_t dev = {
        .mode = 0,
        .clock_speed_hz = 60*1000*1000,
        .spics_io_num = ST7796_CS,
        .queue_size = 7,
        .pre_cb = spi_callback,
    };
    st7796_dev = dev;
}

void st7796_setup() {

    gpio_setup();
    spi_bus_setup();
    spi_dev_setup();

    esp_err_t ret = gpio_config(&st7796_gpio);
    printf("GPIO Err: %d\n", ret);

    ret = spi_bus_initialize(LCD_HOST, &spi_bus, SPI_DMA_CH_AUTO);
    printf("SPI BUS Err: %d\n", ret);

    ret = spi_bus_add_device(LCD_HOST, &st7796_dev, &st7796_handle);
    printf("SPI DEV Err: %d\n", ret);
}

void st7796_send_command(uint8_t command) {
    // D/C must be low
    spi_transaction_t t = {
        .length = 8, // sizeof(uint8_t) ? 8 bits
        .tx_buffer = &command, // is this preferred over tx_buffer?
        .user = (void*)0,
    };
    /* esp_err_t ret = */ spi_device_transmit(st7796_handle, &t);
    // printf("CMD: %d\n", ret);
}

void st7796_send_data(uint8_t data) {
    // D/C must be HIGH
    spi_transaction_t t = {
       .length = 8,
       .tx_buffer = &data,
       .user = (void*)1,
    };
    /* esp_err_t ret = */ spi_device_transmit(st7796_handle, &t);
    // printf("DATA: %d\n", ret);
}

void st7796_send_color(uint16_t color) {
    /* uint16_t c1 = color << 8; */
    /* uint16_t c2 = color >> 8; */
    /* color = c1 | c2; */
    color = SPI_SWAP_DATA_TX(color, 16);
    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = &color,
        .user = (void*)1,
    };
    spi_device_transmit(st7796_handle, &t);
}

void st7796_send_color24(uint8_t red, uint8_t green, uint8_t blue) {
    uint8_t color[3] = {red, green, blue};
    spi_transaction_t t = {
        .length = 24,
        .tx_buffer = color,
        .user = (void*)1,
    };
    spi_device_transmit(st7796_handle, &t);
}

void st7796_init() {

    /* Hardware Reset */
    gpio_set_level(ST7796_RST, 0);
    vTaskDelay(10 / portTICK_PERIOD_MS);
    gpio_set_level(ST7796_RST, 1);
    vTaskDelay(120 / portTICK_PERIOD_MS);

    /* Software Reset (SWRESET) - page 141 */
    st7796_send_command(0x01);
    vTaskDelay(120 / portTICK_PERIOD_MS);

    /* Sleep Out (SLPOUT) - page 160 */
    st7796_send_command(0x11);
    vTaskDelay(120 / portTICK_PERIOD_MS);

    /* Normal Mode On (NORON) - page 164 */
    st7796_send_command(0x13);

    /* Idle Mode Off (IDMOFF) - page 187 */
    st7796_send_command(0x38);

    /* Memory Data Access Control (MADCTL) - page 183
        * Orientations with B-G-R order:
        * Mode 0: 0x28 -> Landscape; Quadrant IV
        * Mode 1: 0xE8 -> Alt landscape; Quadrant IV
        * Mode 2: 0x48 -> Portrait; Quadrant IV
        * Mode 3: 0x88 -> Alt portraid; Quadrant IV
    */
    st7796_send_command(0x36);
    st7796_send_data(0x28);

    /* Interface Pixel Format (COLMOD) - page 190 */
    st7796_send_command(0x3A);
    st7796_send_data(0x55); // 16-bit color mode (send two bytes)
    // st7796_send_data(0x66); // 18-bit color mode (send three bytes)
    // st7796_send_data(0x68); // 24-bit color mode (send three bytes)

    /* Display Inversion Off (INVOFF) - page 165 */
    st7796_send_command(0x20);

    /* Display Inversion On (INVON) - page 166 */
    // st7796_send_command(0x21);

    /* Column Address Set (CASET) - page 170
        * X values
    */
    st7796_send_command(0x2A);
    st7796_send_data(0x00);
    st7796_send_data(0x00);
    st7796_send_data((SCREEN_WIDTH - 1) >> 8);
    st7796_send_data((SCREEN_WIDTH - 1) & 0xFF);

    /* Row Address Set (RASET) - page 172
        * Y values
    */
    st7796_send_command(0x2B);
    st7796_send_data(0x00);
    st7796_send_data(0x00);
    st7796_send_data((SCREEN_HEIGHT - 1) >> 8);
    st7796_send_data((SCREEN_HEIGHT - 1) & 0xFF);

    /* Display On (DISPON) - page 169 */
    st7796_send_command(0x29);
}

void st7796_draw_pixel(int x, int y, uint16_t color) {
    /* CASET */
    st7796_send_command(0x2A);
    st7796_send_data(x >> 8);
    st7796_send_data(x & 0xFF);
    st7796_send_data(x >> 8);
    st7796_send_data(x & 0xFF);

    /* RASET */
    st7796_send_command(0x2B);
    st7796_send_data(y >> 8);
    st7796_send_data(y & 0xFF);
    st7796_send_data(y >> 8);
    st7796_send_data(y & 0xFF);

    /* RAMWR */
    st7796_send_command(0x2C);
    st7796_send_color(color);

}

void st7796_draw_image(int x, int y, int width, int height, const uint16_t* image) {
    /* Column Address Set (CASET) - page 170
        * X values
    */
    st7796_send_command(0x2A);
    st7796_send_data(x >> 8);
    st7796_send_data(x & 0xFF);
    st7796_send_data(((x + width) - 1) >> 8);
    st7796_send_data(((x + width) - 1) & 0xFF);

    /* Row Address Set (RASET) - page 172
        * Y values
    */
    st7796_send_command(0x2B);
    st7796_send_data(y >> 8);
    st7796_send_data(y & 0xFF);
    st7796_send_data(((y + height) - 1) >> 8);
    st7796_send_data(((y + height) - 1) & 0xFF);

    st7796_send_command(0x2C);
    /* for (int i = 0; i < x*y; i++) { */
    /*     st7796_send_color(image[i]); */
    /* } */

    spi_transaction_t t = {
        .length = width*height*16,
        .tx_buffer = image,
        .user = (void*)1,
    };
    spi_device_transmit(st7796_handle, &t);

}

void st7796_draw_image_center(int x, int y, int width, int height, const uint16_t* image) {
    x = x - width/2;
    y = y - height/2;
    /* Column Address Set (CASET) - page 170
        * X values
    */
    st7796_send_command(0x2A);
    st7796_send_data(x >> 8);
    st7796_send_data(x & 0xFF);
    st7796_send_data(((x + width) - 1) >> 8);
    st7796_send_data(((x + width) - 1) & 0xFF);

    /* Row Address Set (RASET) - page 172
        * Y values
    */
    st7796_send_command(0x2B);
    st7796_send_data(y >> 8);
    st7796_send_data(y & 0xFF);
    st7796_send_data(((y + height) - 1) >> 8);
    st7796_send_data(((y + height) - 1) & 0xFF);

    st7796_send_command(0x2C);
    /* for (int i = 0; i < x*y; i++) { */
    /*     st7796_send_color(image[i]); */
    /* } */

    spi_transaction_t t = {
        .length = width*height*16,
        .tx_buffer = image,
        .user = (void*)1,
    };
    spi_device_transmit(st7796_handle, &t);

}

/* Set column value (X value; horizontal) */
// intended to be called by new render library
void caset(int start_col, int end_col) {
    /* CASET */
    st7796_send_command(0x2A);
    st7796_send_data(start_col >> 8);
    st7796_send_data(start_col & 0xFF);
    st7796_send_data(end_col >> 8);
    st7796_send_data(end_col & 0xFF);
}

/* Set row value (Y value; vertical) */
// intended to be called by new render library
void raset(int start_row, int end_row) {
    /* RASET */
    st7796_send_command(0x2B);
    st7796_send_data(start_row >> 8);
    st7796_send_data(start_row & 0xFF);
    st7796_send_data(end_row >> 8);
    st7796_send_data(end_row & 0xFF);
}

// intended to be called by new render library
void ramwr() {
    st7796_send_command(0x2C);
}

void st7796_render_frame(uint16_t* frame_buffer, int row_count) {
    for (int i = 0; i < row_count; i++) {
        /* Column Address Set (CASET) - page 170
            * X values
        */
        st7796_send_command(0x2A);
        st7796_send_data(0x00);
        st7796_send_data(0x00);
        st7796_send_data((SCREEN_WIDTH - 1) >> 8);
        st7796_send_data((SCREEN_WIDTH - 1) & 0xFF);

        /* Row Address Set (RASET) - page 172
            * Y values
        */
        st7796_send_command(0x2B);
        st7796_send_data((SCREEN_HEIGHT/row_count * i) >> 8);
        st7796_send_data((SCREEN_HEIGHT/row_count * i) & 0xFF);
        st7796_send_data((SCREEN_HEIGHT/row_count * (i + 1) - 1) >> 8);
        st7796_send_data((SCREEN_HEIGHT/row_count * (i + 1) - 1) & 0xFF);

        st7796_send_command(0x2C);
        spi_transaction_t t = {
                .length = SCREEN_WIDTH*(SCREEN_HEIGHT/row_count)*16,
                .tx_buffer = &frame_buffer[i*(SCREEN_HEIGHT/row_count)*SCREEN_WIDTH],
                .user = (void*)1,
        };
        spi_device_transmit(st7796_handle, &t);
    }
}

void st7796_render_window(uint16_t* buf, int x, int y, int width, int height) {

    if (x + width >= SCREEN_WIDTH) { return; }

    uint16_t* window = heap_caps_malloc(width*height*2, MALLOC_CAP_DMA);
    int index = SCREEN_WIDTH * y + x;
    for (int i = 0; i < width*height; i++) {
        if (i % width == 0 && i) { index = index - width + SCREEN_WIDTH; }
        window[i] = buf[index];
        index++;
    }

    /* Column Address Set (CASET) - page 170  */
    st7796_send_command(0x2A);
    st7796_send_data(x >> 8);
    st7796_send_data(x & 0xFF);
    st7796_send_data((x + width - 1) >> 8);
    st7796_send_data((x + width - 1) & 0xFF);

    /* Row Address Set (RASET) - page 172 */
    st7796_send_command(0x2B);
    st7796_send_data(y >> 8);
    st7796_send_data(y & 0xFF);
    st7796_send_data((y + height - 1) >> 8);
    st7796_send_data((y + height - 1) & 0xFF);

    st7796_send_command(0x2C);
    spi_transaction_t t = {
            .length = width*height*16,
            .tx_buffer = window,
            .user = (void*)1,
    };
    spi_device_transmit(st7796_handle, &t);
    heap_caps_free(window);
}

void st7796_cross_render(uint16_t* buf, int x, int y, int width, int height, int margin) {
    // Vertical Window w/ margins
    // st7796_render_window(buf, x, 0, width, SCREEN_HEIGHT);
    st7796_render_window(buf, x, y - margin, width, height + margin*2);
    // Horizontal Window w/ margins
    // st7796_render_window(buf, 0, y, SCREEN_WIDTH, height);
    st7796_render_window(buf, x - margin, y, width + margin*2, height);
}

// void st7796_box_render() {}
/*
** These next two functions need to be tweaked since it seems there is no case for image[i] where i = 0, so we're skipping
** the first color in the image.
** Now moved to GFX library... keeping here until published.
*/

/*
void add_to_buffer(const uint16_t* image, uint16_t* frame_buffer, int x, int y, int width, int height) {
    int index = SCREEN_WIDTH * y + x;
    for (int i = 0; i < width*height; i++) {
        if (i % width == 0 && i) { index = index - width + SCREEN_WIDTH; }
        frame_buffer[index] = image[i];
        index++;
    }
}

void add_to_buffer_trans(const uint16_t* image, uint16_t* frame_buffer, int x, int y, int width, int height, uint16_t transparency) {
    int index = SCREEN_WIDTH * y + x;
    for (int i = 0; i < width*height; i++) {
        if (i % width == 0 && i) { index = index - width + SCREEN_WIDTH; }
        if (image[i] == transparency) { index++; continue; } // modify to check global background buffer
        frame_buffer[index] = image[i];
        index++;
    }
}
*/
