#ifndef BIGINT_MATH_H
#define BIGINT_MATH_H

#include "bigint.h"

void bigint_mod(bigint_t *result, const bigint_t *A, const bigint_t *B);
// остаток от деления А на В

void bigint_mod_exp(bigint_t *result, const bigint_t *base, const bigint_t *exp, const bigint_t *mod);
// возведение в степень по модулю: (base ^ exp) mod mod

void bigint_divmod(bigint_t *quot, bigint_t *rem, const bigint_t *A, const bigint_t *B);
int bigint_mod_inv(bigint_t *result, const bigint_t *a, const bigint_t *m);
/*
    1 — успех, 0 — обратного нет (НОД != 1)
    для генерации ключа нужен обратный элемент по модулю: d = e^{-1} mod φ(n)
    для этого нужен деление с остатком (расширенный Евклид), а не только остаток
*/

int bigint_is_prime(const bigint_t *number, int iterations); // проверка на простоту числа (тест Миллера-Рабина)
/*
    проверка числа на простоту с помощью теста Миллера-Рабина
    iterations - количество итераций теста (чем больше, тем точнее)
    возвращает 1 если число простое, 0 если составное
*/

#endif