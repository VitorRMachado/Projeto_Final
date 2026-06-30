#ifndef GLM_H
#define GLM_H

#include <GL/freeglut.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

/* glmReadPPM: read a PPM raw (type P6) file. */
static inline GLubyte* glmReadPPM(char* filename, int* width, int* height)
{
    FILE* fp;
    int i, w, h, d;
    unsigned char* image;
    char head[70];

    fp = fopen(filename, "rb");
    if (!fp) {
        perror(filename);
        return NULL;
    }

    fgets(head, 70, fp);
    if (strncmp(head, "P6", 2)) {
        fprintf(stderr, "%s: Not a raw PPM file\n", filename);
        fclose(fp);
        return NULL;
    }

    i = 0;
    while (i < 3) {
        fgets(head, 70, fp);
        if (head[0] == '#') {
            continue;
        }
        if (i == 0) {
            i += sscanf(head, "%d %d %d", &w, &h, &d);
        } else if (i == 1) {
            i += sscanf(head, "%d %d", &h, &d);
        } else if (i == 2) {
            i += sscanf(head, "%d", &d);
        }
    }

    image = (unsigned char*)malloc(sizeof(unsigned char) * w * h * 3);
    if (!image) {
        fclose(fp);
        return NULL;
    }

    fread(image, sizeof(unsigned char), w * h * 3, fp);
    fclose(fp);

    *width = w;
    *height = h;
    return image;
}

#endif
