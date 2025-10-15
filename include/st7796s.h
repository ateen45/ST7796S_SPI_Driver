#ifndef _ST7796S_H_
#define _ST7796S_H_

#include "driver/spi_master.h"
#include "driver/gpio.h"

/* SPI Host */
#define LCD_HOST SPI2_HOST

/* LCD pins configuration */
#define ST7796_MISO 13
#define ST7796_MOSI 11
#define ST7796_CS   10
#define ST7796_DC   15
#define ST7796_SCLK 12
#define ST7796_RST  16
#define ST7796_BKLT 17 // aka LED on LCD board

/* LCD settings configuration */
#define SCREEN_WIDTH  480 // switch if vertical
#define SCREEN_HEIGHT 320

/* SPI global variables */
extern gpio_config_t st7796_gpio;
extern spi_bus_config_t spi_bus;
extern spi_device_interface_config_t st7796_dev;
extern spi_device_handle_t st7796_handle;

/* SPI transaction callback that sets D/C pin HIGH or LOW */
void spi_callback(spi_transaction_t*);

/* Setup for non-SPI GPIO */
void gpio_setup();

/* SPI bus setup
 * should this be part of a separate component? Handled in main?
 * */
void spi_bus_setup();

/* Setup for SPI device (ST7796 LCD) */
void spi_dev_setup();

/* LCD setup. Calls gpio config, bus initialization, and spi add device */
void st7796_setup();

/* Sends command to device handle */
void st7796_send_command(uint8_t);
/* Sends data/parameters to device handle */
void st7796_send_data(uint8_t);
/* Sends 16 bit color to device */
void st7796_send_color(uint16_t color);

/* Sends 24 bit color to device */
void st7796_send_color24(uint8_t red, uint8_t green, uint8_t blue);

/* Initialization sequence */
void st7796_init();

/* Draw pixel function */
void st7796_draw_pixel(int x, int y, uint16_t color);

void st7796_draw_image(int x, int y, int width, int height, const uint16_t* image);

void st7796_draw_image_center(int x, int y, int width, int height, const uint16_t* image);

void caset(int start_col, int end_col);

void raset(int start_row, int end_row);

void ramwr();

void st7796_render_frame(uint16_t*, int);

void st7796_render_window(uint16_t* buf, int x, int y, int width, int height);

void st7796_cross_render(uint16_t* buf, int x, int y, int width, int height, int margin);

// void st7796_box_render(uint16_t* buf, int x, int y, int width, int height, int margin);

// void add_to_buffer(const uint16_t* image, uint16_t* frame_buffer, int x, int y, int width, int height);

// void add_to_buffer_trans(const uint16_t* image, uint16_t* frame_buffer, int x, int y, int width, int height, uint16_t);

#endif
