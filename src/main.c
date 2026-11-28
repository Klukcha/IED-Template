#include <stdio.h>
#include <signal.h>

#include "goose.h"
#include "hal_thread.h"

static volatile sig_atomic_t running = 1;

static void sigint_handler(int sig)
{
    (void) sig;
    running = 0;
}

int main(int argc, char **argv)
{
    const char *interface = (argc > 1) ? argv[1] : "eth0";
    printf("Using interface %s\n", interface);

    void *ctx = goose_init(interface);
    if (ctx) {
        signal(SIGINT, sigint_handler);
        
        while (running) {
            
            goose_tick(ctx);
            Thread_sleep(1); /* РїРµСЂРёРѕРґ РїСЂРѕРІРµСЂРєРё вЂ” 100 РјСЃ */
        }
        goose_destroy(ctx);
    } else {
        printf("Failed to create GOOSE publisher\n");
    }
    return 0;
}