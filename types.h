#ifndef DECLARES_H
#define DECLARES_H

#include <stdio.h> 
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <sys/mman.h>
#include <errno.h>

// some snippets from my own writing and inspired by other places on the web (and online frenz)
// and some of my own extensions for making C more "modern" with fixed-width types, bump-allocators, string library, etc.

// simple helpful macros
#define countof(a)   (ptrdiff_t)(sizeof(a) / sizeof(*(a)))
#define lengthof(s)  (countof(s) - 1)

#define max(x, y) ((x) > (y) ? (x) : (y))
#define min(x, y) ((x) > (y) ? (y) : (x))

// for print debugging, formatted for emacs compile-mode --------------------
#define error_warn(err_str) do {					\
    fprintf(stderr, "%s:%d: warn: %s", __FILE__, __LINE__, (err_str));	\
  }  while (0)

#define ensure(cond, message) if (!(cond)) { fprintf(stderr, "%s:%d: cond: [%s] message: %s", __FILE__, __LINE__, #cond, (message)); exit(1); }

// Simple Iteration Macros for going over containers
#define Range(lo, hi, iter) (sz (iter)=lo; (iter)<hi; (iter)++)
#define ReverseRange(lo, hi, iter) (sz (iter)=hi; (iter)>lo; (iter)--)

// no stdbool here (in case we arent using c23)
#define true 1
#define false 0

// signed and unsigned types
typedef uint8_t       u8;
typedef uint16_t      u16;
typedef uint32_t      u32;
typedef uint64_t      u64;
typedef int8_t        i8;
typedef int16_t       i16;
typedef int32_t       i32;
typedef int64_t       i64;
typedef float         f32;
typedef double        f64;

typedef unsigned char utf8;
// typedef ptrdiff_t size;
typedef void *rawptr;
typedef size_t sz;
typedef ssize_t usz;

typedef uint8_t       b8;
typedef uint32_t      b32;

// length based-strings
#define string(s) (string){(u8 *)s, lengthof(s)}
typedef struct {
  u8  *data;
  sz  len;
} string;

// array type
#define list(T) struct { T *data; sz len; }

typedef list(u8)     list_u8;
typedef list(u16)    list_u16;
typedef list(u32)    list_u32;
typedef list(i32)    list_i32;
typedef list(f32)    list_f32;
typedef list(u64)    list_u64;

// NOTE :: maybe replace with something else? actual specialized type?
typedef list(string) list_string;

// ------------------------------
// for handling flags, for api, etc
// ------------------------------

typedef u32 flag_t;

inline void flag_clear_all(flag_t b)         { b = 0; }
inline b8   flag_any(flag_t b, u32 mask)     { return (b & mask) != 0; }
inline b8   flag_all(flag_t b, u32 mask)     { return (b & mask) == 0; }
inline void flag_set(flag_t b, u32 mask)     { b |= mask;  }
inline void flag_clear(flag_t b, u32 mask)   { b &= ~mask; }
inline void flag_toggle(flag_t b, u32 mask)  { b ^= mask;  }

// -------------------------
// Memory List (ARENA IMPL) 
// -------------------------

// TODO :: rewrite scratch and temp logic for allowing (easy) single-block scratch allocation

#define DEFAULT_MBLOCK_SIZE (4*1024*1024)
typedef struct mblock mblock;
struct mblock {
  u64      bump;
  mblock  *prev;
};

typedef struct {
  mblock  *top;
  u64     block_size;
  u32     block_amt;
  u32     max_blocks;
} mlist;

void mem_zero(rawptr mem, sz size) {
  memset(mem, 0, size);
}

// memory alignment function
sz align_up(sz ptr, sz size) {
  return (ptr + size - 1) / size  * size;
}

rawptr virtual_alloc(sz size) {
  rawptr result = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
  if (result == MAP_FAILED) { result = NULL; }
  return result;
}

rawptr
mlist_alloc(mlist * m, sz size)
{
  if(m->block_size <= 0) {
    m->block_size = DEFAULT_MBLOCK_SIZE;
    m->max_blocks = 150;
    m->block_amt = 0;
  }

  ensure(size <= m->block_size, "object size is larger than block size (mlist)");
  ensure(m->block_amt < m->max_blocks, "allocated larger than max allowed blocks on the mlist");

  if(m->top == NULL || align_up(m->top->bump, 8) + size >= m->block_size) {
    mblock* next_block = virtual_alloc(m->block_size);
    ensure(next_block != NULL, "allocation failure for mlist alloc");
    next_block->prev = m->top;
    next_block->bump = sizeof(mblock);
    m->top = next_block;
    m->block_amt += 1;
  }

  m->top->bump = align_up(m->top->bump, 8);
  rawptr result = (rawptr)m->top + m->top->bump;
  m->top->bump += size;

  mem_zero(result, size);
  return result;
}

typedef struct {
  u64    bump;
  mblock *block;
} mlist_temp;

mlist_temp mlist_temp_begin(mlist *m) {
  if(m->top != NULL) {
    return (mlist_temp){m->top->bump, m->top};
  } else {
    return (mlist_temp){0, NULL};
  }
}

void mlist_temp_end(mlist *m, mlist_temp temp) {
  ensure(m->top != NULL, "mlist is empty");
  
  while (m->top != temp.block && m->top->prev != NULL) {
    mblock *prev_block = m->top->prev;
    munmap(m->top, m->block_size);
    m->top = prev_block;
  } 

  m->top->bump = temp.bump;
}

void mlist_free_all(mlist *m) {
  mlist_temp_end(m, (mlist_temp){0, NULL});

  mblock *last = m->top;
  i32 result = munmap(last, m->block_size);
  ensure(result == 0, "munmap failed");

  m->top = NULL;
  m->block_amt = 0;
}

// TODO :: make new (list-init) macro
#define mlist_new(mlist, type) (type*)mlist_alloc((mlist), sizeof(type))
#define mlist_make(mlist, type, len) (type){mlist_alloc((mlist), sizeof(((type){}).data[0]) * (len)), (len)} 

// ------------------------------
// String Functions
// ------------------------------

// TODO :: static functions for splitting a string each time its called (suffix, prefix, in-between)

string
string_concat(string one, string two, mlist* mem)
{
    sz new_len = one.len + two.len;
    string concat = (string){ .data=mlist_alloc(mem, new_len), .len=new_len };
    u16 two_iter = 0;
  
    for Range(0, one.len, iter)       { concat.data[iter] = one.data[iter]; }
    for Range(one.len, new_len, iter) { concat.data[iter] = two.data[two_iter]; ++two_iter; }
    return concat;
}

static string split_string(string s, char delim) {
  return string("implement plz");
}

u32 parse_number(string s) {
  u32 number = 0;
  for Range(0, s.len, i) {
      number = number*10 + (s.data[i] - '0');
  }
  return number;
}

#endif
