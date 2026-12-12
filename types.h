#ifndef DECLARES_H
#define DECLARES_H

#include <stdio.h> 
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// some snippets from https://nullprogram.com/blog/2023/10/08/ and other places on the web
// and some of my own extensions for making C more "modern"

// simple helpful macros
#define countof(a)   (ptrdiff_t)(sizeof(a) / sizeof(*(a)))
#define lengthof(s)  (countof(s) - 1)
#define countbits(x) (sizeof((x)) * 8)
#define mem_zero(x)  (memset((x), 0, sizeof((x))))

// for printf debugging, formatted for emacs compile-mode --------------------
#define error_warn(err_str) do {					\
    fprintf(stderr, "%s:%d: warn: %s", __FILE__, __LINE__, (err_str));	\
  }  while (0)

#define error_exit(err_str) error_warn(err_str); exit(1);

// Iteration Macros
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
typedef ptrdiff_t size;
typedef void *rawptr;
typedef size_t sz;

typedef uint8_t       b8;
typedef uint32_t      b32;

// length based-strings
#define string(s) (string){(u8 *)s, lengthof(s)}
typedef struct {
  u8  *data;
  sz  len;
} string;

// array type
#define array(T) struct { T *data; sz len; }

// TODO :: change when memlist is implemented
#define array_init(name, T, length) do {	\
    (name).data = malloc(sizeof(T) * (length));	\
    (name).len = (length);			\
  } while (0) 

typedef array(u8)  list_u8;
typedef array(i32) list_i32;
typedef array(u32) list_u32;
typedef array(u64) list_u64;
typedef array(string) string_list;

// bitset for handling flags, and representing membership in a set, etc
typedef struct {
  u32 data;
  u8  cap;
} bset;

void bset_init(bset * bset) {
  bset->data = 0;
  bset->cap = 32;
}

// change so these just operate on u32, instead of struct
static void bset_clear_all(bset * b)        { b->data = 0; }
static b8   bset_any(bset * b, u32 mask)    { return (b->data & mask) != 0; }
static b8   bset_all(bset * b, u32 mask)    { return (b->data & mask) == 0; }
static void bset_set(bset * b, u32 mask)    { b->data |= mask;  }
static void bset_clear(bset * b, u32 mask)  { b->data &= ~mask; }
static void bset_toggle(bset * b, u32 mask) { b->data ^= mask;  }
static b8   bset_get_index(bset *b, u8 idx) { return (b->data >> idx) & 1u; }
static void bset_set_index(bset *b, u8 idx) { (b->data >> idx) | 1u; }

#define DEFAULT_MBLOCK_SIZE (10*1024)
typedef struct mblock mblock;
struct mblock {
  rawptr  data;
  u32     used;
  u32     capacity;
  mblock  *prev;
};

// list of memory blocks, one temp block, and amount of blocks in list
// wrapper around malloc() to use arena-allocator pattern (C99, and platform independent)
typedef struct {
  mblock  *top;
  mblock  temp;
  u32     block_amt;
} mlist;

mblock mblock_alloc()
{
  mblock newblock;
  newblock.data = malloc(DEFAULT_MBLOCK_SIZE);
  newblock.used = 0;
  newblock.capacity = DEFAULT_MBLOCK_SIZE;
  return newblock;
}

rawptr mlist_alloc(mlist * m, sz obj_size)
{
  if ((m->top->data == NULL) && (m->top->prev == NULL))
    {
      m->top->prev = m->top;
      *m->top = mblock_alloc();
      m->block_amt += 1;
    }  

  if (obj_size > (m->top->capacity - m->top->used)) {
      m->top->prev = m->top;
      *m->top = mblock_alloc();
      m->block_amt += 1;
  }

  rawptr result = (rawptr)m->top->data + m->top->used;
  m->top->used += obj_size;
  return result;
}

void mlist_reset(mlist *m)
{
  for(mblock *iter = m->top; iter != NULL; iter = iter->prev)
    {
      free(iter->data);
      iter->used = 0;
    }
}

// ex.
// u32 * data = mlist_alloc(&gui_mlist, sizeof(u32));

// TODO :: IMPLEMENT
//void mlist_free_all(memlist *mlist)
//void mlist_temp_alloc(memlist *mlist)

#endif

