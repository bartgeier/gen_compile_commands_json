/* test_cgtest_macros.c - a fixture example, then one example per
 * macro from cgtest.h. These checks do not do anything useful; they
 * exist purely to show each macro's call shape (and, for the first
 * one, the fixture shape - see specification.md ch.6 "Fixtures").
 * Discovered and run automatically by "cgtest --run ." - "." is
 * already in cgtest-project.json's test_directories by default. */
#include "cgtest.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define GEN_COMPILE_COMMANDS
#include "gen_compile_commands.h"

#ifdef _WIN32
#include <direct.h>
#define getcwd _getcwd
#else
#include <unistd.h>
#endif

void test_A(void)
{
    char project_directory[4096] = {0};

    const char *commands[] = { "gcc", "-DMACRO_ON", "-I", "inc", "-I", "header", "-o", "build/xxx" };
    size_t number_of_commands = sizeof(commands) / sizeof(char*);
    const char *source_files[] = { "hello.c", "world.c", "example.c"}; 
    size_t number_of_files = sizeof(source_files) / sizeof(char*);

    /* absolute path to project directory */
    ASSERT_TRUE(getcwd(project_directory, sizeof(project_directory)));

    generate_compile_commands(
        project_directory,
        commands, number_of_commands,
        source_files, number_of_files
    );
}

