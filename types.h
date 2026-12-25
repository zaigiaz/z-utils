#ifndef DECLARES_H
#define DECLARES_H

#include <stdio.h> 
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <sys/mman.h>

// some snippets from my own writing and inspired by other places on the web (and online friends)
// my own extensions for making C more "modern" with fixed-width types, bump-allocators, string library, etc.

// simple helpful macros
#define countof(a)   (ptrdiff_t)(sizeof(a) / sizeof(*(a)))
#define lengthof(s)  (countof(s) - 1)
#define max(x, y) ((x) > (y) ? (x) : (y))
#define min(x, y) ((x) > (y) ? (y) : (x))

// for print debugging, formatted for emacs compile-mode --------------------
#define ensure_warn(cond, message) if (!(cond)) { fprintf(stderr, "%s:%d: cond: [%s] message: %s", __FILE__, __LINE__, #cond, (message)); }
#define ensure_exit(cond, message) if (!(cond)) { fprintf(stderr, "%s:%d: cond: [%s] message: %s", __FILE__, __LINE__, #cond, (message)); exit(1); }

// Simple Iteration Macros for going over containers
#define Range(lo, hi, iter)        (sz (iter)=lo; (iter)<hi; (iter)++)
#define ReverseRange(lo, hi, iter) (sz (iter)=hi; (iter)>lo; (iter)--)
#define EachNode(T, first)         (T iter = first; iter != NULL; iter = iter->next)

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

typedef uint8_t       b8;
typedef uint32_t      b32;

// remember ptrdiff_t plz
typedef unsigned char utf8;
typedef void *rawptr;
typedef size_t sz;
/* typedef ssize_t usz; */

// ------------------------------
// for handling flags, for api, etc
// ------------------------------

typedef u32 flag_t;

void flag_clear_all(flag_t* b)         { *b = 0; }
void flag_set(flag_t* b, u32 mask)     { *b |= mask;  }
void flag_clear(flag_t* b, u32 mask)   { *b &= ~mask; }
void flag_toggle(flag_t* b, u32 mask)  { *b ^= mask;  }
b8   flag_all(flag_t b, u32 mask)     { return (b & mask) == 0; }
b8   flag_any(flag_t b, u32 mask)     { return (b & mask) != 0; }

// array type ------------------------------
#define arr(T) struct { T *data; sz len; }

typedef arr(u8)     u8_arr;
typedef arr(u16)    u16_arr;
typedef arr(u32)    u32_arr;
typedef arr(i32)    i32_arr;
typedef arr(f32)    f32_arr;
typedef arr(u64)    u64_arr;

// slice type ------------------------------
#define slice(T, ptr, lo, hi) struct {T *data = (ptr) + (lo); (hi); }

// -------------------------
// Memory List (ARENA IMPL) 
// -------------------------

// PLAN :: rewrite temp logic for allowing (easy) single-block scratch allocation
// PLAN :: This way we can have reusable scratch block for string-building, etc.
// PLAN :: head and tail pointers for easy insertion, resetting of blocks, marks, etc | this stack design is limiting to one playstyle

#define DEFAULT_MBLOCK_SIZE (2*1024*1024)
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

  ensure_exit(size <= m->block_size, "object size is larger than block size (mlist)");
  ensure_exit(m->block_amt < m->max_blocks, "allocated larger than max allowed blocks on the mlist");

  if(m->top == NULL || align_up(m->top->bump, 8) + size >= m->block_size) {
    mblock* next_block = virtual_alloc(m->block_size);
    ensure_exit(next_block != NULL, "allocation failure for mlist alloc");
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
  ensure_exit(m->top != NULL, "mlist is empty");
  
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
  ensure_exit(result == 0, "munmap failed");

  m->top = NULL;
  m->block_amt = 0;
}

#define mlist_new(mlist, type) (type*)mlist_alloc((mlist), sizeof(type))
#define mlist_make(mlist, type, len) (type){mlist_alloc((mlist), sizeof(((type){}).data[0]) * (len)), (len)} 

// ------------------------------
// String Functions
// ------------------------------
// TODO :: static functions for splitting a string each time its called (suffix, prefix, in-between)
// length based-strings and string-list
#define str(s) (str){(u8 *)s, lengthof(s)}
#define str_slice(s, lo, hi) (str){.data=(u8 *)s.data+(lo), .len=(hi)-(lo)}
typedef arr(u8) str;

typedef struct strlist_node strlist_node;
struct strlist_node {
  strlist_node *next;
  str           item;
};

typedef struct {
  strlist_node  *head;
  strlist_node  *tail;
} strlist;

b8 is_num(u8 c)   { return (c >= '0' && c <= '9'); }
b8 is_alpha(u8 c) { return (c >= 'a' && c <= 'z'); }

b8 str_is_num(str s) {
  sz start = 0;
  if(s.data[0] == '-')
    start = 1;

  for Range(start, s.len, iter) {
      if(!is_num(s.data[iter]))
	return false;
  }
  return true;
}

i32 parse_number(str s) {
  i32 number = 0;
  sz  start  = 0;
  i8  sign   = 1;

  if(s.data[0] == '-') {
    sign = -1;
    start = 1;
  }
    
  for Range(start, s.len, i) {  number = number*10 + (s.data[i] - '0');  }
  return number * sign;
}

str
str_concat(str one, str two, mlist* mem)
{
    sz new_len = one.len + two.len;
    str concat = (str){ .data=mlist_alloc(mem, new_len), .len=new_len };

    memcpy(concat.data, one.data, one.len);
    memcpy(concat.data + one.len, two.data, two.len);

    return concat;
}

str
str_copy(str s, mlist *m)
{
  str copied = mlist_make(m, str, s.len);
  memcpy(copied.data, s.data, s.len);
  return copied;
}

// TODO :: correct logic here and string insertion logic into list
void
strlist_append(strlist *s, str new_item, mlist *m)
{
  strlist_node* new_node = mlist_alloc(m, sizeof(strlist_node));
  new_node->item = new_item;
  new_node->next = NULL;

  if(s->tail)
    s->tail->next = new_node;
  else 
    s->head = new_node;    

  s->tail = new_node;
}

strlist
split_string(str s, char delim, mlist *m)
{
  strlist split_list = {};
  str sliced         = {};     
  sz last_delim      = 0;

  //  PLAN :: I would love some way to remove branching logic in for-loop
  for Range(0, s.len, iter) {
      if(s.data[iter] == (u8)delim || iter == s.len-1) {
	
	if(iter != s.len-1)
	  sliced = str_slice(s, last_delim, iter);
	else
	  sliced = str_slice(s, last_delim, iter+1);

	str new_item = str_copy(sliced, m);
	strlist_append(&split_list, new_item, m);
	last_delim = iter+1;
      }
  }
  return split_list;
}


#endif
