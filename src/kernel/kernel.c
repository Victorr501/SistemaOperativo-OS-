#include "drivers/vga/vga.h"
#include "fs/fs.h"

static void show_result(const char *action, int result) {
    vga_print(action, COLOR_WHITE_ON_BLACK);
    vga_print(result < 0 ? ": error\n" : ": ok\n", COLOR_WHITE_ON_BLACK);
}

// Demostración provisional del sistema de archivos hasta que haya teclado y shell
static void fs_demo(void) {
    char buffer[FS_MAX_CONTENT + 1];

    show_result("mkdir docs", fs_mkdir("docs"));
    show_result("mkdir docs (duplicado)", fs_mkdir("docs"));
    show_result("mkdir tmp", fs_mkdir("tmp"));
    show_result("touch notas.txt", fs_touch("notas.txt"));
    show_result("write notas.txt", fs_write("notas.txt", "Hola desde la RAM"));

    if (fs_read("notas.txt", buffer, sizeof(buffer)) >= 0) {
        vga_print("read notas.txt: ", COLOR_WHITE_ON_BLACK);
        vga_print(buffer, COLOR_GREEN_ON_BLACK);
        vga_print("\n", COLOR_WHITE_ON_BLACK);
    }

    show_result("cd docs", fs_cd("docs"));
    show_result("touch guia.txt", fs_touch("guia.txt"));
    show_result("cd ..", fs_cd(".."));
    show_result("rm docs (con contenido)", fs_rm("docs"));
    show_result("rm tmp", fs_rm("tmp"));

    vga_print("\nls:\n", COLOR_WHITE_ON_BLACK);
    fs_ls();

    vga_print("\ntree:\n", COLOR_WHITE_ON_BLACK);
    fs_tree();
}

void kernel_main(void) {
    vga_clear();
    vga_print("OS v0.4 - Sistema de archivos en RAM\n\n", COLOR_GREEN_ON_BLACK);

    fs_init();
    fs_demo();
}
