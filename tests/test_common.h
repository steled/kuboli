#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <stdio.h>

extern int failures;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                 \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

void test_pet(void);
void test_save(void);
void test_selftest(void);
void test_fwupdate(void);
void test_texts(void);
void test_props(void);
void test_games(void);
void test_silly(void);

#endif
