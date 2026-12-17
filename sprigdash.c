
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/pwm.h"
#include <stdint.h>
#include <stdbool.h>

// Sprig hardware pins
#define TFT_CS 20
#define TFT_DC 22
#define TFT_RST 26
#define TFT_SCK 18
#define TFT_TX 19

#define BTN_W 5
#define BTN_A 6
#define BTN_S 7
#define BTN_D 8

#define WIDTH 128
#define HEIGHT 160

#define BLACK 0x0000
#define WHITE 0xFFFF
#define CYAN  0x07FF
#define YELLOW 0xFFE0
#define RED 0xF800

#define GROUND 135

static float player_y = GROUND - 10;
static float velocity = 0;
static float obstacle_x = WIDTH;
static int score = 0;
static bool dead = false;

static inline void command(uint8_t c) {
    gpio_put(TFT_CS, 0);
    gpio_put(TFT_DC, 0);
    spi_write_blocking(spi0, &c, 1);
    gpio_put(TFT_CS, 1);
}

static inline void data(uint8_t d) {
    gpio_put(TFT_CS, 0);
    gpio_put(TFT_DC, 1);
    spi_write_blocking(spi0, &d, 1);
    gpio_put(TFT_CS, 1);
}

static void pixel(int x, int y, uint16_t color) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return;

    command(0x2A);
    data(0); data(x);
    data(0); data(x);

    command(0x2B);
    data(0); data(y);
    data(0); data(y);

    command(0x2C);
    gpio_put(TFT_CS, 0);
    gpio_put(TFT_DC, 1);
    uint8_t b[2] = {color >> 8, color & 255};
    spi_write_blocking(spi0, b, 2);
    gpio_put(TFT_CS, 1);
}

static void rect(int x, int y, int w, int h, uint16_t c) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            pixel(i, j, c);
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

    command(0x01);
    sleep_ms(150);
    command(0x11);
    sleep_ms(120);
    command(0x3A);
    data(0x05);
    command(0x36);
    data(0x58);
    command(0x29);
}

static void clear(void) {
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            pixel(x, y, BLACK);
}

static void render(void) {
    clear();

    // Ground
    rect(0, GROUND, WIDTH, 2, WHITE);

    // Player
    rect(20, (int)player_y, 10, 10, CYAN);

    // Obstacle
    rect((int)obstacle_x, GROUND - 12, 12, 12, RED);

    // Score bar
    rect(0, 0, score % WIDTH, 3, YELLOW);
}

int main(void) {
    stdio_init_all();

    gpio_init(BTN_W);
    gpio_set_dir(BTN_W, GPIO_IN);
    gpio_pull_up(BTN_W);

    display_init();

    while (true) {
        if (dead) {
            if (!gpio_get(BTN_W)) {
                player_y = GROUND - 10;
                velocity = 0;
                obstacle_x = WIDTH;
                score = 0;
                dead = false;
            }
            render();
            sleep_ms(30);
            continue;
        }

        if (!gpio_get(BTN_W) && player_y >= GROUND - 10)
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

        render();
        sleep_ms(16);
    }
}

