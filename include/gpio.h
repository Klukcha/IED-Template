#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>

/* Непрозрачный контекст модуля GPIO. Полное определение — в gpio.c. */
typedef struct gpio_ctx gpio_ctx;

/* Запросить 4 линии как входы (кнопки).
 * Возвращает ctx или NULL при ошибке (нет чипа, линия занята, нет прав). */
gpio_ctx *gpio_init(void);

/* Стабильное состояние пина (index 0..3). При неверном index или NULL — false. */
bool gpio_get_pin(const gpio_ctx *ctx, unsigned index);

/* Опрос входов + антидребезг. Вызывается из main-цикла, без sleep. */
void gpio_tick(gpio_ctx *ctx);

/* Было ли изменение стабильных состояний с прошлого вызова.
 * Семантика "прочитал и сбросил": вернёт true ровно один раз на серию изменений. */
bool gpio_changed(gpio_ctx *ctx);

/* Освободить линии и чип. */
void gpio_destroy(gpio_ctx *ctx);

#endif /* GPIO_H */