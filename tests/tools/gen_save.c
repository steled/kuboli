/* Writes the sample save game with this version's encoder (ADR 0021):
 *   make -C tests fixture VERSION=v0.9.0   ->   tests/fixtures/saves/v0.9.0.bin
 * Run once per shipped version, then the file stays frozen. */
#include <stdio.h>

#include "save.h"
#include "save_sample.h"

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: gen_save OUT.bin\n");
        return 2;
    }
    save_data_t d;
    save_sample(&d);
    uint8_t buf[SAVE_RECORD_MAX];
    const size_t n = save_encode(&d, 1, buf, sizeof(buf));
    FILE *f = fopen(argv[1], "wb");
    if (!n || !f || fwrite(buf, 1, n, f) != n || fclose(f) != 0) {
        fprintf(stderr, "gen_save: cannot write %s\n", argv[1]);
        return 1;
    }
    printf("%s: %zu bytes\n", argv[1], n);
    return 0;
}
