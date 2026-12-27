#include "fs.h"
#include "diskfs.h"
#include "drivers/vga/vga.h"
#include "lib/string.h"

#include <stddef.h>

#define NOT_FOUND (-1)

static int mounted = 0;
static uint32_t current_dir = DISKFS_ROOT;  // Número de inodo

// Un nombre válido no está vacío, cabe con su '\0', no contiene '/' y no es "." ni ".."
static int is_valid_name(const char *name) {
    if (name == NULL || name[0] == '\0') {
        return 0;
    }

    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return 0;
    }

    for (int i = 0; i < FS_MAX_NAME; i++) {
        if (name[i] == '\0') {
            return 1;
        }
        if (name[i] == '/') {
            return 0;
        }
    }

    return 0;
}

// La raíz queda fuera: es su propio padre y no debe aparecer dentro de sí misma
static int is_child(uint32_t number, uint32_t dir) {
    const Inode *inode = diskfs_inode(number);

    return number != DISKFS_ROOT && inode->type != INODE_FREE && inode->parent == dir;
}

// Busca un nombre en la carpeta actual y devuelve su inodo, o NOT_FOUND
static int find_child(const char *name) {
    if (!mounted || name == NULL) {
        return NOT_FOUND;
    }

    for (uint32_t i = 0; i < FS_MAX_NODES; i++) {
        if (is_child(i, current_dir) && strcmp(diskfs_inode(i)->name, name) == 0) {
            return (int)i;
        }
    }

    return NOT_FOUND;
}

// Como find_child, pero solo acepta elementos del tipo indicado
static int find_typed(const char *name, InodeType type) {
    int number = find_child(name);

    if (number == NOT_FOUND || diskfs_inode((uint32_t)number)->type != type) {
        return NOT_FOUND;
    }
    return number;
}

static int is_empty(uint32_t dir) {
    for (uint32_t i = 0; i < FS_MAX_NODES; i++) {
        if (is_child(i, dir)) {
            return 0;
        }
    }

    return 1;
}

static int create_node(const char *name, InodeType type) {
    if (!mounted || !is_valid_name(name) || find_child(name) != NOT_FOUND) {
        return -1;
    }

    return diskfs_create(name, type, current_dir);
}

static void print_warning(const char *message) {
    vga_print(message, COLOR_RED_ON_BLACK);
    vga_print("\n", COLOR_RED_ON_BLACK);
}

// Avisa si no hay disco montado, para que una lista vacía no parezca una carpeta vacía
static int check_mounted(void) {
    if (!mounted) {
        print_warning("No hay ningun disco montado");
    }
    return mounted;
}

static void print_uint(uint32_t value) {
    char digits[11];    // 10 cifras como máximo en 32 bits, más '\0'
    int i = 10;

    digits[i] = '\0';
    do {
        i--;
        digits[i] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);

    vga_print(&digits[i], COLOR_WHITE_ON_BLACK);
}

static void print_node(uint32_t number) {
    const Inode *inode = diskfs_inode(number);

    if (inode->type == INODE_DIR) {
        vga_print(inode->name, COLOR_GREEN_ON_BLACK);
        // La raíz ya se llama "/"
        if (number != DISKFS_ROOT) {
            vga_print("/", COLOR_GREEN_ON_BLACK);
        }
    } else {
        vga_print(inode->name, COLOR_WHITE_ON_BLACK);
        vga_print(" (", COLOR_WHITE_ON_BLACK);
        print_uint(inode->size);
        vga_print(" B)", COLOR_WHITE_ON_BLACK);
    }

    vga_print("\n", COLOR_WHITE_ON_BLACK);
}

// La profundidad de la recursión está limitada por FS_MAX_NODES
static void print_tree(uint32_t number, int depth) {
    for (int i = 0; i < depth; i++) {
        vga_print("  ", COLOR_WHITE_ON_BLACK);
    }
    print_node(number);

    for (uint32_t i = 0; i < FS_MAX_NODES; i++) {
        if (is_child(i, number)) {
            print_tree(i, depth + 1);
        }
    }
}

