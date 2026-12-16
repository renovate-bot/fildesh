#include "brbtree_validation.h"

#include "rbtree_validation.h"
#include "src/lib/kv/bstree.h"


static void validate_shape(const FildeshKV* map, size_t x) {
  size_t l, r;
  assert(kexists_FildeshKVE(&map->at[x]));
  if (IsBroadLeaf(x)) {return;}
  l = SplitOf(x, 0);
  r = SplitOf(x, 1);
  if (Nullish(r)) {
    assert(Nullish(l) && (IsRoot(x) || RedColorOf(x)));
    return;
  }
  assert(JointOf(r) == x);
  if (!Nullish(l)) {
    assert(l != r && JointOf(l) == x);
    validate_shape(map, l);
  }
  validate_shape(map, r);
  if (RedColorOf(r) && IsLeaf(r)) {
    assert(!RedColorOf(x));
    if (IsBroadLeaf(r)) {
      assert(Nullish(l));
    }
    else {
      assert(map->at[r].size > FildeshKVE_splitksize_max);
      assert(Nullish(l) || (RedColorOf(l) && IsLeaf(l) && !IsBroadLeaf(l)));
    }
  }
  else if (Nullish(l)) {
    /* The four-entry case is unbalanced with a three-entry RHS black subtree.*/
    assert(IsRoot(x) && !RedColorOf(x) && !RedColorOf(r) && !IsLeaf(r));
    assert(!Nullish(SplitOf(r, 0)) || IsBroadLeaf(SplitOf(r, 1)));
    assert(RedColorOf(SplitOf(r, 1)) && IsLeaf(SplitOf(r, 1)));
  }
  else {
    assert(!RedColorOf(l) || !IsLeaf(l));
  }
}

/** Verify that the map is fairly compact.
 *
 * As long as keys are small enough, our broadleaf red-black tree
 * makes sure to keep a node/entry ratio less than 75% in every subtree.
 *
 * In terms of compression factor, this means that a broadleaf red-black tree
 * is 25% smaller than a conventional red-black tree.
 * In terms of capability, the broadleaf red-black tree can hold 1/3 more nodes
 * (that's not 1/3 more data unless keys & values are stored directly in nodes).
 **/
  void
validate_FildeshKV_BRBTREE(const FildeshKV* map)
{
  bool all_keys_small_enough = true;
  size_t id_count = 0;
  size_t node_count = 0;
  size_t free_count = 0;
  const size_t capacity = fildesh_size_of_lgcount(1, map->allocated_lgcount);
  FildeshKV_id_t id;
  size_t i;

  for (i = map->freelist_head; i != capacity; i = map->at[i].joint) {
    assert(i < capacity && !kexists_FildeshKVE(&map->at[i]));
    free_count += 1;
    assert(free_count <= capacity);
  }
  if (map->freelist_head != 0) {
    assert(IsRoot(0));
    validate_shape(map, 0);
  }

  for (id = first_FildeshKV(map);
       !fildesh_nullid(id);
       id = next_at_FildeshKV(map, id))
  {
    size_t x = id/2;
    id_count += 1;
    if ((id & 1) == 0) {
      node_count += 1;
    }
    if (ksize_FildeshKVE_size(map->at[x].size) > FildeshKVE_splitksize_max) {
      all_keys_small_enough = false;
    }
  }
  assert(free_count + node_count == capacity);
  if (id_count > 1 && all_keys_small_enough) {
    /* Guarantee 25% compression.*/
    assert(4*node_count <= 3*id_count);
    if (id_count != 4) {
      /* Strict inequality, usually.*/
      assert(4*node_count < 3*id_count);
    }
  }

  /* Validate red-black tree rules except in the special four-entry case.*/
  if (id_count != 4) {
    validate_FildeshKV_RBTREE(map);
  }
}
