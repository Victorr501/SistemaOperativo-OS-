// Sistema de archivos jerárquico en RAM: el contenido se pierde al apagar

#ifndef FS_H
#define FS_H

#include <stdint.h>

#define FS_MAX_NODES   64   // Nodos simultáneos, incluida la raíz
#define FS_MAX_NAME    32   // Bytes por nombre, incluido el '\0'
#define FS_MAX_CONTENT 256  // Bytes por archivo
#define FS_MAX_PATH    (FS_MAX_NODES * FS_MAX_NAME) // Cabe la ruta más profunda, con su '\0'

typedef enum {
    FS_FILE,
    FS_DIR
} FsType;

typedef struct FsNode {
    char name[FS_MAX_NAME];
    char content[FS_MAX_CONTENT];   // Sin '\0' final: la longitud es size
    uint32_t size;
    FsType type;
    uint8_t used;                   // 0 = libre, 1 = ocupado
    struct FsNode *parent;          // NULL solo en la raíz
    struct FsNode *first_child;
    struct FsNode *next_sibling;
} FsNode;

// Debe llamarse antes que cualquier otra función de este módulo
void fs_init(void);

// Salvo que se indique otra cosa, devuelven 0 si van bien y -1 si fallan.
// Los nombres se buscan siempre en la carpeta actual.
int fs_mkdir(const char *name);
int fs_touch(const char *name);
int fs_write(const char *name, const char *data);

// Copia el contenido terminado en '\0' y devuelve los bytes leídos.
// Falla si buffer no tiene sitio para el contenido completo y el '\0'.
int fs_read(const char *name, char *buffer, uint32_t max_len);

// Admite el nombre de una subcarpeta, ".." (subir) y "/" (raíz)
int fs_cd(const char *name);

// Copia la ruta absoluta de la carpeta actual, terminada en '\0'.
// Falla si no cabe; con FS_MAX_PATH bytes cabe siempre.
int fs_pwd(char *buffer, uint32_t max_len);

// Borra un archivo o una carpeta vacía
int fs_rm(const char *name);

void fs_ls(void);
void fs_tree(void);

#endif
