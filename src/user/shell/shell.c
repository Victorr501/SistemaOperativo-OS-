#include "shell.h"
#include "drivers/keyboard/keyboard.h"
#include "drivers/vga/vga.h"
#include "fs/fs.h"
#include "lib/string.h"

#include <stddef.h>

#define SHELL_MAX_LINE 320  // Cabe un write con el nombre más largo y unos 280 caracteres
#define SHELL_MAX_ARGV 3    // Comando y dos argumentos

typedef struct {
    const char *name;
    const char *args;           // Argumentos, tal como los muestra la ayuda
    const char *description;
    int arg_count;              // Argumentos obligatorios, sin contar el comando
    int last_is_text;           // El último argumento es el resto de la línea
    void (*run)(char *argv[]);
} Command;

static void print(const char *text) {
    vga_print(text, COLOR_WHITE_ON_BLACK);
}

static void print_error(const char *command, const char *message) {
    vga_print(command, COLOR_RED_ON_BLACK);
    vga_print(": ", COLOR_RED_ON_BLACK);
    vga_print(message, COLOR_RED_ON_BLACK);
    vga_print("\n", COLOR_RED_ON_BLACK);
}

// Muestra el error si una operación de fs ha fallado
static void check(int result, const char *command, const char *message) {
    if (result < 0) {
        print_error(command, message);
    }
}

static void print_path(uint8_t color) {
    static char path[FS_MAX_PATH];

    if (fs_pwd(path, sizeof(path)) == 0) {
        vga_print(path, color);
    }
}

static void cmd_help(char *argv[]);
static void read_line(char *line, int max_len);

static void cmd_clear(char *argv[]) {
    (void)argv;
    vga_clear();
}

static void cmd_ls(char *argv[]) {
    (void)argv;
    fs_ls();
}

static void cmd_cd(char *argv[]) {
    check(fs_cd(argv[1]), argv[0], "la carpeta no existe");
}

static void cmd_pwd(char *argv[]) {
    (void)argv;
    print_path(COLOR_WHITE_ON_BLACK);
    print("\n");
}

static void cmd_tree(char *argv[]) {
    (void)argv;
    fs_tree();
}

static void cmd_mkdir(char *argv[]) {
    check(fs_mkdir(argv[1]), argv[0], "nombre no permitido, ya existe, o falta espacio o disco");
}

static void cmd_touch(char *argv[]) {
    check(fs_touch(argv[1]), argv[0], "nombre no permitido, ya existe, o falta espacio o disco");
}

static void cmd_write(char *argv[]) {
    check(fs_write(argv[1], argv[2]), argv[0], "el archivo no existe, no queda espacio o falla el disco");
}

static void cmd_cat(char *argv[]) {
    static char content[FS_MAX_CONTENT + 1];    // Demasiado grande para la pila

    int size = fs_read(argv[1], content, sizeof(content));
    if (size < 0) {
        print_error(argv[0], "el archivo no existe o no se puede leer");
        return;
    }

    if (size > 0) {
        print(content);
        print("\n");
    }
}

static void cmd_rm(char *argv[]) {
    check(fs_rm(argv[1]), argv[0], "no existe o es una carpeta con contenido");
}

static void cmd_sync(char *argv[]) {
    if (fs_sync() == 0) {
        print("Cambios guardados en el disco\n");
    } else {
        print_error(argv[0], "no hay disco montado o ha fallado");
    }
}

static void cmd_format(char *argv[]) {
    char answer[8];

    print("Se borraran todos los archivos del disco. Escribe si para continuar: ");
    read_line(answer, sizeof(answer));
    if (strcmp(answer, "si") != 0) {
        print("Cancelado: no se ha borrado nada\n");
        return;
    }

    if (fs_format() == 0) {
        print("Disco formateado\n");
    } else {
        print_error(argv[0], "no hay disco o ha fallado");
    }
}

