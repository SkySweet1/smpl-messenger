#include "bigint_math.h"

void bigint_mod(bigint_t *result, const bigint_t *A, const bigint_t *B)
{
    if (bigint_is_zero(B))
    {
        bigint_init(result);

        return;
    }

    bigint_t rem;
    bigint_init(&rem);

    int bit_len_A = A->length * 32;

    while (bit_len_A > 0 && !bigint_get_bit(A, bit_len_A - 1))
    {
        bit_len_A--;
    }

    for (int i = bit_len_A - 1; i >= 0; i--)
    {
        bigint_shl(&rem, 1); // rem = rem << 1

        if (bigint_get_bit(A, i))
        {
            rem.limbs[0] |= 1;

            if (rem.length == 0)
            {
                rem.length = 1;
            }
        }

        if (bigint_cmp(&rem, B) >= 0)
        {
            bigint_sub(&rem, &rem, B);
        }
    }

    bigint_copy(result, &rem);
}
/*
остаток от деления (A (mod B)) - (теория Драгунова)

функция вычисляет сволько останеться если разделить огромное число А на число В

использует побитовое деление (сдвиг и вычитаение)
т к писать деление в столбик для массив не хочу

если В равно нулю то программа просто обнуляет результат

создаеться переменная rem (reminder - остаток) и онуляеться

вычисляеться bit_len_A
    отсекает ведущие нули чтобы найти самый старший значащий бит в числа А
    нужно чтоы не гонять цикл по пустым ячейкам памяти

    это происходит от самого старшего бита А вниз к младшему (ну типо слево направо как при чтении)
    bigint_shl(&rem, 1)
        сдвигает текущий остаток влево на 1 (умножает на 2) чтото типо дописываем нолик в конце
    Если текущий бит числа A равен 1, мы делаем
        rem.limbs[0] |= 1 -> прибавляем эту единицу к остатку)
    if (bigint_cmp(&rem, B) >= 0) -> если накопленный остаток стал больше или равен делителю B вычитаем B из остатка

в итоге в rem лежит остаток от деления который копируеться в result
*/

void bigint_mod_exp(bigint_t *result, const bigint_t *base, const bigint_t *exp, const bigint_t *mod)
{
    bigint_t res, base_mod, temp_mul;

    bigint_init(&res);
    bigint_from_int(&res, 1); // res = 1
    bigint_init(&base_mod);
    bigint_mod(&base_mod, base, mod);

    int bit_len_exp = exp->length * 32;

    while (bit_len_exp > 0 && !bigint_get_bit(exp, bit_len_exp - 1))
    {
        bit_len_exp--;
    }

    for (int i = 0; i < bit_len_exp; i++)
    {
        if (bigint_get_bit(exp, i))
        {
            bigint_mul(&temp_mul, &res, &base_mod);
            bigint_mod(&res, &temp_mul, mod);
        }

        bigint_mul(&temp_mul, &base_mod, &base_mod);
        bigint_mod(&base_mod, &temp_mul, mod);
    }

    bigint_copy(result, &res);
}
/*
напрямую возводить огромное число в огромную степерь нельзя поэтому будет использоваться алгоритм Square-and-Multiply (подсказал ДикСик)

как она работает
    инициализация
        res = 1 (сюда будем накапливать результат)

        base_mod = base mod mod - сразу берем базу по модулю чтобы числа были поменьше

    поиск старшего бита степени
        так же как и в первой функции вычисляеться bit_len_exp чтобы знать сколько бит в показателе стапени exp среди которых есть еденицы

    главный цикл (от младшего бита к старшему)
        программа идет по битам показателя стапени (справа налево)
            если текущий бит стпени равен 1
                res = (res * bade_mod) mod mod
                умножаем текущий результат на базу и берем по модулю

            возведение бащы в квадрат (выполняеться на каждом шаге)
                base_mod = (base_mod* base_mod) mod mod
                готовим базу для следующего бита степени
    результат
        когда цикл проходит все биты то в res лежит ответ (base ^ exp) mod mod который копируеться в result

вместо того чтобы перемножать base само на себя exp раз (что заняло бы миллионы лет для RSA) алгоритм
делает всего несколько умножений
количество операций равно количеству битов в показатели степени
именно поэтому RSA вообще работает так быстро
*/

