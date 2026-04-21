#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <string.h>

// Prototipos (implementar aparte)
void decodificar_permisos(mode_t modo, char *str_permisos);
void formatear_tiempo(time_t tiempo, char *str_tiempo);

void imprimir_info_archivo(const char *directorio, const char *nombre_archivo) {
    struct stat info;
    char ruta_completa[1024];
    
    // Armar la ruta completa: directorio + nombre
    snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s", directorio, nombre_archivo);

    // Consultar los metadatos del archivo via inodos
    if (stat(ruta_completa, &info) == -1) {
        perror("Error al usar stat");
        return;
    }

    // Permisos y tipo de archivo (máscaras de bits)
    char permisos[11] = "----------";
    decodificar_permisos(info.st_mode, permisos);

    // Hard links
    long enlaces = info.st_nlink;

    // Dueño y grupo
    struct passwd *pw = getpwuid(info.st_uid);
    struct group *gr = getgrgid(info.st_gid);

    // Tamaño en bytes
    long tamano = info.st_size;

    // Última modificación
    char tiempo_formateado[20] = "Fecha_Pendiente";
    formatear_tiempo(info.st_mtime, tiempo_formateado);

    // Salida con formato ls -l
    printf("%s %2ld %s %s %6ld %s %s\n", permisos, enlaces,
           (pw) ? pw->pw_name : "UID_Desconocido",
           (gr) ? gr->gr_name : "GID_Desconocido",
           tamano, tiempo_formateado, nombre_archivo);
}

int main(int argc, char *argv[]) {
    // Por defecto usa el directorio actual
    const char *ruta = (argc > 1) ? argv[1] : ".";
    DIR *dir;
    struct dirent *entrada;

    // Abrir directorio
    dir = opendir(ruta);
    if (dir == NULL) {
        perror("Error al abrir el directorio");
        return 1;
    }

    // Recorrer las entradas, saltando archivos ocultos
    while ((entrada = readdir(dir)) != NULL) {
        if (entrada->d_name[0] != '.') {
            imprimir_info_archivo(ruta, entrada->d_name);
        }
    }

    // Limpiar
    closedir(dir);
    return 0;
}