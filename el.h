#ifndef EL_HEADER
#define EL_HEADER

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>
#include <assert.h>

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
#define SWAP(T, a, b) do { T t = a; a = b; b = t; } while (0)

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
// nob_da_append(&xs, 69);
// nob_da_append(&xs, 420);
// nob_da_append(&xs, 1337);
//
// for (size_t i = 0; i < xs.count; ++i) printf("%d\n", xs.items[i]);
// ```
#ifndef DA_INIT_CAPACITY
#define DA_INIT_CAPACITY 256
#endif

#define da_reserve(da, expected_capacity)                                              \
    do {                                                                               \
        if ((expected_capacity) > (da)->capacity) {                                    \
            if ((da)->capacity == 0) {                                                 \
                (da)->capacity = DA_INIT_CAPACITY;                                     \
            }                                                                          \
            while ((expected_capacity) > (da)->capacity) {                             \
                (da)->capacity *= 2;                                                   \
            }                                                                          \
            (da)->items = realloc((da)->items, (da)->capacity * sizeof(*(da)->items)); \
            assert((da)->items != NULL && "Buy more RAM lol");                         \
        }                                                                              \
    } while (0)

#define da_append(da, item)                    \
    do {                                       \
        da_reserve((da), (da)->count + 1);     \
        (da)->items[(da)->count++] = (item);   \
    } while (0)

#define da_append_many(da, new_items, new_items_count)                                                 \
    do {                                                                                               \
        if ((new_items_count) > 0) {                                                                   \
            da_reserve((da), (da)->count + (new_items_count));                                         \
            memcpy((da)->items + (da)->count, (new_items), (new_items_count) * sizeof(*(da)->items));  \
            (da)->count += (new_items_count);                                                          \
        }                                                                                              \
    } while (0)                                                                                        \

#define da_resize(da, new_size)        \
    do {                               \
        da_reserve((da), (new_size));  \
        (da)->count = (new_size);      \
    } while (0)

#define da_free(da)             \
    do {                        \
        free((da)->items);      \
        (da)->items = NULL;     \
        (da)->count = 0;        \
        (da)->capacity = 0;     \
    } while (0)

#define da_pop(da)   (da)->items[(assert((da)->count > 0), --(da)->count)]
#define da_first(da) (da)->items[(assert((da)->count > 0), 0)]
#define da_last(da)  (da)->items[(assert((da)->count > 0), (da)->count - 1)]

// Conversion between c strings, StringView, String_Builder
//
// const char *cstr_from_sv(); // same as sv_to_cstr()
// const char *cstr_from_sb(); // sb.items not needed
// 
// String_View sv_from_cstr(); // ok
// String_View sv_from_sb();   // ok
// 
// String_Builder sb_from_cstr(); // sb_append_cstr() ?
// String_Builder sb_from_sv();   // ok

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
const char *sv_to_cstr(String_View *sv);
void sv_dec_left(String_View *sv, size_t n);
void sv_dec_right(String_View *sv, size_t n);
void sv_trim_left(String_View *sv);
void sv_trim_right(String_View *sv);
void sv_trim(String_View *sv);
String_View sv_split_by_delim(String_View *sv, char delim);
String_View sv_split_by_type(String_View *sv, int (*istype)(int c));
bool sv_trim_prefix(String_View *sv, String_View prefix);
bool sv_trim_suffix(String_View *sv, String_View suffix);
bool sv_eq(String_View a, String_View b);
bool sv_starts_with(String_View sv, String_View prefix);
bool sv_ends_with(String_View sv, String_View suffix);
bool sv_starts_with_cstr(String_View sv, const char *cstr);
bool sv_ends_with_cstr(String_View sv, const char *cstr);

// String_Builder. Example:
typedef struct {
    char *items;
    size_t count;
    size_t capacity;
} String_Builder;

void sb_append_cstr(String_Builder *sb, const char *s);
int sb_appendf(String_Builder *sb, const char *fmt, ...);
void sb_append_null(String_Builder *sb);
void sb_append_sv(String_Builder *sb, String_View sv);
void sb_append_sb(String_Builder *a, String_Builder *b);
String_View sv_from_sb(String_Builder sb);
String_Builder sb_from_sv(String_View sv);

