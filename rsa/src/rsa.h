#ifndef RSA_H
#define RSA_H

#include "bigint.h"

typedef struct
{
    bigint_t n; // модуль (p * q)
    bigint_t e; // открытая экспонента (65537)
} rsa_public_key_t;

typedef struct
{
    bigint_t n; // модуль
    bigint_t d; // закрытая экспонента
} rsa_private_key_t;

/*
тут позже появятся функции генерации ключей и шифрования
void rsa_generate_keys(rsa_public_key_t *pub, rsa_private_key_t *priv);
*/

void rsa_encrypt(bigint_t *cipher, const bigint_t *msg, const rsa_public_key_t *pub);

void rsa_decrypt(bigint_t *msg, const bigint_t *cipher, const rsa_private_key_t *priv);

int rsa_key_bytes(const bigint_t *n);
/*
    cколько байт занимает n
*/

int rsa_encrypt_bytes(uint8_t *out, size_t out_len, const uint8_t *msg, size_t msg_len, const rsa_public_key_t *pub);

int rsa_decrypt_bytes(uint8_t *out, size_t out_len, const uint8_t *cipher, size_t cipher_len, const rsa_private_key_t *priv);

int rsa_generate_keys(rsa_public_key_t *pub, rsa_private_key_t *priv, int bits);
// генерация ключей RSA с заданной битовой длинной модуля n (например 256, 512, 1024, 2048)

#endif