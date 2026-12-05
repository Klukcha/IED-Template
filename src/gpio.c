
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include "gpio.h"


#include <gpiod.h>


#define GPIO_PIN_COUNT 4
#define GPIO_DEBOUNCE_TICKS 3

static const unsigned gpio_line_offsets[GPIO_PIN_COUNT] = { 68, 110, 11, 12 };
static const char    *gpio_chip_name = "/dev/gpiochip1";

/*v2*/

struct gpio_ctx  
{
    struct gpiod_chip         *chip;
    struct gpiod_line_request *request;

    bool     pins[GPIO_PIN_COUNT];
    bool     raw_prev[GPIO_PIN_COUNT];
    unsigned stable_cnt[GPIO_PIN_COUNT];
    bool     changed;
};

/*v2*/

static bool gpio_read_raw(const gpio_ctx *ctx, unsigned index)
{
    enum gpiod_line_value val =
        gpiod_line_request_get_value(ctx->request, gpio_line_offsets[index]);
    return (val == GPIOD_LINE_VALUE_ACTIVE);
}

/*v2*/

gpio_ctx *gpio_init(void)
{
    gpio_ctx *ctx = (gpio_ctx *) calloc(1, sizeof(gpio_ctx));
    if (ctx == NULL) return NULL;

    ctx->chip = gpiod_chip_open(gpio_chip_name);
    if (ctx->chip == NULL) {
        printf("[GPIO] failed to open %s\n", gpio_chip_name);
        free(ctx);
        return NULL;
    }

    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);

    struct gpiod_line_config *line_cfg = gpiod_line_config_new();
    for (unsigned i = 0; i < GPIO_PIN_COUNT; i++) {
        gpiod_line_config_add_line_settings(line_cfg,
                                           &gpio_line_offsets[i], 1, settings);
    }

    struct gpiod_request_config *req_cfg = gpiod_request_config_new();
    gpiod_request_config_set_consumer(req_cfg, "ied_exe");

    ctx->request = gpiod_chip_request_lines(ctx->chip, req_cfg, line_cfg);

    gpiod_request_config_free(req_cfg);
    gpiod_line_config_free(line_cfg);
    gpiod_line_settings_free(settings);

    if (ctx->request == NULL) {
        printf("[GPIO] failed to request lines\n");
        gpiod_chip_close(ctx->chip);
        free(ctx);
        return NULL;
    }
    printf("[GPIO] init OK (v2, chip=%s)\n", gpio_chip_name);
    return ctx;
}

bool gpio_get_pin(const gpio_ctx *ctx, unsigned index)
{
    if (ctx == NULL || index >= GPIO_PIN_COUNT) {
        return false;
    }
    return ctx->pins[index];
}

void gpio_tick(gpio_ctx *ctx)
{
    if (ctx == NULL) {
        return;
    }

    for (unsigned i = 0; i < GPIO_PIN_COUNT; i++) {
        bool raw = gpio_read_raw(ctx, i);

        if (raw == ctx->raw_prev[i]) {
            if (ctx->stable_cnt[i] < GPIO_DEBOUNCE_TICKS) {
                ctx->stable_cnt[i]++;
            }
        } else {
            ctx->raw_prev[i] = raw;
            ctx->stable_cnt[i] = 0;
        }

        if (ctx->stable_cnt[i] >= GPIO_DEBOUNCE_TICKS &&
            ctx->pins[i] != raw) {
            ctx->pins[i] = raw;
            ctx->changed = true;
        }
    }
}

bool gpio_changed(gpio_ctx *ctx)
{
    if (ctx == NULL) {
        return false;
    }
    bool b = ctx->changed;
    ctx->changed = false;
    return b;
}

/*v2*/

void gpio_destroy(gpio_ctx *ctx)
{
    if (ctx == NULL) return;
    if (ctx->request) gpiod_line_request_release(ctx->request);
    if (ctx->chip)    gpiod_chip_close(ctx->chip);
    free(ctx);
}