// деление с остатком
void bigint_divmod(bigint_t *quot, bigint_t *rem, const bigint_t *A, const bigint_t *B)
{
    bigint_init(quot);
    bigint_init(rem);
    // обнуление выходов
    // если вызвать quot == A или rem == A/B
    // входы затрутся в mod_inv все переменные разные, там безопасно

    if (bigint_is_zero(B))
    {
        return;
    }
    // ну деление на ноль, оставляем quot = 0, rem = 0, просто защита

    bigint_t r;
    bigint_init(&r);
    // локальный акумулятор остатка - как я понял это просто временная переменная

    int bit_len_A = A->length * 32;

    while (bit_len_A > 0 && !bigint_get_bit(A, bit_len_A - 1))
    {
        bit_len_A--;
    }
    // нахождение реальной битовой длинны - отсекаем ведущие нули чтобы не крутить цикл по пустым битам

    for (int i = bit_len_A - 1; i >= 0; i--) // от старшего бита к младшему
    {
        bigint_shl(&r, 1); // умножение на остаток 2 -> сдвиг влево на 1 - сносим следующий разряд

        if (bigint_get_bit(A, i))
        {
            r.limbs[0] |= 1;
            if (r.length == 0)
                r.length = 1;
        }
        // ели текущий бит А равен 1 то добавляем его в младший бит r
        // если r был нулем то выставлем длину

        if (bigint_cmp(&r, B) >= 0)
        {
            bigint_sub(&r, &r, B);
            // если накопленный остаток слал не меньше делителя то вычитаем В

            int w = i / 32;
            int b = i % 32;

            if (w < BIGINT_LIMBS)
            {
                quot->limbs[w] |= (1u << b);
                if (w + 1 > quot->length)
                    quot->length = w + 1;
            }

            // и ставим соответствующий бит в часиное
            // номер бита частного i потому что позиция в делении соответствует весу равзяра
            // w и b - слово и позиция внутри слова
            // проверка w < BIGINT_LIMBS - защита от выхода за массив
        }
    }

    bigint_copy(rem, &r);

    while (quot->length > 0 && quot->limbs[quot->length - 1] == 0)
    {
        quot->length--;
    }

    // копируем остаток в выход и обрезаем ведущие нули у частного
}
/*
    bigint_mod умеет только остаток а для расширеного алгоритма Евклида (bigint_mod_inv) нужно частное q и остаток r
    без частного не получиться вычислить d = e^{-1} mod φ(n)

    бинарно делит
        идет по битам А от старшего к младшему, накапливает остаток r
        и когда r >= B вычитает B и ставит соответствующий бит в частное
*/

// обратный элемент по модулю
int bigint_mod_inv(bigint_t *result, const bigint_t *a, const bigint_t *m)
{
    bigint_t t, newt, r, newr, q, rem, prod, tmp;

    bigint_init(&t);           // t = 0
    bigint_from_int(&newt, 1); // newt = 1
    bigint_copy(&r, m);        // r = m
    bigint_mod(&newr, a, m);   // newr = a mod m
    // инициализация по стандартной схеме extended euclid
    // t - текущий коефицент при a (потом стант ответом)
    // r - текущий остатов
    // a (mod m) - чтобы newr < m

    if (bigint_is_zero(&newr))
    {
        return 0;
    }
    // если a (mod m) == 0 то есть a делиться на m, обтаного не и это значит что возвращаем ноль
    // это случай когда НОД(a, m) != 1

    while (!bigint_is_zero(&newr)) // крутим пока newr != 1
    {
        bigint_divmod(&q, &rem, &r, &newr); // q = r / newr, rem = r % newr
        // один шаг евклида - частное и остаток

        // prod = (q * newt) mod m
        bigint_mul(&prod, &q, &newt);
        bigint_mod(&prod, &prod, m);
        // вычисление q * newt (mod m)
        // умножение может даль большое число поэтому сразу берем по модулю m чтобы коефиценты не росли

        // tmp = (t - prod) mod m
        if (bigint_cmp(&t, &prod) >= 0)
        {
            bigint_sub(&tmp, &t, &prod);
        }
        else
        {
            bigint_add(&tmp, &t, m);
            bigint_sub(&tmp, &tmp, &prod);
        }
        /*
            Считаем tmp = (t - prod) mod m
            Если t >= prod — просто вычитаем
            Если t < prod — сначала прибавляем m (получаем положительное число), потом вычитаем
            Это стандартный приём «модульное вычитание без отрицательных чисел», так как bigint_t не поддерживает знак
        */

        // (t, newt) = (newt, tmp); (r, newr) = (newr, rem)
        bigint_copy(&t, &newt);
        bigint_copy(&newt, &tmp);
        bigint_copy(&r, &newr);
        bigint_copy(&newr, &rem);
        /*
            сдвигаем пары
                (t, newt) ← (newt, tmp), (r, newr) ← (newr, rem)
            порядок важен: сначала t = newt, потом newt = tmp
            анологично с r
        */
    }

    bigint_t one;
    bigint_from_int(&one, 1);

    if (bigint_cmp(&r, &one) != 0)
    {
        return 0; // НОД != 1 — обратного элемента нет
    }
    // посл цикла r - это нод
    // если НОД != 1 то обратного элемента нет -> возврат нуля

    bigint_copy(result, &t);
    return 1;
}
/*
    Это ключевая функция для генерации RSA-ключа:
        d = e^{-1} mod φ(n)
    Также нужна для CRT (q^{-1} mod p)
    Без неё нельзя вычислить закрытую экспоненту

    Расширенный алгоритм Евклида:
        поддерживает пары (t, newt) — коэффициенты, и (r, newr) — остатки
        На каждом шаге делит r на newr, обновляет коэффициенты по формуле
            t_new = t - q·newt (mod m)
        Когда остаток newr становится нулём, r — это НОД
        если r == 1, то t — искомый обратный элемент
*/