void fs_init(void) {
    mounted = 0;
    current_dir = DISKFS_ROOT;

    switch (diskfs_mount()) {
        case MOUNT_OK:
            mounted = 1;
            break;
        case MOUNT_BLANK:
            if (fs_format() == 0) {
                vga_print("Disco nuevo: se ha formateado\n", COLOR_WHITE_ON_BLACK);
            } else {
                print_warning("No se ha podido formatear el disco");
            }
            break;
        case MOUNT_UNKNOWN:
            print_warning("El disco contiene datos no reconocidos y no se ha modificado.\n"
                          "Escribe format para borrarlo y poder usarlo.");
            break;
        case MOUNT_ERROR:
            print_warning("Disco no disponible: no se pueden guardar archivos");
            break;
    }
}

int fs_mkdir(const char *name) {
    return create_node(name, INODE_DIR);
}

int fs_touch(const char *name) {
    return create_node(name, INODE_FILE);
}

int fs_write(const char *name, const char *data) {
    int number = find_typed(name, INODE_FILE);

    if (number == NOT_FOUND || data == NULL) {
        return -1;
    }

    // Medir antes de escribir para conservar el contenido anterior si no cabe
    uint32_t len = 0;
    while (data[len] != '\0') {
        if (len == FS_MAX_CONTENT) {
            return -1;
        }
        len++;
    }

    return diskfs_write((uint32_t)number, data, len);
}

int fs_read(const char *name, char *buffer, uint32_t max_len) {
    int number = find_typed(name, INODE_FILE);

    if (number == NOT_FOUND || buffer == NULL) {
        return -1;
    }

    uint32_t size = diskfs_inode((uint32_t)number)->size;
    if (max_len <= size || diskfs_read((uint32_t)number, buffer) != 0) {
        return -1;
    }

    buffer[size] = '\0';
    return (int)size;
}

int fs_cd(const char *name) {
    if (!mounted || name == NULL) {
        return -1;
    }

    if (strcmp(name, "/") == 0) {
        current_dir = DISKFS_ROOT;
        return 0;
    }

    if (strcmp(name, "..") == 0) {
        // La raíz es su propio padre: se queda donde está
        current_dir = diskfs_inode(current_dir)->parent;
        return 0;
    }

    int number = find_typed(name, INODE_DIR);
    if (number == NOT_FOUND) {
        return -1;
    }

    current_dir = (uint32_t)number;
    return 0;
}

int fs_pwd(char *buffer, uint32_t max_len) {
    uint32_t len = 0;

    // Cada carpeta ocupa su nombre y la '/' que lo precede
    for (uint32_t i = current_dir; i != DISKFS_ROOT; i = diskfs_inode(i)->parent) {
        len += strlen(diskfs_inode(i)->name) + 1;
    }

    // La raíz es la única ruta que consiste solo en "/"
    if (len == 0) {
        len = 1;
    }

    if (buffer == NULL || max_len <= len) {
        return -1;
    }

    buffer[0] = '/';
    buffer[len] = '\0';

    // Se sube desde la carpeta actual, así que la ruta se rellena de atrás hacia delante
    for (uint32_t i = current_dir; i != DISKFS_ROOT; i = diskfs_inode(i)->parent) {
        const char *name = diskfs_inode(i)->name;
        uint32_t name_len = strlen(name);

        len -= name_len;
        memcpy(buffer + len, name, name_len);
        len--;
        buffer[len] = '/';
    }

    return 0;
}

int fs_rm(const char *name) {
    int number = find_child(name);

    // Un archivo nunca tiene hijos, así que esto solo rechaza carpetas con contenido
    if (number == NOT_FOUND || !is_empty((uint32_t)number)) {
        return -1;
    }

    return diskfs_remove((uint32_t)number);
}

int fs_sync(void) {
    return mounted ? diskfs_sync() : -1;
}

int fs_format(void) {
    current_dir = DISKFS_ROOT;
    mounted = diskfs_format() == 0;
    return mounted ? 0 : -1;
}

void fs_ls(void) {
    if (!check_mounted()) {
        return;
    }

    for (uint32_t i = 0; i < FS_MAX_NODES; i++) {
        if (is_child(i, current_dir)) {
            print_node(i);
        }
    }
}

void fs_tree(void) {
    if (check_mounted()) {
        print_tree(DISKFS_ROOT, 0);
    }
}
