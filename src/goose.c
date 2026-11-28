#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

#include "mms_value.h"
#include "goose_publisher.h"
#include "hal_time.h"

#include "goose.h"

#define GOOSE_PUBLISH_INTERVAL_MS 1000
#define GOOSE_DELAY_COUNT 8

static const uint32_t goose_delays_ms[GOOSE_DELAY_COUNT] = {4, 4, 4, 4, 8, 16, 32, 1000};

/* Полное определение контекста — деталь реализации модуля */
struct goose_ctx
{
    GoosePublisher publisher;               /* издатель libiec61850 */
    LinkedList     dataSet;                 /* набор данных: 4 MmsValue (BOOLEAN) */
    MmsValue      *values[GOOSE_PIN_COUNT]; /* быстрый доступ к элементам датасета */
    bool           pins[GOOSE_PIN_COUNT];   /* текущее состояние значений датасета */
    bool           started;                 /* был ли первый вызов tick */
    uint8_t        step;                    /* индекс в goose_delays_ms */
    uint64_t       nextPublishMs;           /* время последней отправки, мс */
};

void *goose_init(const char *interface)
{
    goose_ctx *ctx = (goose_ctx *) calloc(1, sizeof(goose_ctx));
    if (ctx == NULL) {
        return NULL;
    }

    /* Датасет из 4 BOOLEAN, пока все false */
    ctx->dataSet = LinkedList_create();
    for (unsigned i = 0; i < GOOSE_PIN_COUNT; i++) {
        ctx->pins[i] = false;
        ctx->values[i] = MmsValue_newBoolean(false);
        LinkedList_add(ctx->dataSet, ctx->values[i]);
    }

    CommParameters gooseCommParameters;
    gooseCommParameters.appId = 1000;
    gooseCommParameters.dstAddress[0] = 0x01;
    gooseCommParameters.dstAddress[1] = 0x0c;
    gooseCommParameters.dstAddress[2] = 0xcd;
    gooseCommParameters.dstAddress[3] = 0x01;
    gooseCommParameters.dstAddress[4] = 0x00;
    gooseCommParameters.dstAddress[5] = 0x01;
    gooseCommParameters.vlanId = 0;
    gooseCommParameters.vlanPriority = 4;

    ctx->publisher = GoosePublisher_create(&gooseCommParameters, interface);

    if (ctx->publisher == NULL) {
        printf("Failed to create GOOSE publisher. Reason can be that the Ethernet "
               "interface doesn't exist or root permission are required.\n");
        LinkedList_destroyDeep(ctx->dataSet,
                               (LinkedListValueDeleteFunction) MmsValue_delete);
        free(ctx);
        return NULL;
    }

    GoosePublisher_setGoCbRef(ctx->publisher, "GERA/LLN0$GO$gcbGERA");
    GoosePublisher_setConfRev(ctx->publisher, 1);
    GoosePublisher_setDataSetRef(ctx->publisher, "simpleIOGenericIO/LLN0$AnalogValues");
    GoosePublisher_setTimeAllowedToLive(ctx->publisher, 500);

    ctx->started = false;
    ctx->step = GOOSE_DELAY_COUNT - 1;
    ctx->nextPublishMs = 0;

    return ctx;
}


void goose_set_pin(void *ctx, unsigned index, bool value)
{
    goose_ctx *c = (goose_ctx *) ctx;

    if (c == NULL) {
        return;
    }
    if (index >= GOOSE_PIN_COUNT) {
        printf("goose_set_pin: invalid index %u (expected 0..%d)\n",
               index, GOOSE_PIN_COUNT - 1);
        return;
    }

    if (c->pins[index] == value) {
        return;
    }

    c->pins[index] = value;
    MmsValue_setBoolean(c->values[index], value);

    c->started = true;
    c->step = 0;
    c->nextPublishMs = Hal_getTimeInMs() + goose_delays_ms[c->step];
}

bool goose_get_pin(const void *ctx, unsigned index)
{
    const goose_ctx *c = (const goose_ctx *) ctx;

    if (c == NULL) {
        return false;
    }
    if (index >= GOOSE_PIN_COUNT) {
        printf("goose_get_pin: invalid index %u (expected 0..%d)\n",
               index, GOOSE_PIN_COUNT - 1);
        return false;
    }

    return c->pins[index];
}

void goose_tick(void *ctx)
{
    goose_ctx *c = (goose_ctx *) ctx;
    if (c == NULL) {
        return;
    }

    uint64_t now = Hal_getTimeInMs();

    /* Первый вызов — только запоминаем время */
    if (!c->started) {
        c->started = true;
        c->nextPublishMs = now + goose_delays_ms[c->step];
        return;
    }

    if (now >= c->nextPublishMs) {
        if (GoosePublisher_publish(c->publisher, c->dataSet) == -1) {
            printf("Error sending message!\n");
        }

        if (c->step < GOOSE_DELAY_COUNT - 1) {
            c->step++;
        }
        c->nextPublishMs = now + goose_delays_ms[c->step];
    }
}

void goose_destroy(void *ctx)
{
    goose_ctx *c = (goose_ctx *) ctx;
    if (c == NULL) {
        return;
    }

    if (c->publisher) {
        GoosePublisher_destroy(c->publisher);
    }

    /* Удаляет и список, и все MmsValue внутри него */
    LinkedList_destroyDeep(c->dataSet, (LinkedListValueDeleteFunction) MmsValue_delete);

    free(c);
}