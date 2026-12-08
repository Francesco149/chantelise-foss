/* check.h — the host tests' one assertion */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#define CHECK(c, ...) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK failed: %s: ", __FILE__, __LINE__, #c); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); exit(1); } } while (0)
