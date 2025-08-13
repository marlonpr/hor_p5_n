#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
//#include "esp_rom/ets_sys.h"
#include <string.h>

//------------------ CONFIG ------------------//
#define PANEL_WIDTH   64
#define PANEL_HEIGHT  32
#define NUM_PANELS    4    // Change this for N panels

#define WIDTH   (PANEL_WIDTH * NUM_PANELS)
#define HEIGHT  PANEL_HEIGHT

#define PIN_R1 GPIO_NUM_2
#define PIN_G1 GPIO_NUM_4
#define PIN_B1 GPIO_NUM_5
#define PIN_R2 GPIO_NUM_18
#define PIN_G2 GPIO_NUM_19
#define PIN_B2 GPIO_NUM_25
#define PIN_CLK GPIO_NUM_13
#define PIN_LAT GPIO_NUM_12
#define PIN_OE GPIO_NUM_14
#define PIN_A GPIO_NUM_15
#define PIN_B GPIO_NUM_33
#define PIN_C GPIO_NUM_23
//--------------------------------------------//

//------------------ BUFFERS -----------------//
static uint8_t framebufferA[HEIGHT][WIDTH];
static uint8_t framebufferB[HEIGHT][WIDTH];

static volatile uint8_t (*front_buffer)[WIDTH] = framebufferA;
static volatile uint8_t (*back_buffer)[WIDTH]  = framebufferB;

//------------------ PIN INIT ----------------//
void init_pins(void) {
    uint64_t mask = (1ULL<<PIN_R1) | (1ULL<<PIN_G1) | (1ULL<<PIN_B1)
                  | (1ULL<<PIN_R2) | (1ULL<<PIN_G2) | (1ULL<<PIN_B2)
                  | (1ULL<<PIN_A) | (1ULL<<PIN_B) | (1ULL<<PIN_C)
                  | (1ULL<<PIN_CLK)| (1ULL<<PIN_LAT)| (1ULL<<PIN_OE);

    gpio_config_t io_conf = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_down_en = 0,
        .pull_up_en = 0,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    gpio_set_level(PIN_OE, 1);
    gpio_set_level(PIN_LAT, 0);
    gpio_set_level(PIN_CLK, 0);
}

//---------------- PIXEL FUNCTIONS -------------//
void set_pixel(int x, int y, int r, int g, int b) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    uint8_t color = (r ? 0x01 : 0) | (g ? 0x02 : 0) | (b ? 0x04 : 0);
    back_buffer[y][x] = color;
}

void clear_back_buffer(void) {
    memset((void *)back_buffer, 0, WIDTH * HEIGHT);
}

void swap_buffers(void) {
    uint8_t (*tmp)[WIDTH] = (uint8_t (*)[WIDTH])front_buffer;
    front_buffer = back_buffer;
    back_buffer = tmp;
}

//--------------- REFRESH TASK ----------------//
void refresh_display_task(void *arg) {
    int scan_rows = PANEL_HEIGHT / 4; // 1/4 scan

    while (true) {
        for (int row = 0; row < scan_rows; row++) {
            gpio_set_level(PIN_OE, 1);
            esp_rom_delay_us(5);

            gpio_set_level(PIN_A, row & 0x01);
            gpio_set_level(PIN_B, (row >> 1) & 0x01);
            gpio_set_level(PIN_C, (row >> 2) & 0x01);

            for (int col = 0; col < PANEL_WIDTH * NUM_PANELS * 2; col++) {
                int panel_index = col / PANEL_WIDTH; // 0..2N-1
                int local_x = col % PANEL_WIDTH;
                int framebuffer_x = (panel_index / 2) * PANEL_WIDTH + local_x;

                int y1 = (panel_index % 2) ? row : row + 8;
                int y2 = y1 + 16;

                uint8_t pix1 = (y1 < HEIGHT) ? front_buffer[y1][framebuffer_x] : 0;
                uint8_t pix2 = (y2 < HEIGHT) ? front_buffer[y2][framebuffer_x] : 0;

                gpio_set_level(PIN_R1, (pix1 >> 0) & 1);
                gpio_set_level(PIN_G1, (pix1 >> 1) & 1);
                gpio_set_level(PIN_B1, (pix1 >> 2) & 1);

                gpio_set_level(PIN_R2, (pix2 >> 0) & 1);
                gpio_set_level(PIN_G2, (pix2 >> 1) & 1);
                gpio_set_level(PIN_B2, (pix2 >> 2) & 1);

                gpio_set_level(PIN_CLK, 1);
                gpio_set_level(PIN_CLK, 0);
            }

            gpio_set_level(PIN_LAT, 1);
            gpio_set_level(PIN_LAT, 0);
            gpio_set_level(PIN_OE, 0);
            esp_rom_delay_us(120);
        }
    }
}

//------------------ MAIN --------------------//
void app_main(void) {
    init_pins();
              // Make visible

    // Start refresh task on core 0
    xTaskCreate(refresh_display_task, "refresh_task", 4096, NULL, 1, NULL);

int x = 0;

    while (true) {
    clear_back_buffer();

    // Example: draw some pixels
    set_pixel(10, 5, 1, 0, 0);     // Red
    set_pixel(70, 20, 0, 1, 0);    // Green
    set_pixel(130, 10, 0, 0, 1);   // Blue (on panel 3 if NUM_PANELS>=3)
	set_pixel(220, 20, 1, 0, 1);   // Blue (on panel 3 if NUM_PANELS>=3)


        //clear_back_buffer();
        set_pixel(x , 5, 1, 1, 0); // Yellow moving dot
        //wap_buffers();
        x++;
		if (x > 256)
			x = 0;


    swap_buffers();   
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}


/*

*/
