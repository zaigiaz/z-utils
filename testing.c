#include <stdio.h>
#include "types.h"

int main(void) {

  mlist gui_mem = {0};
  list_u32 id_list = mlist_make(&gui_mem, list_u32, 100);
    
  for Range(0, 100, i) {
     id_list.data[i] = i*2;
  }

  mlist_free_all(&gui_mem);
  printf("max: %d\n", max(3,4));
}
