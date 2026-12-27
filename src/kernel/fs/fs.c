#include "fs.h"
#include "drivers/vga/vga.h"
#include "lib/string.h"

#include <stddef.h>

static FsNode node_pool[FS_MAX_NODES];
static FsNode *root = NULL;
static FsNode *current_dir = NULL;

static int str_equal(const char *a, const char *b) {
    int i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }

    return a[i] == b[i];
}

// Un nombre válido no está vacío, cabe con su '\0', no contiene '/' y no es "." ni ".."
static int is_valid_name(const char *name) {
    if (name == NULL || name[0] == '\0') {
        return 0;
    }

    if (str_equal(name, ".") || str_equal(name, "..")) {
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

// Busca un hueco libre en el pool y lo deja listo, sin enlazarlo al árbol
static FsNode *alloc_node(const char *name, FsType type) {
    for (int i = 0; i < FS_MAX_NODES; i++) {
        FsNode *node = &node_pool[i];

        if (node->used) {
            continue;
        }

        int len = 0;
        while (name[len] != '\0' && len < FS_MAX_NAME - 1) {
            node->name[len] = name[len];
            len++;
        }
        node->name[len] = '\0';

        node->size = 0;
        node->type = type;
        node->used = 1;
        node->parent = NULL;
        node->first_child = NULL;
        node->next_sibling = NULL;
        return node;
    }

    return NULL;
}

static FsNode *find_child(const FsNode *dir, const char *name) {
    if (name == NULL) {
        return NULL;
    }

    for (FsNode *node = dir->first_child; node != NULL; node = node->next_sibling) {
        if (str_equal(node->name, name)) {
            return node;
        }
    }

    return NULL;
}

// Crea un nodo al final de la lista de hijos de la carpeta actual
static int create_node(const char *name, FsType type) {
    if (!is_valid_name(name) || find_child(current_dir, name) != NULL) {
        return -1;
    }

    FsNode *node = alloc_node(name, type);
    if (node == NULL) {
        return -1;
    }

    // link apunta al puntero que hay que cambiar: first_child o el último next_sibling
    FsNode **link = &current_dir->first_child;
    while (*link != NULL) {
        link = &(*link)->next_sibling;
    }

    *link = node;
    node->parent = current_dir;
    return 0;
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

static void print_node(const FsNode *node) {
    if (node->type == FS_DIR) {
        vga_print(node->name, COLOR_GREEN_ON_BLACK);
        // La raíz ya se llama "/"
        if (node != root) {
            vga_print("/", COLOR_GREEN_ON_BLACK);
        }
    } else {
        vga_print(node->name, COLOR_WHITE_ON_BLACK);
        vga_print(" (", COLOR_WHITE_ON_BLACK);
        print_uint(node->size);
        vga_print(" B)", COLOR_WHITE_ON_BLACK);
    }

    vga_print("\n", COLOR_WHITE_ON_BLACK);
}

// La profundidad de la recursión está limitada por FS_MAX_NODES
static void print_tree(const FsNode *node, int depth) {
    for (int i = 0; i < depth; i++) {
        vga_print("  ", COLOR_WHITE_ON_BLACK);
    }
    print_node(node);

    for (const FsNode *child = node->first_child; child != NULL; child = child->next_sibling) {
        print_tree(child, depth + 1);
    }
}

void fs_init(void) {
    for (int i = 0; i < FS_MAX_NODES; i++) {
        node_pool[i].used = 0;
    }

    root = alloc_node("/", FS_DIR);
    current_dir = root;
}

int fs_mkdir(const char *name) {
    return create_node(name, FS_DIR);
}

int fs_touch(const char *name) {
    return create_node(name, FS_FILE);
}

int fs_write(const char *name, const char *data) {
    FsNode *node = find_child(current_dir, name);

    if (node == NULL || node->type != FS_FILE || data == NULL) {
        return -1;
    }

    // Medir antes de copiar para conservar el contenido anterior si no cabe
    uint32_t len = 0;
    while (data[len] != '\0') {
        if (len == FS_MAX_CONTENT) {
            return -1;
        }
        len++;
    }

    for (uint32_t i = 0; i < len; i++) {
        node->content[i] = data[i];
    }
    node->size = len;
    return 0;
}

int fs_read(const char *name, char *buffer, uint32_t max_len) {
    const FsNode *node = find_child(current_dir, name);

    if (node == NULL || node->type != FS_FILE || buffer == NULL || max_len <= node->size) {
        return -1;
    }

    for (uint32_t i = 0; i < node->size; i++) {
        buffer[i] = node->content[i];
    }
    buffer[node->size] = '\0';
    return (int)node->size;
}

int fs_cd(const char *name) {
    if (name == NULL) {
        return -1;
    }

    if (str_equal(name, "/")) {
        current_dir = root;
        return 0;
    }

    if (str_equal(name, "..")) {
        // En la raíz no hay padre: se queda donde está
        if (current_dir->parent != NULL) {
            current_dir = current_dir->parent;
        }
        return 0;
    }

    FsNode *node = find_child(current_dir, name);
    if (node == NULL || node->type != FS_DIR) {
        return -1;
    }

    current_dir = node;
    return 0;
}

int fs_pwd(char *buffer, uint32_t max_len) {
    uint32_t len = 0;

    // Cada carpeta ocupa su nombre y la '/' que lo precede
    for (const FsNode *node = current_dir; node != root; node = node->parent) {
        len += strlen(node->name) + 1;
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
    for (const FsNode *node = current_dir; node != root; node = node->parent) {
        uint32_t name_len = strlen(node->name);

        len -= name_len;
        for (uint32_t i = 0; i < name_len; i++) {
            buffer[len + i] = node->name[i];
        }
        len--;
        buffer[len] = '/';
    }

    return 0;
}

int fs_rm(const char *name) {
    FsNode *node = find_child(current_dir, name);

    // Un archivo nunca tiene hijos, así que esto solo rechaza carpetas con contenido
    if (node == NULL || node->first_child != NULL) {
        return -1;
    }

    FsNode **link = &current_dir->first_child;
    while (*link != node) {
        link = &(*link)->next_sibling;
    }

    *link = node->next_sibling;
    node->used = 0;
    return 0;
}

void fs_ls(void) {
    for (const FsNode *node = current_dir->first_child; node != NULL; node = node->next_sibling) {
        print_node(node);
    }
}

void fs_tree(void) {
    print_tree(root, 0);
}