// el_helpers
char *load_file(const char *file_path);

#ifdef EL_IMPLEMENTATION

// String_View EL_IMPLEMENTATION
String_View sv_from_cstr(const char *cstr)
{
    String_View sv;
    sv.data = cstr;
    sv.len = strlen(cstr);
    return sv;
}


// dont forget to free it
const char *sv_to_cstr(String_View *sv)
{
    char *buff = malloc(sv->len + 1);
    assert(buff != NULL);
    strncpy(buff, sv->data, sv->len);
    buff[sv->len] = '\0';
    return buff;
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

bool sv_trim_prefix(String_View *sv, String_View prefix)
{
    if (sv->len < prefix.len) {
        return false;
    }
    
    for (size_t i = 0; i < prefix.len; ++i) {
        if (sv->data[i] != prefix.data[i]) {
            return false;
         } 
    }

    sv_dec_left(sv, prefix.len);
    return true;
}

bool sv_trim_suffix(String_View *sv, String_View suffix)
{
    if (sv->len < suffix.len) {
        return false;
    }

    size_t offset = sv->len - suffix.len;
    for (size_t i = 0; i < suffix.len; i++) {
        if (sv->data[offset + i] != suffix.data[i]) {
            return false;
        }
    }

    //sv_dec_right(sv, suffix.len);
    sv->len -= suffix.len; // more efficient ?
    return true;
}

bool sv_eq(String_View a, String_View b)
{
    if (a.len != b.len) {
        return false;
    }
    
    for (size_t i = 0; i < a.len; ++i) {
        if (a.data[i] != b.data[i]) {
            return false;
        } 
    }

    return true;
}

bool sv_starts_with(String_View sv, String_View prefix)
{
    if (prefix.len <= sv.len) {
        String_View actual = { sv.data, prefix.len };
        return sv_eq(prefix, actual);
    }
    return false;
}

bool sv_ends_with(String_View sv, String_View suffix)
{
    if (suffix.len <= sv.len) {
        String_View actual = { sv.data + sv.len - suffix.len, suffix.len };
        return sv_eq(suffix, actual);
    }
    return false;
}

bool sv_starts_with_cstr(String_View sv, const char *cstr)
{
    return sv_starts_with(sv, sv_from_cstr(cstr));
}

bool sv_ends_with_cstr(String_View sv, const char *cstr)
{
    return sv_ends_with(sv, sv_from_cstr(cstr));
}

// String_Builder Implementation
void sb_append_cstr(String_Builder *sb, const char *s) 
{
    da_append_many(sb, s, strlen(s));
}

int sb_appendf(String_Builder *sb, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    int n = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (n < 0) return n;

    // reserve space for n characters + 1 null terminator written by vsnprintf
    da_reserve(sb, sb->count + n + 1);
    char *dest = sb->items + sb->count;

    va_start(args, fmt);
    vsnprintf(dest, n + 1, fmt, args);
    va_end(args);

    sb->count += n; // exclude the trailing '\0' from count
    return n;
}

void sb_append_null(String_Builder *sb) 
{
    da_append(sb, '\0');
}

void sb_append_sv(String_Builder *sb, String_View sv)
{
    da_append_many(sb, sv.data, sv.len);
}

void sb_append_sb(String_Builder *a, String_Builder *b)
{
    if (b->count == 0) return;
    if (a == b) {
        size_t n = b->count;
        da_reserve(a, a->count + n);
        memcpy(a->items + a->count, a->items, n);
        a->count += n;
        return;
    }
    da_append_many(a, b->items, b->count);
}

String_View sv_from_sb(String_Builder sb)
{
    String_View sv = {0};
    sv.data = sb.items;
    sv.len = sb.count;
    return sv;
}

// String_View    sv = sv_from_cstr("from sv");
// String_Builder sb = sb_from_sv(sv);
String_Builder sb_from_sv(String_View sv)
{
    String_Builder sb = {0};
    sb_append_sv(&sb, sv);
    return sb;
}

// helpers
char *load_file(const char *file_path)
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
