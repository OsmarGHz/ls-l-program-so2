#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <string.h>

void decodificar_permisos(mode_t modo, char *str_permisos) {
    // Tipo de archivo: máscara 0170000 aísla los 4 bits superiores del tipo
    unsigned int tipo = modo & 0170000;
    if      (tipo == 0100000) str_permisos[0] = '-'; // archivo regular
    else if (tipo == 0040000) str_permisos[0] = 'd'; // directorio
    else if (tipo == 0120000) str_permisos[0] = 'l'; // enlace simbólico
    else if (tipo == 0020000) str_permisos[0] = 'c'; // dispositivo de carácter
    else if (tipo == 0060000) str_permisos[0] = 'b'; // dispositivo de bloque
    else if (tipo == 0010000) str_permisos[0] = 'p'; // FIFO/pipe
    else if (tipo == 0140000) str_permisos[0] = 's'; // socket
    else                      str_permisos[0] = '?';

    // Permisos del dueño (bits 8-6)
    str_permisos[1] = (modo & 0400) ? 'r' : '-';
    str_permisos[2] = (modo & 0200) ? 'w' : '-';
    str_permisos[3] = (modo & 04000) ? 's' : (modo & 0100) ? 'x' : '-'; // setuid

    // Permisos del grupo (bits 5-3)
    str_permisos[4] = (modo & 0040) ? 'r' : '-';
    str_permisos[5] = (modo & 0020) ? 'w' : '-';
    str_permisos[6] = (modo & 02000) ? 's' : (modo & 0010) ? 'x' : '-'; // setgid

    // Permisos de otros (bits 2-0)
    str_permisos[7] = (modo & 0004) ? 'r' : '-';
    str_permisos[8] = (modo & 0002) ? 'w' : '-';
    str_permisos[9] = (modo & 01000) ? 't' : (modo & 0001) ? 'x' : '-'; // sticky

    str_permisos[10] = '\0';
}

void formatear_tiempo(time_t tiempo, char *str_tiempo) {

    time_t ahora;
    struct tm *tm_archivo;
    double diferencia;

    // Tiempo actual
    time(&ahora);

    // Diferencia en segundos
    diferencia = difftime(ahora, tiempo);

    // Convertir tiempo del archivo
    tm_archivo = localtime(&tiempo);

    /*
      Aproximadamente seis meses:
      60 seg * 60 min * 24 hrs * 30 dias * 6
    */
    if (diferencia < 15552000 && diferencia >= 0) {
        // Ejemplo: Apr 22 15:30
        strftime(str_tiempo,20,"%b %e %H:%M",tm_archivo);
    }
    else {
        // Ejemplo: Apr 22 2024
        strftime(str_tiempo,20,"%b %e  %Y",tm_archivo);
    }
}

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