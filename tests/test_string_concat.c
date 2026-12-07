#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* concat_shader_sources(int count, const char* const* string, const int* length);

static int failures = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if(!(cond)) {                                                          \
            printf("FAIL: %s (line %d)\n", msg, __LINE__);                     \
            failures++;                                                        \
        }                                                                      \
    } while(0)

static void test_two_sources_with_lengths(void) {
    const char* parts[] = {"#version 330\n", "void main() {}\n"};
    const int lens[] = {13, 15};
    char* out = concat_shader_sources(2, parts, lens);
    CHECK(out != NULL, "two sources: non-NULL");
    if(out) {
        CHECK(strlen(out) == 28, "two sources: total length 28");
        CHECK(strcmp(out, "#version 330\nvoid main() {}\n") == 0,
              "two sources: content equals part0+part1");
        CHECK(strncmp(out, "void main()", 11) != 0, "two sources: part1 not at start");
        free(out);
    }
}

static void test_three_sources_null_length(void) {
    const char* parts[] = {"a = 1;", "b = 2;", "c = 3;"};
    char* out = concat_shader_sources(3, parts, NULL);
    CHECK(out != NULL, "three sources null-length: non-NULL");
    if(out) {
        CHECK(strcmp(out, "a = 1;b = 2;c = 3;") == 0,
              "three sources null-length: strlen concatenation");
        free(out);
    }
}

static void test_binary_safe_with_length(void) {
    const char p0[] = {'A', 'B', '\0', 'C'};
    const char p1[] = {'D', 'E', 'F'};
    const char* parts[] = {p0, p1};
    const int lens[] = {4, 3};
    char* out = concat_shader_sources(2, parts, lens);
    CHECK(out != NULL, "binary-safe: non-NULL");
    if(out) {
        CHECK(memcmp(out, "AB\0CDEF", 7) == 0, "binary-safe: bytes preserved");
        CHECK(out[7] == '\0', "binary-safe: terminated after last byte");
        free(out);
    }
}

static void test_single_source(void) {
    const char* parts[] = {"precision mediump float;"};
    const int lens[] = {24};
    char* out = concat_shader_sources(1, parts, lens);
    CHECK(out != NULL, "single source: non-NULL");
    if(out) {
        CHECK(strcmp(out, "precision mediump float;") == 0, "single source: equal");
        free(out);
    }
}

int main(void) {
    test_two_sources_with_lengths();
    test_three_sources_null_length();
    test_binary_safe_with_length();
    test_single_source();
    if(failures) {
        printf("%d test(s) failed\n", failures);
        return 1;
    }
    printf("all concat_shader_sources tests passed\n");
    return 0;
}
