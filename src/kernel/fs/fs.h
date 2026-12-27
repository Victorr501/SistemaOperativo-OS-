// Sistema de archivos jerárquico persistente: los archivos se guardan en el disco

#ifndef FS_H
#define FS_H

#include <stdint.h>

#define FS_MAX_NODES   256  // Archivos y carpetas simultáneos, incluida la raíz
#define FS_MAX_NAME    32   // Bytes por nombre, incluido el '\0'
#define FS_MAX_CONTENT 4096 // Bytes por archivo
#define FS_MAX_PATH    (FS_MAX_NODES * FS_MAX_NAME) // Cabe la ruta más profunda, con su '\0'

typedef enum {
    FS_FILE,
    FS_DIR
} FsType;

// Monta el disco y muestra un aviso si no es posible. Un disco sin estrenar se formatea;
// uno con datos desconocidos no se toca hasta que se llame a fs_format().
// Debe llamarse después de ata_init() y antes que cualquier otra función de este módulo.
// Sin disco montado, el resto de operaciones falla.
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

// Garantiza que todos los cambios están guardados en el disco
int fs_sync(void);

// Borra todo el contenido del disco y lo deja vacío, aunque no estuviera montado
int fs_format(void);

void fs_ls(void);
void fs_tree(void);

#endif
