/*
 * imt:
 *   Single-header utility library for dynamic arrays, String_View,
 *   String_Builder, logging, and file loading.
 */
#ifndef EL_H_
#define EL_H_

#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include <assert.h>
#include <stdarg.h>

#include <stdbool.h>
#include <ctype.h>
#include <errno.h>

//
// Logging
//
#define EL_LOG_PRINT(level_str, fmt, ...)                                         \
    do {                                                                          \
        fprintf(stderr, "[%s] %s:%d (%s): " fmt "\n",                             \
                level_str, __FILE__, __LINE__, __func__, ##__VA_ARGS__);          \
    } while (0)

#ifndef NDEBUG
    #define EL_LOG_ERROR(fmt, ...) EL_LOG_PRINT("ERROR", fmt, ##__VA_ARGS__)
    #define EL_LOG_WARN(fmt, ...)  EL_LOG_PRINT("WARN",  fmt, ##__VA_ARGS__)
    #define EL_LOG_INFO(fmt, ...)  EL_LOG_PRINT("INFO",  fmt, ##__VA_ARGS__)
    #define EL_LOG_DEBUG(fmt, ...) EL_LOG_PRINT("DEBUG", fmt, ##__VA_ARGS__)
#else
    #define EL_LOG_ERROR(fmt, ...) ((void)0)
    #define EL_LOG_WARN(fmt, ...)  ((void)0)
    #define EL_LOG_INFO(fmt, ...)  ((void)0)
    #define EL_LOG_DEBUG(fmt, ...) ((void)0)
#endif

//
// General macros
//
#define EL_UNUSED(value) (void)(value)
#define EL_TODO(message) do { fprintf(stderr, "%s:%d: TODO: %s\n", __FILE__, __LINE__, message); abort(); } while (0)
#define EL_UNREACHABLE(message) do { fprintf(stderr, "%s:%d: UNREACHABLE: %s\n", __FILE__, __LINE__, message); abort(); } while (0)
#define EL_ARRAY_LEN(array) (sizeof(array) / sizeof((array)[0]))
#define EL_SWAP(T, a, b) do { T el_swap_tmp_ = (a); (a) = (b); (b) = el_swap_tmp_; } while (0)

//
// Usage: Dynamic Arrays
//
// #define EL_DA_INIT_CAPACITY 69 // <-- set the initial capacity
//
// typedef struct {
//     int *items;                // <-- type is generic
//     size_t count;
//     size_t capacity;
// } da_int;
//
// da_int arr = {0};
//
// el_da_append(&arr, 10);
//
// int a = { 20, 30 };
// el_da_append_many(&arr, a, 2};
//
// int pop_val = el_da_pop(&arr);
// int first_val = el_da_first(&arr);
// int last_val = el_da_last(&arr);
//
// el_da_free(&arr);
//
#ifndef EL_DA_INIT_CAPACITY
#define EL_DA_INIT_CAPACITY 256
#endif

#define el_da_reserve(da, expected_capacity)                                                 \
    do {                                                                                     \
        size_t el_cap_ = (expected_capacity);                                                \
        if (el_cap_ > (da)->capacity) {                                                      \
            size_t el_new_cap_ = (da)->capacity;                                             \
            if (el_new_cap_ == 0) el_new_cap_ = EL_DA_INIT_CAPACITY;                         \
            while (el_cap_ > el_new_cap_) {                                                  \
                if (el_new_cap_ > (size_t)-1 / 2) { el_new_cap_ = el_cap_; break; }          \
                el_new_cap_ *= 2;                                                            \
            }                                                                                \
            void *el_new_items_ = realloc((da)->items, el_new_cap_ * sizeof(*(da)->items));  \
            assert(el_new_items_ != NULL && "Buy more RAM lol");                             \
            (da)->items = el_new_items_;                                                     \
            (da)->capacity = el_new_cap_;                                                    \
        }                                                                                    \
    } while (0)                                                                              \

#define el_da_append(da, item)                    \
    do {                                          \
        el_da_reserve((da), (da)->count + 1);     \
        (da)->items[(da)->count++] = (item);      \
    } while (0)

#define el_da_append_many(da, new_items, new_items_count)                                    \
    do {                                                                                     \
        size_t el_n_ = (new_items_count);                                                    \
        if (el_n_ > 0) {                                                                     \
            el_da_reserve((da), (da)->count + el_n_);                                        \
            memcpy((da)->items + (da)->count, (new_items), el_n_ * sizeof(*(da)->items));    \
            (da)->count += el_n_;                                                            \
        }                                                                                    \
    } while (0)

#define el_da_resize(da, new_size)        \
    do {                                  \
        el_da_reserve((da), (new_size));  \
        (da)->count = (new_size);         \
    } while (0)

#define el_da_free(da)             \
    do {                           \
        free((da)->items);         \
        (da)->items = NULL;        \
        (da)->count = 0;           \
        (da)->capacity = 0;        \
    } while (0)

#define el_da_pop(da)   (da)->items[(assert((da)->count > 0), --(da)->count)]
#define el_da_first(da) (da)->items[(assert((da)->count > 0), 0)]
#define el_da_last(da)  (da)->items[(assert((da)->count > 0), (da)->count - 1)]

//
// String_View
//
typedef struct {
    const char *data;
    size_t len;
} El_String_View;

#define EL_SV_FMT "%.*s"
#define EL_SV_ARG(sv) (int)(sv)->len, (sv)->data

void el_sv_dec_left(El_String_View *sv, size_t n);
void el_sv_dec_right(El_String_View *sv, size_t n);
void el_sv_trim_left(El_String_View *sv);
void el_sv_trim_right(El_String_View *sv);
void el_sv_trim(El_String_View *sv);
El_String_View el_sv_split_by_delim(El_String_View *sv, char delim);
El_String_View el_sv_split_by_type(El_String_View *sv, int (*istype)(int c));
bool el_sv_trim_prefix(El_String_View *sv, El_String_View prefix);
bool el_sv_trim_suffix(El_String_View *sv, El_String_View suffix);
bool el_sv_eq(El_String_View a, El_String_View b);
bool el_sv_starts_with(El_String_View sv, El_String_View prefix);
bool el_sv_ends_with(El_String_View sv, El_String_View suffix);
bool el_sv_starts_with_cstr(El_String_View sv, const char *cstr);
bool el_sv_ends_with_cstr(El_String_View sv, const char *cstr);

// 
// String_Builder
//
typedef struct {
    char *items;
    size_t count;
    size_t capacity;
} El_String_Builder;

void el_sb_append_cstr(El_String_Builder *sb, const char *s);
int el_sb_appendf(El_String_Builder *sb, const char *fmt, ...);
void el_sb_append_null(El_String_Builder *sb);
void el_sb_append_sv(El_String_Builder *sb, El_String_View sv);
void el_sb_append_sb(El_String_Builder *a, const El_String_Builder *b);

//
// Conversion between C strings, String_View, String_Builder
//
char *el_cstr_from_sv(El_String_View *sv);
char *el_cstr_from_sb(El_String_Builder *sb); // sb.items ?
// above 2 function, caller free

El_String_View el_sv_from_cstr(const char *cstr);
El_String_View el_sv_from_sb(El_String_Builder *sb);

El_String_Builder el_sb_from_cstr(const char *cstr);
El_String_Builder el_sb_from_sv(El_String_View sv);

//
// Helpers
//
char *el_load_file(const char *file_path); // caller frees

#ifdef EL_STRIP_PREFIX
    #define LOG_PRINT   EL_LOG_PRINT
    #define LOG_ERROR   EL_LOG_ERROR
    #define LOG_WARN    EL_LOG_WARN
    #define LOG_INFO    EL_LOG_INFO
    #define LOG_DEBUG   EL_LOG_DEBUG

    #define UNUSED      EL_UNUSED
    #define TODO        EL_TODO
    #define UNREACHABLE EL_UNREACHABLE
    #define ARRAY_LEN   EL_ARRAY_LEN
    #define SWAP        EL_SWAP

    #define DA_INIT_CAPACITY        EL_DA_INIT_CAPACITY
    #define da_reserve              el_da_reserve
    #define da_append               el_da_append
    #define da_append_many          el_da_append_many
    #define da_resize               el_da_resize
    #define da_free                 el_da_free
    #define da_pop                  el_da_pop
    #define da_first                el_da_first
    #define da_last                 el_da_last

    #define String_View             El_String_View
    #define SV_FMT                  EL_SV_FMT
    #define SV_ARG                  EL_SV_ARG
    #define sv_dec_left             el_sv_dec_left
    #define sv_dec_right            el_sv_dec_right
    #define sv_trim_left            el_sv_trim_left
    #define sv_trim_right           el_sv_trim_right
    #define sv_trim                 el_sv_trim
    #define sv_split_by_delim       el_sv_split_by_delim
    #define sv_split_by_type        el_sv_split_by_type
    #define sv_trim_prefix          el_sv_trim_prefix
    #define sv_trim_suffix          el_sv_trim_suffix
    #define sv_eq                   el_sv_eq
    #define sv_starts_with          el_sv_starts_with
    #define sv_ends_with            el_sv_ends_with
    #define sv_starts_with_cstr     el_sv_starts_with_cstr
    #define sv_ends_with_cstr       el_sv_ends_with_cstr

    #define String_Builder          El_String_Builder
    #define sb_append_cstr          el_sb_append_cstr
    #define sb_appendf              el_sb_appendf
    #define sb_append_null          el_sb_append_null
    #define sb_append_sv            el_sb_append_sv
    #define sb_append_sb            el_sb_append_sb
    
    #define cstr_from_sv            el_cstr_from_sv
    #define cstr_from_sb            el_cstr_from_sb
    #define sv_from_cstr            el_sv_from_cstr
    #define sv_from_sb              el_sv_from_sb
    #define sb_from_cstr            el_sb_from_cstr
    #define sb_from_sv              el_sb_from_sv

    #define load_file               el_load_file
#endif // EL_STRIP_PREFIX

#ifdef EL_IMPLEMENTATION

void el_sv_dec_left(El_String_View *sv, size_t n)
{
    assert(sv != NULL);
    if (n > sv->len) n = sv->len;
    sv->data += n;
    sv->len  -= n;
}

void el_sv_dec_right(El_String_View *sv, size_t n)
{
    assert(sv != NULL);
    if (n > sv->len) n = sv->len;
    sv->len -= n;
}

void el_sv_trim_left(El_String_View *sv)
{
    assert(sv != NULL);
    while (sv->len > 0 && isspace((unsigned char)sv->data[0])) {
        el_sv_dec_left(sv, 1);
    }
}

void el_sv_trim_right(El_String_View *sv)
{
    assert(sv != NULL);
    while (sv->len > 0 && isspace((unsigned char)sv->data[sv->len - 1])) {
        el_sv_dec_right(sv, 1);
    }
}

void el_sv_trim(El_String_View *sv)
{
    el_sv_trim_left(sv);
    el_sv_trim_right(sv);
}

El_String_View el_sv_split_by_delim(El_String_View *sv, char delim)
{
    assert(sv != NULL);
    size_t i = 0;
    while (i < sv->len && sv->data[i] != delim) i++;

    if (i < sv->len) {
        El_String_View res = { .data = sv->data, .len = i };
        el_sv_dec_left(sv, i + 1);
        return res;
    }

    El_String_View res = *sv;
    el_sv_dec_left(sv, sv->len);
    return res;
}

El_String_View el_sv_split_by_type(El_String_View *sv, int (*istype)(int c))
{
    assert(sv != NULL && istype != NULL);
    size_t i = 0;
    while (i < sv->len && !istype((unsigned char)sv->data[i])) i++;

    if (i < sv->len) {
        El_String_View res = { .data = sv->data, .len = i };
        el_sv_dec_left(sv, i + 1);
        return res;
    }

    El_String_View res = *sv;
    el_sv_dec_left(sv, sv->len);
    return res;
}

bool el_sv_trim_prefix(El_String_View *sv, El_String_View prefix)
{
    assert(sv != NULL);
    if (sv->len < prefix.len) return false;
    if (prefix.len > 0 && memcmp(sv->data, prefix.data, prefix.len) != 0) return false;
    el_sv_dec_left(sv, prefix.len);
    return true;
}

bool el_sv_trim_suffix(El_String_View *sv, El_String_View suffix)
{
    assert(sv != NULL);
    if (sv->len < suffix.len) return false;
    size_t offset = sv->len - suffix.len;
    if (suffix.len > 0 && memcmp(sv->data + offset, suffix.data, suffix.len) != 0) return false;
    el_sv_dec_right(sv, suffix.len);
    return true;
}

bool el_sv_eq(El_String_View a, El_String_View b)
{
    if (a.len != b.len) return false;
    if (a.len == 0) return true;
    return memcmp(a.data, b.data, a.len) == 0;
}

bool el_sv_starts_with(El_String_View sv, El_String_View prefix)
{
    if (prefix.len > sv.len) return false;
    El_String_View actual = { .data = sv.data, .len = prefix.len };
    return el_sv_eq(prefix, actual);
}

bool el_sv_ends_with(El_String_View sv, El_String_View suffix)
{
    if (suffix.len > sv.len) return false;
    El_String_View actual = { .data = sv.data + sv.len - suffix.len, .len = suffix.len };
    return el_sv_eq(suffix, actual);
}

bool el_sv_starts_with_cstr(El_String_View sv, const char *cstr)
{
    return el_sv_starts_with(sv, el_sv_from_cstr(cstr));
}

bool el_sv_ends_with_cstr(El_String_View sv, const char *cstr)
{
    return el_sv_ends_with(sv, el_sv_from_cstr(cstr));
}

void el_sb_append_cstr(El_String_Builder *sb, const char *s)
{
    assert(sb != NULL && s != NULL);
    el_da_append_many(sb, s, strlen(s));
}

int el_sb_appendf(El_String_Builder *sb, const char *fmt, ...)
{
    assert(sb != NULL && fmt != NULL);
    va_list args;

    va_start(args, fmt);
    int n = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (n < 0) return n;

    el_da_reserve(sb, sb->count + (size_t)n + 1);
    char *dest = sb->items + sb->count;

    va_start(args, fmt);
    vsnprintf(dest, (size_t)n + 1, fmt, args);
    va_end(args);

    sb->count += (size_t)n;
    return n;
}

void el_sb_append_null(El_String_Builder *sb)
{
    assert(sb != NULL);
    el_da_append(sb, '\0');
}

void el_sb_append_sv(El_String_Builder *sb, El_String_View sv)
{
    assert(sb != NULL);
    el_da_append_many(sb, sv.data, sv.len);
}

void el_sb_append_sb(El_String_Builder *a, const El_String_Builder *b)
{
    assert(a != NULL && b != NULL);
    if (b->count == 0) return;
    if (a == b) {
        size_t n = b->count;
        el_da_reserve(a, a->count + n);
        memcpy(a->items + a->count, a->items, n);
        a->count += n;
        return;
    }
    el_da_append_many(a, b->items, b->count);
}

char *el_cstr_from_sv(El_String_View *sv)
{
    char *buff = malloc(sv->len + 1);
    assert(buff != NULL);
    if (sv->len > 0) memcpy(buff, sv->data, sv->len);
    buff[sv->len] = '\0';
    return buff;
}

char *el_cstr_from_sb(El_String_Builder *sb)
{
    assert(sb != NULL);
    char *buff = malloc(sb->count + 1);
    assert(buff != NULL);
    if (sb->count > 0) memcpy(buff, sb->items, sb->count);
    buff[sb->count] = '\0';
    return buff;
}

El_String_View el_sv_from_cstr(const char *cstr)
{
    assert(cstr != NULL);
    El_String_View sv = {
        .data = cstr,
        .len = strlen(cstr),
    };
    return sv;
}

El_String_View el_sv_from_sb(El_String_Builder *sb)
{
    El_String_View sv = {
        .data = sb->items,
        .len = sb->count,
    };
    return sv;
}

El_String_Builder el_sb_from_cstr(const char *cstr)
{
    El_String_Builder sb = {0};
    el_sb_append_cstr(&sb, cstr);
    return sb;
}

El_String_Builder el_sb_from_sv(El_String_View sv)
{
    El_String_Builder sb = {0};
    el_sb_append_sv(&sb, sv);
    return sb;
}

// Usage:
// char *src = el_load_file(file_path);
// if(!src) return EXIT_FAILURE;
char *el_load_file(const char *file_path)
{
    assert(file_path != NULL);
    FILE *file = fopen(file_path, "rb");
    if (!file) {
        EL_LOG_ERROR("'%s': %s", file_path, strerror(errno));
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);

    char *buff = malloc((size_t)(file_size) + 1);
    size_t bytes_read = fread(buff, 1, (size_t)file_size, file);
    buff[bytes_read] = '\0';
    fclose(file);

    return buff;
}

#endif // EL_IMPLEMENTATION

#endif // EL_H_
