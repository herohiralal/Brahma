#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(void) {
    const char *file = __FILE__;
    const char *slash = strrchr(file, '\\'), *fslash = strrchr(file, '/');
    if (!slash || (fslash && fslash > slash)) slash = fslash;
    int dirlen = slash ? (int)(slash - file + 1) : 0;
    char path[4096], txt[4096];
    snprintf(path, sizeof(path), "%.*sBrahma.h", dirlen, file);
    snprintf(txt, sizeof(txt), "%.*sversion.txt", dirlen, file);

    FILE *f = fopen(path, "rb");
    if (!f) return fprintf(stderr, "cannot open %s\n", path), 1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *buf = malloc(size + 1);
    buf[fread(buf, 1, size, f)] = 0;
    fclose(f);

    const char *key = "#define BRAHMA_VERSION BRAHMA_MAKE_VERSION(";
    char *at = strstr(buf, key);
    int major, minor, patch, len = 0;
    if (!at || sscanf(at + strlen(key), "%d , %d , %d )%n", &major, &minor, &patch, &len) != 3 || !len)
        return fprintf(stderr, "BRAHMA_VERSION not found\n"), 1;

    if (++patch >= 256) return fprintf(stderr, "patch version reached 256\n"), 1;

    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    if (major != now->tm_year + 1900 || minor != now->tm_mon + 1) {
        major = now->tm_year + 1900;
        minor = now->tm_mon + 1;
        patch = 0;
    }

    f = fopen(path, "wb");
    if (!f) return fprintf(stderr, "cannot write %s\n", path), 1;
    fprintf(f, "%.*s%s%d, %d, %d)%s", (int)(at - buf), buf, key, major, minor, patch, at + strlen(key) + len);
    fclose(f);

    f = fopen(txt, "wb");
    if (!f) return fprintf(stderr, "cannot write %s\n", txt), 1;
    fprintf(f, "%d %d %d\n", major, minor, patch);
    fclose(f);
    return 0;
}
