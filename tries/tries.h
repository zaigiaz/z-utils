#ifndef TRIES_H
#define TRIES_H

// TODO :: either use RAW -> Typed abstraction
//         or just use one rawptr and cast with macro (this is more difficult with mulitple structs and pointers)

#define Define_Trie(Name, T) \
  typedef struct _##Name##_Tnode { struct _##Name##_Tnode* children[4]; string key; (T) data }; \
  typedef struct { _##Name##_Tnode *root; sz curr_nodes; sz max_nodes; } _##Name##_Trie; \

typedef struct Raw_Tnode Raw_Tnode
struct Raw_Tnode {
  Raw_Tnode*  children[4];
  string      key;
  rawptr      data;
};

typedef struct {
  Raw_Tnode   *root;
  sz          cur_nodes;
  sz          max_nodes;
} Raw_Trie;

void
Trie_Init_Raw(Trie_Raw *t, mlist m, sz upper)
{
  t->root = mlist_alloc(m, sizeof(t));
  t->current_nodes = 1;
  t->max_nodes = upper;
}


// TODO :: look at logic of how this works

void
Trie_Insert_Raw(Tnode_Raw *root, sz stride, mlist m)
{

}

void
Trie_Get_Raw(Tnode_Raw)
{
  
}

#define Trie_Init(name, type, mlist) 
#define Trie_Insert(name, val, mlist)
#define Trie_Get(name, type)

#endif
