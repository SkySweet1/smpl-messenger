#include "rsa.h"
#include "bigint_math.h"

void rsa_encrypt(bigint_t *cipher, const bigint_t *msg, const rsa_public_key_t *pub)
{
    bigint_mod_exp(cipher, msg, &pub->e, &pub->n);
}
/*
C = M^e (mod n)

UPD: был неправильный модуль e -> поменял на n
*/

void rsa_decrypt(bigint_t *msg, const bigint_t *cipher, const rsa_private_key_t *priv)
{
    bigint_mod_exp(msg, cipher, &priv->d, &priv->n);
}
/*
M = C^d (mod n)
*/

// сколько байт занимает модуль
int rsa_key_bytes(const bigint_t *n)
{
    size_t bits = (size_t)n->length * 32; // оценка битовой длинны

    while (bits > 0 && !bigint_get_bit(n, (int)bits - 1))
    {
        bits--;
    }
    // отсечение ведущих нулей

    return (int)((bits + 7) / 8);
    // округление вверх до байта
}
/*
    это размер ключа в байтах

    для RSA-1024 это 128, для RSA-2048 - 256 нужно чтобы
        знать какой длины буфер выделять под шифротекст (всегда ровно rsa_key_bytes(n) байт)
        при передаче по сети понимать сколько байт читать
        провериьт влезает ли сессионный ключ (16/32 байта) в модуль

    вообщем считает реальную битовую длинну n (отбрасывает ведущие нули) и затем перводит в байты с окрглением вверх
*/

// шифрование байтов открытым ключом
int rsa_encrypt_bytes(uint8_t *out, size_t out_len, const uint8_t *msg, size_t msg_len, const rsa_public_key_t *pub)
{
    bigint_t m, c;
    bigint_from_bytes(&m, msg, msg_len);
    // собираем bigint_t из выходных байт (big-endian)
    // сессионный ключ 16 байт превращаеться в число m

    if (bigint_cmp(&m, &pub->n) >= 0)
    {
        return 0;
    }
    /*
        проверка m < n - обязательное условие RSA
        если m >= n то возведение в степень по модулю n даст не то
        что ожидаеться и расшифровать его однозначно нельзя

        возвращаем 0 - ошибк
    */

    bigint_mod_exp(&c, &m, &pub->e, &pub->n);
    /*
        шифрование
            C = M^e (mod n)

        внутри - square-and-multiply для каждого бита e делает умножение и редукцию
    */

    return bigint_to_bytes(&c, out, out_len);
    // выгрузка результата в байты
}
/*
    высокоуровневая обертка
        принимает сообщения как массив байт (например 16-байтный сессионный ключ AES),
        шифрует RSA и выдает шифротекст в байтах

        именно ее будет вызывать rust-клиент через FFI при гибридном handshake
*/

// расшифрование байтов закрытым ключом
int rsa_decrypt_bytes(uint8_t *out, size_t out_len, const uint8_t *cipher, size_t cipher_len, const rsa_private_key_t *priv)
{
    bigint_t c, m;
    bigint_from_bytes(&c, cipher, cipher_len);
    // сборка bigint_t из байт шифротекста

    if (bigint_cmp(&c, &priv->n) >= 0)
    {
        return 0;
    }
    /*
        проверка
            c < n
        ифртекст, полученный корректным шифрованием, всегда < n (потому что m^e mod n лежит в [0, n-1])
        если пришло что-то >= n — либо битые данные, либо попытка подсунуть некорректный шифртекст
        отказ
    */

    bigint_mod_exp(&m, &c, &priv->d, &priv->n);
    // расшифрование M = C^d (mod n) - использует закрытую экспоненту d

    return bigint_to_bytes(&m, out, out_len);
    // выгрузка результата в байты
    // 1 - успех
    // 0 - не поместилось
}
/*
    обратная операция
        получатель получил cipher (байты шифротекста)
        расшифровывает своим закрытым ключом
        и получает обратго байты сообщения (сессионный ключ)

        так же вызываеться через FFI из rust

    байты → bigint_t → проверка c < n → c^d mod n → bigint_t → байты
*/

// генерация ключей RSA
int rsa_generate_keys(rsa_public_key_t *pub, rsa_private_key_t *priv, int bits)
{
    if (bits < 16 || bits > BIGINT_LIMBS * 32)
    {
        return 0;
    }

    // bits - желаемая битовая длинна модуля n

    int half = bits / 2;
    bigint_t p, q, n, phi, e, d, one, p1, q1;

    bigint_from_int(&one, 1);
    bigint_from_int(&e, 65537);

    for (int attempt = 0; attempt < 1000; attempt++)
    {
        for (int t = 0; t < 10000; t++)
        {
            bigint_random_bits(&p, half);
            p.limbs[0] |= 1; // гарантируем, что p нечетное

            if (bigint_is_prime(&p, 20))
            {
                break;
            }
        }
        for (int t = 0; t < 10000; t++)
        {
            bigint_random_bits(&q, half);
            q.limbs[0] |= 1;

            if (bigint_is_prime(&q, 20) && bigint_cmp(&p, &q) != 0)
            {
                break;
            }
        }

        bigint_mul(&n, &p, &q);
        bigint_sub(&p1, &p, &one);
        bigint_sub(&q1, &q, &one);
        bigint_mul(&phi, &p1, &q1);

        if (!bigint_mod_inv(&d, &e, &phi))
        {
            continue;
        }

        int actual_bits = n.length * 32;

        while (actual_bits > 0 && !bigint_get_bit(&n, actual_bits - 1))
        {
            actual_bits--;
        }

        if (actual_bits < bits - 1)
        {
            continue;
        }

        bigint_copy(&pub->n, &n);
        bigint_copy(&pub->e, &e);
        bigint_copy(&priv->n, &n);
        bigint_copy(&priv->d, &d);

        return 1;
    }
    return 0;
}