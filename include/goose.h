#ifndef GOOSE_H
#define GOOSE_H

#include <stdbool.h>

/* Число значений в датасете (будут соответствовать 4 GPIO-пинам) */
#define GOOSE_PIN_COUNT 4

/*
 * Контекст модуля. Полное определение находится в goose.c,
 * здесь только forward declaration. Внешний API работает через void *ctx.
 */
typedef struct goose_ctx goose_ctx;

/* Создать издателя и датасет. Возвращает ctx или NULL при ошибке. */
void *goose_init(const char *interface);

/* Изменить значение датасета (index 0..3). Фрейм НЕ отправляется. */
void goose_set_pin(void *ctx, unsigned index, bool value);

/* Прочитать значение датасета (index 0..3). При неверном index — false. */
bool goose_get_pin(const void *ctx, unsigned index);

/* Проверить срок отправки и при необходимости опубликовать GOOSE. */
void goose_tick(void *ctx);

/* Освободить все ресурсы. */
void goose_destroy(void *ctx);

#endif /* GOOSE_H */