int bigint_is_prime(const bigint_t *n, int rounds)
{
    bigint_t one, two;

    bigint_from_int(&one, 1);
    bigint_from_int(&two, 2);

    if (bigint_cmp(n, &two) < 0)
    {
        return 0; // если n < 2, то не простое
    }

    if (bigint_cmp(n, &two) == 0)
    {
        return 1; // если n == 2, то простое
    }

    if ((n->limbs[0] & 1) == 0)
    {
        return 0; // если n чётное и больше 2, то не простое
    }

    static const uint32_t small_primes[] = {
        3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73,
        79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157,
        163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239,
        241, 251, 257, 263, 269, 271, 277, 281, 283, 293, 307, 311, 313, 317, 331,
        337, 347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401, 409, 419, 421,
        431, 433, 439, 443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503, 509,
        521, 523, 541, 547, 557, 563, 569, 571, 577, 587, 593, 599, 601, 607, 613,
        617, 619, 631, 641, 643, 647, 653, 659, 661, 673, 677, 683, 691, 701, 709,
        719, 727, 733, 739, 743, 751, 757, 761, 769, 773, 787, 797, 809, 811, 821,
        823, 827, 829, 839, 853, 857, 859, 863, 877, 881, 883, 887, 907, 911, 919,
        929, 937, 941, 947, 953, 967, 971, 977, 983, 991, 997
    };

    for (size_t i = 0; i < sizeof(small_primes) / sizeof(small_primes[0]); i++)
    {
        bigint_t sp;
        bigint_from_int(&sp, small_primes[i]);

        if (bigint_cmp(n, &sp) == 0)
        {
            return 1;
        }
        // проверка на равенство с малым простым числом - если n равно одному из малых простых чисел то оно простое

        bigint_t r;
        bigint_mod(&r, n, &sp);

        if (bigint_is_zero(&r))
        {
            return 0;
        }
        // проверка на делимость на малые простые числа
    }

    bigint_t n_minus_1, d;
    bigint_sub(&n_minus_1, n, &one);
    bigint_copy(&d, &n_minus_1);

    int s = 0;

    while (!bigint_is_zero(&d) && (d.limbs[0] & 1) == 0)
    {
        bigint_shr(&d, 1);
        s++;
    }

    for (int r = 0; r < rounds; r++)
    {
        bigint_t range, a;
        bigint_from_int(&range, 3);
        bigint_sub(&range, n, &range); // range = n - 3

        bigint_random_bits(&a, n->length * 32);
        bigint_mod(&a, &a, &range);
        bigint_add(&a, &a, &two);

        bigint_t x;
        bigint_mod_exp(&x, &a, &d, n);

        if (bigint_cmp(&x, &one) == 0 || bigint_cmp(&x, &n_minus_1) == 0)
        {
            continue;
        }
        // если x == 1 или x == n - 1, то продолжаем к следующей итерации

        int composite = 1;

        for (int j = 1; j < s; j++)
        {
            bigint_t x_sq;
            bigint_mul(&x_sq, &x, &x); // нельзя aliasing в mul — temp
            bigint_mod(&x, &x_sq, n);

            if (bigint_cmp(&x, &n_minus_1) == 0)
            {
                composite = 0;
                break;
            }

            if (bigint_cmp(&x, &one) == 0)
            {
                return 0;
            } // нетривиальный квадратный корень из 1 → n составное
            /*
                Если в процессе возведения в квадрат получить x == 1,
                но до этого не встретить n-1, то это нетривиальный квадратный
                корень из 1 по модулю n
            */
        }
        if (composite)
        {
            return 0;
        }
    }
    return 1;
}