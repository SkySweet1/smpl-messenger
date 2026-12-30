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

int rsa_key_bytes(const bigint_t *n)
{
    size_t bits = (size_t)n->length * 32;

    while (bits > 0 && !bigint_get_bit(n, (int)bits - 1))
    {
        bits--;
    }

    return (int)((bits + 7) / 8);
}

int rsa_encrypt_bytes(uint8_t *out, size_t out_len, const uint8_t *msg, size_t msg_len, const rsa_public_key_t *pub)
{
    bigint_t m, c;
    bigint_from_bytes(&m, msg, msg_len);

    if (bigint_cmp(&m, &pub->n) >= 0)
    {
        return 0;
    }
    /*
        // сообщение должно быть < n
    */

    bigint_mod_exp(&c, &m, &pub->e, &pub->n);
    return bigint_to_bytes(&c, out, out_len);
}

int rsa_decrypt_bytes(uint8_t *out, size_t out_len, const uint8_t *cipher, size_t cipher_len, const rsa_private_key_t *priv)
{
    bigint_t c, m;
    bigint_from_bytes(&c, cipher, cipher_len);

    if (bigint_cmp(&c, &priv->n) >= 0)
    {
        return 0;
    }

    bigint_mod_exp(&m, &c, &priv->d, &priv->n);
    return bigint_to_bytes(&m, out, out_len);
}