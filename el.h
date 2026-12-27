#ifndef EL_HEADER
#define EL_HEADER

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>

// logging
#define LOG_PRINT(level_str, fmt, ...) \
    do { \
        fprintf(stderr, "[%s] %s:%d (%s): " fmt "\n", \
                level_str, __FILE__, __LINE__, __func__, ##__VA_ARGS__); \
    } while (0)

#ifndef NDEBUG
    #define LOG_ERROR(fmt, ...) LOG_PRINT("ERROR", fmt, ##__VA_ARGS__)
    #define LOG_WARN(fmt, ...)  LOG_PRINT("WARN",  fmt, ##__VA_ARGS__)
    #define LOG_INFO(fmt, ...)  LOG_PRINT("INFO",  fmt, ##__VA_ARGS__)
    #define LOG_DEBUG(fmt, ...) LOG_PRINT("DEBUG", fmt, ##__VA_ARGS__)
#else
    #define LOG_ERROR(fmt, ...) ((void)0)
    #define LOG_WARN(fmt, ...)  ((void)0)
    #define LOG_INFO(fmt, ...)  ((void)0)
    #define LOG_DEBUG(fmt, ...) ((void)0)
#endif

// macros
#define UNUSED(value) (void)(value)
#define TODO(message) do { fprintf(stderr, "%s:%d: TODO: %s\n", __FILE__, __LINE__, message); abort(); } while(0)
#define UNREACHABLE(message) do { fprintf(stderr, "%s:%d: UNREACHABLE: %s\n", __FILE__, __LINE__, message); abort(); } while(0)
#define ARRAY_LEN(array) (sizeof(array)/sizeof(array[0]))

// Dynamic Arrays. Example:
// ```c
// typedef struct {
//     int *items;
//     size_t count;
//     size_t capacity;
// } Numbers;
//
// Numbers xs = {0};
//
// da_append(&xs, 69);
// da_append(&xs, 420);
// da_append(&xs, 1337);
//
// for (size_t i = 0; i < xs.count; ++i) printf("%d\n", xs.items[i]);
// ```
#define da_append(da, i) \
    do { \
        if ((da).count >= (da).capacity) { \
            (da).capacity = (da).capacity == 0 ? 256 : (da).capacity * 2; \
            (da).items = realloc((da).items, (da).capacity*sizeof(*(da).items)); \
        } \
        (da).items[(da).count++] = i; \
    } while (0)

// StringView. Example.
// ```c
// char *a = "Hello world";
// StringView sv = {
//    .data = a,
//    .len = strlen(a),
// }
//
// printf(SV_FMT"\n", SV_ARG(sv));
// ```
typedef struct {
    const char *data;
    size_t len;
} String_View;

#define SV_FMT "%.*s"
#define SV_ARG(sv) (int)(sv).len, (sv).data

String_View sv_from_cstr(const char *cstr);
void sv_dec_left(String_View *sv, size_t n);
void sv_dec_right(String_View *sv, size_t n);
void sv_trim_left(String_View *sv);
void sv_trim_right(String_View *sv);
void sv_trim(String_View *sv);
String_View sv_split_by_delim(String_View *sv, char delim);
String_View sv_split_by_type(String_View *sv, int (*istype)(int c));

#ifdef EL_STRIP_PREFIX
#define el_load_file load_file
#endif

// el_helpers
char *el_load_file(const char *file_path);

#ifdef EL_IMPLEMENTATION

// String_View EL_IMPLEMENTATION
String_View sv_from_cstr(const char *cstr)
{
    String_View sv;
    sv.data = cstr;
    sv.len = strlen(cstr);
    return sv;
}

void sv_dec_left(String_View *sv, size_t n)
{
    if (n > sv->len) n = sv->len;
    sv->data  += n;
    sv->len -= n;
}

void sv_dec_right(String_View *sv, size_t n)
{
    if (n > sv->len) n = sv->len;
    sv->len -= n;
}

void sv_trim_left(String_View *sv)
{
    while (sv->len > 0 && isspace(sv->data[0])) {
        sv_dec_left(sv, 1);
    }
}

void sv_trim_right(String_View *sv)
{
    while (sv->len > 0 && isspace(sv->data[sv->len-1])) {
        sv_dec_right(sv, 1);
    }
}

void sv_trim(String_View *sv)
{
    sv_trim_left(sv);
    sv_trim_right(sv);
}

// String_View a, res;
// a    = sv("Hello, world");
// res  = sv_split_by_delim(&a, ','); res => 'Hello'
// res  = sv_split_by_delim(&a, ','); res => ' world'
String_View sv_split_by_delim(String_View *sv, char delim)
{
    size_t i = 0;
    while (i < sv->len && sv->data[i] != delim) i++;

    if (i < sv->len) {
        String_View res;
        res.data = sv->data;
        res.len = i;
        sv_dec_left(sv, i + 1);
        return res;
    }

    String_View res = *sv;
    sv_dec_left(sv, sv->len);
    return res;
}

String_View sv_split_by_type(String_View *sv, int (*istype)(int c))
{
    size_t i = 0;
    while (i < sv->len && !istype(sv->data[i])) i++;

    if (i < sv->len) {
        String_View res;
        res.data = sv->data;
        res.len = i;
        sv_dec_left(sv, i + 1);
        return res;
    }

    String_View res = *sv;
    sv_dec_left(sv, sv->len);
    return res;
}

// helpers
char *el_load_file(const char *file_path)
{
    FILE *file = fopen(file_path, "rb");
    if (!file) {
        LOG_ERROR("'%s', %s", file_path, strerror(errno));
        return NULL; 
    }

    fseek(file, 0, SEEK_END);
    size_t file_size = ftell(file);
    rewind(file);

    char *buff = malloc(file_size + 1);
    if (!buff) return NULL;
    size_t bytes_read = fread(buff, 1, file_size, file);
    buff[bytes_read] = '\0';

    return buff;
}

#endif // EL_IMPLEMENTATION

#endif // EL_HEADER
