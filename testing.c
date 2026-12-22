#include <stdio.h>
#include "types.h"

int main(void) {

  mlist gui_mem = {0};
  u32_arr id_list = mlist_make(&gui_mem, u32_arr, 1024);
    
  for Range(0, 100, i) { id_list.data[i] = i*2;  }

  str one_s = str("this is my");
  str two_s = str(" statement!");
  str new_s = str_concat(one_s, two_s, &gui_mem);

  str test_again = str("2048");
  i32 num = parse_number(test_again);

  printf("%d: ", num);

  if(str_is_num(test_again))
    printf("string is a number!!!!\n");
  else
    printf("string is not a number!!!\n");

  printf("%*s\n", new_s.len, new_s.data);

  mlist_free_all(&gui_mem);
}

