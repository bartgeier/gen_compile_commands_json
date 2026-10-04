#define NOB_IMPLEMENTATION
#include "nob.h"

#define BUILD_DIR "build"
#define TOOLS_DIR "tools"
#define CGTEST_DIR "tools/cgtest"

static bool delete_entry(Nob_Walk_Entry entry)
{
    return nob_delete_file(entry.path);
}

bool make_directorys(bool const clean) {
        bool ok = true;
        if (clean) {
                ok &= nob_walk_dir(BUILD_DIR, delete_entry, .post_order = true);
                ok &= nob_walk_dir(TOOLS_DIR, delete_entry, .post_order = true);
                return ok;
        }
        printf("-----------------------------------------------------------------\n");
        nob_log(NOB_INFO, "make_directorys");
        ok = nob_mkdir_if_not_exists(TOOLS_DIR);
        ok &= nob_mkdir_if_not_exists(BUILD_DIR);
        ok &= nob_mkdir_if_not_exists(CGTEST_DIR);
        printf("-----------------------------------------------------------------\n");
        printf("\n");
        return ok;
}

bool download_tool_cgtest(void) {
        bool ok = true;
        if (!nob_file_exists(CGTEST_DIR"/cgtest.c")) { 
                printf("-----------------------------------------------------------------\n");
                nob_log(NOB_INFO, "download_tool_cgtest");
                Nob_Cmd cmd = {0};
                nob_cmd_append(&cmd, "curl");
                nob_cmd_append(&cmd, "-L");
                nob_cmd_append(&cmd, "https://github.com/bartgeier/cgtest/raw/refs/heads/main/cgtest.c");
                // nob_cmd_append(&cmd, "https://github.com/bartgeier/cgtest/raw/refs/tags/v0.1.3/cgtest.c");
                nob_cmd_append(&cmd, "--output", CGTEST_DIR"/cgtest.c");
                ok &= nob_cmd_run_sync(cmd);
                cmd.count = 0;
                printf("-----------------------------------------------------------------\n");
                printf("\n");
        }
        return true;
}

bool build_tool_cgtest(void) { 
        bool ok = true;
        if (!nob_file_exists("build/cgtest")) { 
                printf("-----------------------------------------------------------------\n");
                nob_log(NOB_INFO, "build_tool_cgtest");
                Nob_Cmd cmd = {0};
                nob_cmd_append(&cmd, "gcc");
                nob_cmd_append(&cmd, "tools/cgtest/cgtest.c");
                nob_cmd_append(&cmd, "-o");
                nob_cmd_append(&cmd, "build/cgtest");
                ok &= nob_cmd_run_sync(cmd);
                cmd.count = 0;
                printf("-----------------------------------------------------------------\n");
                printf("\n");
        }
        return ok;
}

int main(int argc, char **argv) {
       setvbuf(stdout, NULL, _IOLBF, 0);  /* oder _IONBF */
       NOB_GO_REBUILD_URSELF(argc, argv);
        printf("\n");
        bool ok = true;
        struct {
                bool clean;
        } flag = { .clean = false };
        while (argc > 0) {
                char const *s = nob_shift_args(&argc, &argv);
                if (strcmp(s, "clean") == 0) flag.clean = true;
        }

        ok &= make_directorys(flag.clean);
        if (flag.clean) return !ok;

        ok &= download_tool_cgtest();
        ok &= build_tool_cgtest();

        printf("-----------------------------------------------------------------\n");
        Nob_Cmd cmd;
        nob_cmd_append(&cmd, BUILD_DIR"/cgtest", "--help");
        nob_cmd_run_sync(cmd);
        cmd.count = 0;
        printf("-----------------------------------------------------------------\n");
        printf("\n");

        printf("-----------------------------------------------------------------\n");
        nob_cmd_append(&cmd, BUILD_DIR"/cgtest", "--run", "tests/cgtest", "--time");
        nob_cmd_run_sync(cmd);
        cmd.count = 0;
        printf("-----------------------------------------------------------------\n");
        printf("\n");
        return !ok;
}
