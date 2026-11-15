/* test_gen_compile_commands.c - tests for gen_compile_commands.h
 *
 *   test_A  generated compile_commands.json has the expected content
 *   test_B  a write error is reported, not swallowed
 *           (symlink to /dev/full, POSIX only)
 *   test_C  path length limit of 4096 bytes (join_path and
 *           generate_compile_commands)
 *
 * Discovered and run automatically by "cgtest --run tests/cgtest". */
#include "cgtest.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define GEN_COMPILE_COMMANDS_IMPLEMENTATION
#include "gen_compile_commands.h"

extern int symlink(const char *target, const char *linkpath);

void test_A_generated_compile_commands_json(void) {
    int error = 0;
    char actual[8192] = {0};
    char expected[8192] = {0};
    size_t n = 0;
    FILE *file = NULL;

    const char *commands[] = { "gcc", "-DMACRO_ON", "-I", "inc", "-I", "header", "-o", "build/xxx" };
    size_t number_of_commands = sizeof(commands) / sizeof(char*);
    const char *source_files[] = { "hello.c", "world.c", "example.c"};
    size_t number_of_files = sizeof(source_files) / sizeof(char*);

    error = generate_compile_commands(
        "/home/berni/projects/gen_compile_commands_json",
        commands, number_of_commands,
        source_files, number_of_files,
        "build"
    );
    ASSERT_EQ_INT(0, error);

    /* read generated file */
    file = fopen("build/compile_commands.json", "rb");
    ASSERT_TRUE(file != NULL);
    n = fread(actual, 1, sizeof(actual) - 1, file);
    fclose(file);
    actual[n] = '\0';

    /* expected content, built entry by entry: C89 limits the length
     * of a single string literal. */
    strcat(expected, "[\n");
    strcat(expected,
        "  {\n"
        "    \"directory\": \"/home/berni/projects/gen_compile_commands_json\",\n"
        "    \"command\": \"gcc -DMACRO_ON -I inc -I header -o build/xxx\",\n"
        "    \"file\": \"hello.c\"\n"
        "  },\n");
    strcat(expected,
        "  {\n"
        "    \"directory\": \"/home/berni/projects/gen_compile_commands_json\",\n"
        "    \"command\": \"gcc -DMACRO_ON -I inc -I header -o build/xxx\",\n"
        "    \"file\": \"world.c\"\n"
        "  },\n");
    strcat(expected,
        "  {\n"
        "    \"directory\": \"/home/berni/projects/gen_compile_commands_json\",\n"
        "    \"command\": \"gcc -DMACRO_ON -I inc -I header -o build/xxx\",\n"
        "    \"file\": \"example.c\"\n"
        "  }\n");
    strcat(expected, "]");

    EXPECT_EQ_STR(expected, actual);
}

void test_B_write_error(void) {
    int error = 0;
    int link_error = 0;
    const char *link_path = "/home/berni/projects/gen_compile_commands_json/tests/build/compile_commands.json";

    const char *commands[] = { "gcc", "-c" };
    size_t number_of_commands = sizeof(commands) / sizeof(char*);
    const char *source_files[] = { "hello.c" };
    size_t number_of_files = sizeof(source_files) / sizeof(char*);

    remove(link_path);
    link_error = symlink("/dev/full", link_path);

    error = generate_compile_commands(
        "/home/berni/projects/gen_compile_commands_json",
        commands, number_of_commands,
        source_files, number_of_files,
        "tests/build"
    );

    remove(link_path);

    ASSERT_EQ_INT(0, link_error);
    ASSERT_EQ_INT(1, error);
}

void test_C_path_length_limit(void) {
    char a[5000];
    char b[5000];
    char out[4096];
    int error = 0;

    const char *commands[] = { "gcc", "-c" };
    size_t number_of_commands = sizeof(commands) / sizeof(char*);
    const char *source_files[] = { "hello.c" };
    size_t number_of_files = sizeof(source_files) / sizeof(char*);

    /* join_path: needs len_a + 1 + len_b + 1 <= out_size */
    memset(a, 'a', 2000); a[2000] = '\0';

    memset(b, 'b', 2094); b[2094] = '\0';             /* 2000+1+2094+1 = 4096: fits exactly */
    ASSERT_EQ_INT(0, join_path(out, sizeof(out), a, b));
    ASSERT_EQ_UINT(2000u + 1u + 2094u, (unsigned long)strlen(out));

    memset(b, 'b', 2095); b[2095] = '\0';             /* 4097: one too long */
    ASSERT_EQ_INT(1, join_path(out, sizeof(out), a, b));

    /* small buffer, same rule */
    ASSERT_EQ_INT(0, join_path(out, 16, "aaaaaaaaaa", "bbbb"));   /* 16 */
    ASSERT_EQ_INT(1, join_path(out, 16, "aaaaaaaaaa", "bbbbb"));  /* 17 */

    /* empty pieces and trailing slash: exactly one '/' or none */
    ASSERT_EQ_INT(0, join_path(out, sizeof(out), "", "b"));
    EXPECT_EQ_STR("b", out);
    ASSERT_EQ_INT(0, join_path(out, sizeof(out), "a", ""));
    EXPECT_EQ_STR("a", out);
    ASSERT_EQ_INT(0, join_path(out, sizeof(out), "a/", "b"));
    EXPECT_EQ_STR("a/b", out);
    ASSERT_EQ_INT(0, join_path(out, sizeof(out), "a", "b"));
    EXPECT_EQ_STR("a/b", out);

    /* generate_compile_commands: too long absolute build_path -> error */
    memset(a, 'a', 4999); a[0] = '/'; a[4999] = '\0';
    error = generate_compile_commands(
        "/home/berni/projects/gen_compile_commands_json",
        commands, number_of_commands,
        source_files, number_of_files,
        a
    );
    EXPECT_EQ_INT(1, error);

    /* too long relative build_path (project + build_path) -> error */
    memset(a, 'a', 4999); a[4999] = '\0';
    error = generate_compile_commands(
        "/home/berni/projects/gen_compile_commands_json",
        commands, number_of_commands,
        source_files, number_of_files,
        a
    );
    EXPECT_EQ_INT(1, error);
}