static const Command commands[] = {
    {"help",  "",                   "Muestra esta ayuda",                 0, 0, cmd_help},
    {"clear", "",                   "Limpia la pantalla",                 0, 0, cmd_clear},
    {"ls",    "",                   "Lista la carpeta actual",            0, 0, cmd_ls},
    {"cd",    " <dir>",             "Entra en una carpeta (.. sube, / va a la raiz)", 1, 0, cmd_cd},
    {"pwd",   "",                   "Muestra la ruta actual",             0, 0, cmd_pwd},
    {"tree",  "",                   "Muestra todo el arbol de archivos",  0, 0, cmd_tree},
    {"mkdir", " <dir>",             "Crea una carpeta",                   1, 0, cmd_mkdir},
    {"touch", " <archivo>",         "Crea un archivo",                    1, 0, cmd_touch},
    {"write", " <archivo> <texto>", "Sustituye el contenido de un archivo", 2, 1, cmd_write},
    {"cat",   " <archivo>",         "Muestra el contenido de un archivo", 1, 0, cmd_cat},
    {"rm",    " <nombre>",          "Borra un archivo o una carpeta vacia", 1, 0, cmd_rm},
    {"sync",  "",                   "Asegura que todo esta guardado en el disco", 0, 0, cmd_sync},
    {"format", "",                  "Borra todo el disco, tras pedir confirmacion", 0, 0, cmd_format}
};

#define COMMAND_COUNT ((int)(sizeof(commands) / sizeof(commands[0])))
#define HELP_COLUMN   26    // Columna en la que empiezan las descripciones

static void cmd_help(char *argv[]) {
    (void)argv;

    for (int i = 0; i < COMMAND_COUNT; i++) {
        vga_print(commands[i].name, COLOR_GREEN_ON_BLACK);
        print(commands[i].args);

        size_t width = strlen(commands[i].name) + strlen(commands[i].args);
        for (; width < HELP_COLUMN; width++) {
            print(" ");
        }

        print(commands[i].description);
        print("\n");
    }
}

static const Command *find_command(const char *name) {
    for (int i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(commands[i].name, name) == 0) {
            return &commands[i];
        }
    }

    return NULL;
}

static void print_prompt(void) {
    vga_print("OS:", COLOR_GREEN_ON_BLACK);
    print_path(COLOR_GREEN_ON_BLACK);
    print("> ");
}

// Lee una línea con eco. Los caracteres que no caben se ignoran.
static void read_line(char *line, int max_len) {
    int len = 0;

    for (;;) {
        char c = keyboard_getchar();

        if (c == '\n') {
            break;
        }

        if (c == '\b') {
            // Sin texto no se borra nada: detrás está el prompt
            if (len > 0) {
                len--;
                vga_put_char('\b', COLOR_WHITE_ON_BLACK);
            }
        } else if (len < max_len - 1) {
            line[len] = c;
            len++;
            vga_put_char(c, COLOR_WHITE_ON_BLACK);
        }
    }

    line[len] = '\0';
    print("\n");
}

// Separa los argumentos en argv y devuelve cuántos hay, contando el comando.
// Los que sobran se cuentan, pero no se guardan.
static int parse_args(const Command *command, char *argv[]) {
    int argc = 1;

    for (;;) {
        int is_text = command->last_is_text && argc == command->arg_count;
        char *arg = strtok(NULL, is_text ? "" : " ");

        if (arg == NULL) {
            return argc;
        }
        if (argc < SHELL_MAX_ARGV) {
            argv[argc] = arg;
        }
        argc++;
    }
}

static void execute(char *line) {
    char *argv[SHELL_MAX_ARGV];

    argv[0] = strtok(line, " ");
    if (argv[0] == NULL) {
        return;
    }

    const Command *command = find_command(argv[0]);
    if (command == NULL) {
        print_error(argv[0], "comando desconocido; escribe help para ver la lista");
        return;
    }

    if (parse_args(command, argv) != command->arg_count + 1) {
        vga_print("Uso: ", COLOR_RED_ON_BLACK);
        vga_print(command->name, COLOR_RED_ON_BLACK);
        vga_print(command->args, COLOR_RED_ON_BLACK);
        vga_print("\n", COLOR_RED_ON_BLACK);
        return;
    }

    command->run(argv);
}

void shell_run(void) {
    char line[SHELL_MAX_LINE];

    for (;;) {
        print_prompt();
        read_line(line, sizeof(line));
        execute(line);
    }
}
