
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdint.h>
#include <stdbool.h>

#define TFT_CS  20
#define TFT_DC  22
#define TFT_RST 26
#define TFT_SCK 18
#define TFT_TX  19

#define BTN_W 5

#define WIDTH 128
#define HEIGHT 160
#define GROUND 135

#define BLACK  0x0000
#define WHITE  0xFFFF
#define CYAN   0x07FF
#define YELLOW 0xFFE0
#define RED    0xF800

static float player_y = GROUND - 10;
static float velocity = 0;
static float obstacle_x = WIDTH;
static int score = 0;
static bool dead = false;
static bool was_pressed = false;

static void cmd(uint8_t c) {
    gpio_put(TFT_DC, 0);
    spi_write_blocking(spi0, &c, 1);
}

static void dat(uint8_t d) {
    gpio_put(TFT_DC, 1);
    spi_write_blocking(spi0, &d, 1);
}

static void window(int x, int y, int w, int h) {
    gpio_put(TFT_CS, 0);

    cmd(0x2A);
    dat(0); dat(x);
    dat(0); dat(x + w - 1);

    cmd(0x2B);
    dat(0); dat(y);
    dat(0); dat(y + h - 1);

    cmd(0x2C);
    gpio_put(TFT_DC, 1);
}

static void fill(uint16_t color, int count) {
    uint8_t buf[256];

    for (int i = 0; i < 256; i += 2) {
        buf[i] = color >> 8;
        buf[i + 1] = color & 255;
    }

    while (count > 0) {
        int n = count > 128 ? 128 : count;
        spi_write_blocking(spi0, buf, n * 2);
        count -= n;
    }
}

static void rect(int x, int y, int w, int h, uint16_t color) {
    if (x < 0 || y < 0 || x + w > WIDTH || y + h > HEIGHT)
        return;

    window(x, y, w, h);
    fill(color, w * h);
    gpio_put(TFT_CS, 1);
}

static void clear(void) {
    rect(0, 0, WIDTH, HEIGHT, BLACK);
}

static void display_init(void) {
    spi_init(spi0, 30000000);

    gpio_set_function(TFT_SCK, GPIO_FUNC_SPI);
    gpio_set_function(TFT_TX, GPIO_FUNC_SPI);

    gpio_init(TFT_CS);
    gpio_set_dir(TFT_CS, GPIO_OUT);
    gpio_put(TFT_CS, 1);

    gpio_init(TFT_DC);
    gpio_set_dir(TFT_DC, GPIO_OUT);

    gpio_init(TFT_RST);
    gpio_set_dir(TFT_RST, GPIO_OUT);

    gpio_put(TFT_RST, 0);
    sleep_ms(20);
    gpio_put(TFT_RST, 1);
    sleep_ms(120);

    gpio_put(TFT_CS, 0);
    cmd(0x01);
    gpio_put(TFT_CS, 1);
    sleep_ms(150);

    gpio_put(TFT_CS, 0);
    cmd(0x11);
    gpio_put(TFT_CS, 1);
    sleep_ms(120);

    gpio_put(TFT_CS, 0);
    cmd(0x3A);
    dat(0x05);
    gpio_put(TFT_CS, 1);

    gpio_put(TFT_CS, 0);
    cmd(0x36);
    dat(0x58);
    gpio_put(TFT_CS, 1);

    gpio_put(TFT_CS, 0);
    cmd(0x29);
    gpio_put(TFT_CS, 1);
}

static void render(void) {
    clear();

    rect(0, GROUND, WIDTH, 2, WHITE);
    rect(20, (int)player_y, 10, 10, CYAN);
    rect((int)obstacle_x, GROUND - 12, 12, 12, RED);

    int bar = score % WIDTH;
    if (bar > 0)
        rect(0, 0, bar, 3, YELLOW);
}

int main(void) {
    stdio_init_all();

    gpio_init(BTN_W);
    gpio_set_dir(BTN_W, GPIO_IN);
    gpio_pull_up(BTN_W);

    display_init();

    while (true) {
        bool pressed = !gpio_get(BTN_W);
        bool jump = pressed && !was_pressed;
        was_pressed = pressed;

        if (dead) {
            if (jump) {
                player_y = GROUND - 10;
                velocity = 0;
                obstacle_x = WIDTH;
                score = 0;
                dead = false;
            }
        } else {
            if (jump && player_y >= GROUND - 10)
                velocity = -5.5f;

            velocity += 0.28f;
            player_y += velocity;

            if (player_y > GROUND - 10) {
                player_y = GROUND - 10;
                velocity = 0;
            }

            obstacle_x -= 2.5f;

            if (obstacle_x < -12) {
                obstacle_x = WIDTH;
                score++;
            }

            if (obstacle_x < 30 &&
                obstacle_x + 12 > 20 &&
                player_y + 10 > GROUND - 12)
                dead = true;
        }

        render();
        sleep_ms(16);
    }
}
