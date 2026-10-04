#ifndef GEN_COMPILE_COMMANDS_H
#define GEN_COMPILE_COMMANDS_H

#include <stdint.h>
#include <stdlib.h>

/*
 *  compile_command.json
 * [
 *   {
 *     "directory": "/home/berni/projects/gen_compile_commands_json",
 *     "command": "gcc -DMACRO_ON -I inc -I header -o build/xxx",
 *     "file": "hello.c"
 *   },
 *   {
 *     "directory": "/home/berni/projects/gen_compile_commands_json",
 *     "command": "gcc -DMACRO_ON -I inc -I header -o build/xxx",
 *     "file": "world.c"
 *   },
 *   {
 *     "directory": "/home/berni/projects/gen_compile_commands_json",
 *     "command": "gcc -DMACRO_ON -I inc -I header -o build/xxx",
 *     "file": "example.c"
 *   }
 * ]
 *
 */
void generate_compile_commands(
        char const *project_directory_abs_path,
        const char **commands, const size_t number_of_commands,
        const char **source_files, const size_t number_of_files
);

#endif

#define GEN_COMPILE_COMMANDS_IMPLEMENTATION
#ifdef GEN_COMPILE_COMMANDS_IMPLEMENTATION

#include <string.h>
#include <stdio.h>
#include <assert.h>


#define JSON_SIZE (1024 * 1024)
char json_buffer[JSON_SIZE];
typedef struct json_tag {
        uint32_t const SIZE;
        uint32_t size;
        char *at;
        uint32_t indentation_level;
}Json_t;

int write_txt_file(Json_t const *source, char const *path) {
        if (strcmp(path,"-") == 0) { 
                printf("source_code:\n%s", source->at);
                return 1;
        } else {
                FILE *file = fopen(path, "w");
                if (file == NULL) {
                        return 0;
                }
                fprintf(file, "%s", source->at);
                fclose(file);
                return 1;
        }
}

Json_t json = {
        JSON_SIZE,    /* SIZE */
        0,            /* size */ 
        json_buffer,  /* at */
        0             /* indentation_level */
};

void Json_append_char(Json_t *self, char const chr) {
    assert(self->size + 1 <= self->SIZE);
    self->at[self->size++] = chr;
}

void Json_append_linefeed(Json_t *self) {
    Json_append_char(self, '\n');
}

void Json_append_cstring(Json_t *self, char const *cstring) {
    uint32_t i;
    uint32_t size = strlen(cstring);
    assert(self->size + size <= self->SIZE);
    for (i = 0; i < size; i++) {
        Json_append_char(self, cstring[i]);
    }
}

void Json_append_indent(Json_t *self) {
    uint32_t i;
    for (i = 0; i < self->indentation_level; i++) {
        Json_append_cstring(self, "  ");
    }
}

void Json_append_begin_struct(Json_t *self) {
    Json_append_indent(self);
    Json_append_cstring(self, "{\n");
    self->indentation_level++;
}

void Json_append_begin_array(Json_t *self) {
    Json_append_indent(self);
    Json_append_cstring(self, "[\n");
    self->indentation_level++;
}

void Json_append_end_struct(Json_t *self) {
    self->indentation_level--;
    Json_append_linefeed(self);
    Json_append_indent(self);
    Json_append_char(self, '}');
}

void Json_append_end_array(Json_t *self) {
    self->indentation_level--;
    Json_append_linefeed(self);
    Json_append_indent(self);
    Json_append_char(self, ']');
}

void Json_append_nextProperty(Json_t *self) {
    Json_append_cstring(self, ",\n");
}

void Json_append_key(Json_t *self, char const *key) {
    Json_append_indent(self);
    Json_append_cstring(self, "\"");
    Json_append_cstring(self, key);
    Json_append_cstring(self, "\": ");
}

void Json_append_value_TypString(Json_t *self, char const *value) {
    Json_append_cstring(self, "\"");
    Json_append_cstring(self, value);
    Json_append_cstring(self, "\"");
}

void Json_append_values_TypString(Json_t *self, const char **commands, const size_t number_of_commands) {
    uint32_t i;
    Json_append_char(self, '"');
    for (i = 0; i < number_of_commands; i++) {
        Json_append_cstring(&json, commands[i]);
        if (i + 1 < number_of_commands) {
            Json_append_char(&json, ' ');
        }
    }
    Json_append_char(self, '"');
}


void generate_compile_commands(
        char const *project_directory_abs_path,
        const char **commands, const size_t number_of_commands,
        const char **source_files, const size_t number_of_files
) {
        uint32_t is;
        Json_append_begin_array(&json);
        for (is = 0; is < number_of_files; is++) {
                Json_append_begin_struct(&json);

                Json_append_key(&json, "directory");
                Json_append_value_TypString(&json, project_directory_abs_path);
                Json_append_nextProperty(&json);

                Json_append_key(&json, "command");
                Json_append_values_TypString(&json, commands, number_of_commands);
                Json_append_nextProperty(&json);
                
                Json_append_key(&json, "file");
                Json_append_value_TypString(&json, source_files[is]);

                Json_append_end_struct(&json);

                if (is + 1 < number_of_files) {
                        Json_append_nextProperty(&json);
                } 
        }
        Json_append_end_array(&json);

        write_txt_file(&json, "build/compile_commands.json");
}
#endif
