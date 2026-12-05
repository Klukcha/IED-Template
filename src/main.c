#include <stdio.h>
#include <signal.h>

#include "goose.h"
#include "gpio.h"
#include "hal_thread.h"

static volatile sig_atomic_t running = 1;

static void sigint_handler(int sig)
{
    (void)sig;
    running = 0;
}

int main(int argc, char **argv)
{
    const char *interface = (argc > 1) ? argv[1] : "eth0";
    printf("Using interface %s\n", interface);

    void *ctx = goose_init(interface);
    if (ctx)
    {
        gpio_ctx *gpio = gpio_init();
        if (gpio == NULL)
        {
            printf("[GPIO] init failed, running without GPIO\n");
        }

        signal(SIGINT, sigint_handler);

        while (running)
        {
            gpio_tick(gpio);
            if (gpio_changed(gpio))
            {
                printf("[GPIO] pins=%d %d %d %d -> goose_set_pin x4\n",
                       gpio_get_pin(gpio, 0), gpio_get_pin(gpio, 1),
                       gpio_get_pin(gpio, 2), gpio_get_pin(gpio, 3));
                for (unsigned i = 0; i < 4; i++)
                {
                    goose_set_pin(ctx, i, gpio_get_pin(gpio, i));
                }

                goose_tick(ctx);
                Thread_sleep(10);
            }

            goose_destroy(gpio);
            goose_destroy(ctx);
        }
        return 0;
    }
}