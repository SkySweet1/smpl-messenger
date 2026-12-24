#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#include "kuznechik.h"
#include "aes.h"

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static int cmp_u64(const void *a, const void *b)
{
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}

typedef struct
{
    const char *name;
    void (*init)(const u8 *key);
    void (*enc_block)(const u8 *in, u8 *out);
    void (*dec_block)(const u8 *in, u8 *out);
    void (*enc_msg)(const char *msg, u8 *enc, size_t *enc_len);
    size_t key_len;

} cipher_ops;

static const cipher_ops kuz_ops = {
    "kuznyechik", kuznechik_init,
    kuznechik_encrypt, kuznechik_decrypt,
    encrypt_message, 32};

static const cipher_ops aes_ops = {
    "aes128", aes_init,
    aes_encrypt_block, aes_decrypt_block,
    aes_encrypt_message, 16};

static void bench_init(const cipher_ops *c, FILE *fp)
{
    u8 key[32];

    for (size_t i = 0; i < c->key_len; i++)
    {
        key[i] = (u8)(i + 1);
    }

    enum { K = 50, N = 200 };

    uint64_t samples[K];

    for (int k = 0; k < K; k++)
    {
        uint64_t t0 = now_ns();
        for (int r = 0; r < N; r++)
        {
            c->init(key);
        }
        samples[k] = (now_ns() - t0) / (uint64_t)N;
    }

    qsort(samples, K, sizeof(uint64_t), cmp_u64);
    fprintf(fp, "%s,%d,%llu\n", c->name, N, (unsigned long long)samples[K / 2]);
}

static void bench_block(const cipher_ops *c, size_t size_bytes, int N, int K, FILE *fp)
{
    u8 *in = malloc(size_bytes);
    u8 *out = malloc(size_bytes);
    u8 *ct = malloc(size_bytes);

    for (size_t i = 0; i < size_bytes; i++)
    {
        in[i] = (u8)(i * 131 + 17);
    }

    for (int w = 0; w < 10; w++)
    {
        for (size_t off = 0; off < size_bytes; off += 16)
        {
            c->enc_block(in + off, out + off);
        }
    }

    uint64_t enc_s[64], dec_s[64];

    for (int k = 0; k < K; k++)
    {
        uint64_t t0 = now_ns();

        for (int r = 0; r < N; r++)
        {
            for (size_t off = 0; off < size_bytes; off += 16)
            {
                c->enc_block(in + off, out + off);
            }
        }

        enc_s[k] = (now_ns() - t0) / (uint64_t)N;
    }

    for (size_t off = 0; off < size_bytes; off += 16)
    {
        c->enc_block(in + off, ct + off);
    }

    for (int k = 0; k < K; k++)
    {
        uint64_t t0 = now_ns();
        for (int r = 0; r < N; r++)
            for (size_t off = 0; off < size_bytes; off += 16)
                c->dec_block(ct + off, out + off);
        dec_s[k] = (now_ns() - t0) / (uint64_t)N;
    }

    qsort(enc_s, K, sizeof(uint64_t), cmp_u64);
    qsort(dec_s, K, sizeof(uint64_t), cmp_u64);

    uint64_t em = enc_s[K / 2], dm = dec_s[K / 2];

    double mbps_e = (double)size_bytes / (double)em * 1e9 / (1024.0 * 1024.0);
    double mbps_d = (double)size_bytes / (double)dm * 1e9 / (1024.0 * 1024.0);

    fprintf(fp, "%s,enc,%zu,%d,%llu,%llu,%.2f\n", c->name, size_bytes, N,
            (unsigned long long)em, (unsigned long long)enc_s[(K * 95) / 100], mbps_e);

    fprintf(fp, "%s,dec,%zu,%d,%llu,%llu,%.2f\n", c->name, size_bytes, N,
            (unsigned long long)dm, (unsigned long long)dec_s[(K * 95) / 100], mbps_d);

    free(in);
    free(out);
    free(ct);
}

static void bench_msg(const cipher_ops *c, size_t L, int N, int K, FILE *fp)
{
    char *plain = malloc(L + 1);
    memset(plain, 'A', L);
    plain[L] = 0;

    u8 *enc = malloc(L + 64);
    size_t enc_len = 0;

    c->enc_msg(plain, enc, &enc_len); // warmup + узнать размер

    uint64_t samples[64];

    for (int k = 0; k < K; k++)
    {
        uint64_t t0 = now_ns();
        for (int r = 0; r < N; r++)
            c->enc_msg(plain, enc, &enc_len);
        samples[k] = (now_ns() - t0) / (uint64_t)N;
    }

    qsort(samples, K, sizeof(uint64_t), cmp_u64);
    fprintf(fp, "%s,%zu,%zu,%d,%llu\n", c->name, L, enc_len, N, (unsigned long long)samples[K / 2]);

    free(plain);
    free(enc);
}

int main(void)
{
    FILE *fb = fopen("data/block.csv", "w");
    FILE *fm = fopen("data/msg.csv", "w");
    FILE *fi = fopen("data/init.csv", "w");

    if (!fb || !fm || !fi)
    {
        perror("fopen");
        return 1;
    }

    fprintf(fb, "cipher,op,size_bytes,iters,median_ns,p95_ns,mb_per_sec\n");
    fprintf(fm, "cipher,plain_bytes,enc_bytes,iters,median_ns\n");
    fprintf(fi, "cipher,iters,median_ns\n");

    const cipher_ops *ciphers[] = {&kuz_ops, &aes_ops};

    for (int i = 0; i < 2; i++)
    {
        bench_init(ciphers[i], fi);
    }

    struct
    {
        size_t sz;
        int N;
        int K;
    } bs[] = {
        {16, 10000, 20},
        {64, 10000, 20},
        {256, 5000, 20},
        {1024, 2000, 20},
        {4096, 500, 20},
        {16384, 200, 20},
        {65536, 50, 20},
        {1048576, 5, 10},
    };

    for (int i = 0; i < 2; i++)
    {
        for (size_t s = 0; s < sizeof(bs) / sizeof(bs[0]); s++)
        {
            bench_block(ciphers[i], bs[s].sz, bs[s].N, bs[s].K, fb);
        }
    }

    size_t msg_sizes[] = {15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 255, 256, 512};

    for (int i = 0; i < 2; i++)
    {
        for (size_t s = 0; s < sizeof(msg_sizes) / sizeof(msg_sizes[0]); s++)
        {
            bench_msg(ciphers[i], msg_sizes[s],
                      msg_sizes[s] > 128 ? 500 : 2000, 20, fm);
        }
    }

    fclose(fb);
    fclose(fm);
    fclose(fi);
    printf("done: block.csv, msg.csv, init.csv\n");

    return 0;
}