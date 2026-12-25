#include <stdio.h>
#include "types.h"

typedef enum {
  SEEK_FILE = (1u << 0),
  SEEK_DIR  = (1u << 1),
} Read_Flags;

// TODO :: figure out why tcc is crashing in strlist_append functions

int main(void) {

  mlist program_mem = {0};
  u32_arr id_list = mlist_make(&program_mem, u32_arr, 4096);
    
  for Range(0, 100, i) {
      id_list.data[i] = i*i;
  }

  flag_t myflags = 0;
  flag_set(&myflags, SEEK_FILE);
  printf("%u: do we have all flags?\n",
	 flag_all(myflags, SEEK_FILE | SEEK_DIR));

  str one = str("this is my");
  str two = str(" statement!");
  str new = str_concat(one, two, &program_mem);

  str test_again = str("-10000");
  i32 num = parse_number(test_again);

  // basic sprintf example with strings
  str mybuf = mlist_make(&program_mem, str, 96);
  sprintf(mybuf.data, "%d and %c", num, 'z');
  printf("sprintf_example: [%s]\n", mybuf.data);

  if(str_is_num(test_again))
    printf("string is a number!!!!\n");
  else
    printf("string is not a number!!!\n");

  printf("concat_string: %.*s\n", new.len, new.data);

  // remember to Zero-Initialize stuff plz
  strlist my_list = {};
  str testing = str("yooyo, again!! ");
  strlist_append(&my_list, testing, &program_mem);
  strlist_append(&my_list, str("worlds best, freind!"), &program_mem);
  
  for EachNode(strlist_node*, my_list.head) {
      printf("[%.*s] ", iter->item.len, iter->item.data);
  }

  str long_form = str("Jonathan,24,'86',244,buddy");
  strlist appending = split_string(long_form, ',', &program_mem);

  printf("\n");
  for EachNode(strlist_node*, appending.head) {
      printf("[%.*s] ", iter->item.len, iter->item.data);
  }

  mlist_free_all(&program_mem);
}
