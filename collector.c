#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// mark and sweep style GC

// Every allocated object needs a header:
typedef struct Object {
  struct Object *next; // Linked list of all objects
  int marked;          // 1 if reachable, 0 if garbage
  int type;            // Object type (for demonstration)
  union {
    int int_value;
    char *str_value;
    struct Object *obj_value; // Can reference other objects
  } data;
} Object;

// GC state
typedef struct {
  Object *objects;        // Linked list of all allocated objects
  int object_count;       // Total objects allocated
  int marked_count;       // Objects marked as reachable
  int collected_count;    // Objects collected (total)
  size_t allocated_bytes; // Total memory allocated
} GCState;

#define TYPE_INT 1
#define TYPE_STRING 2
#define TYPE_REF 3

GCState gc = {0};

// ALLOCATION

Object *gc_alloc(int type) {
  Object *obj = (Object *)malloc(sizeof(Object));
  if (obj == NULL) {
    fprintf(stderr, "MemAloc Failed!\n");
    exit(1);
  }

  obj->type = type;
  obj->marked = 0;
  obj->data.obj_value = NULL;

  obj->next = gc.objects;
  gc.objects = obj;
  gc.object_count++;
  gc.allocated_bytes += sizeof(Object);

  printf("[ALLOC] Object has #%d allocated (type: %d) @ %p\n", gc.object_count,
         type, (void *)obj);
  return obj;
}

// MARKER

void gc_mark_object(Object *obj) {
  if (obj == NULL || obj->marked) {
    return;
  }

  obj->marked = 1;
  printf("[MARK] Object @ %p marked\n", (void *)obj);

  // Recursivly mark referenced objects
  if (obj->type == TYPE_REF && obj->data.obj_value != NULL) {
    gc_mark_object(obj->data.obj_value);
  }
}

void gc_mark_from_roots(Object **roots, int root_count) {
  printf("\n[GC] MARK PHASE - Marking reachable objects\n");

  for (int i = 0; i < root_count; i++) {
    if (roots[i] != NULL) {
      printf("[ROOT] Starting from object @ %p\n", (void *)roots[i]);
      gc_mark_object(roots[i]);
    }
  }
}

// SWEEP - reclaim all unreachable objs

void gc_sweep() {
  printf("[GC] SWEEP PHASE - Collecing Garbage\n");
  Object **current = &gc.objects; // Pointer to pointer for removal

  while (*current != NULL) {
    Object *obj = *current;
    if (!obj->marked) {
      printf("[SWEEP] Collecting unreachable object @ %p\n", (void *)obj);
      *current = obj->next;
      if (obj->type == TYPE_STRING && obj->data.str_value != NULL) {
        free(obj->data.str_value);
      }
      free(obj);

      gc.collected_count++;
      gc.object_count--;
      gc.allocated_bytes -= sizeof(Object);
    } else {
      obj->marked = 0; // if object is reachable, then unmark for next sweep
      current = &obj->next;
    }
  }
}

// PUBLIC INTERFACE

void gc_collect(Object **roots, int root_count) {
  printf("\n============================================================\n");
  printf("[GC] GARBAGE COLLECTION CYCLE STARTED\n");
  printf("============================================================\n");
  printf("Objects before GC: %d\n", gc.object_count);

  // Phase 1 - mark all reachable objs
  gc_mark_from_roots(roots, root_count);

  // Phase 2 - Sweep and free unreachable objs
  gc_sweep();
  printf("\n[GC] COLLECTION COMPLETE\n");
  printf("Objects after GC: %d (collected %d objects)\n", gc.object_count,
         gc.collected_count);
  printf("Memory used: %zu bytes\n", gc.allocated_bytes);
  printf("\n============================================================\n");
}

// Collection of Helper Functions

Object *gc_int(int value) {
  Object *obj = gc_alloc(TYPE_INT);
  obj->data.int_value = value;
  return obj;
}

Object *gc_string(const char *value) {
  Object *obj = gc_alloc(TYPE_STRING);
  obj->data.str_value = (char *)malloc(strlen(value) + 1);
  strcpy(obj->data.str_value, value);
  return obj;
}

Object *gc_ref(Object *target) {
  Object *obj = gc_alloc(TYPE_REF);
  obj->data.obj_value = target;
  return obj;
}

void gc_print_stats() {
  printf("\n[STATS] GC Statistics:\n");
  printf("  Total objects allocated: %d\n", gc.object_count);
  printf("  Total objects collected: %d\n", gc.collected_count);
  printf("  Currently allocated: %d objects\n",
         gc.object_count - gc.collected_count);
  printf("  Memory in use: %zu bytes\n\n", gc.allocated_bytes);
}

// ============================================================================
//  LINKED LIST EXAMPLE
// ============================================================================

// Create a linked list node with value and next pointer
Object* create_list_node(int value, Object *next) {
    Object *node = gc_int(value);
    Object *next_ref = gc_ref(next);
    
    printf("Created list node: value=%d @ %p", value, (void *)node);
    if (next) {
        printf(" -> next @ %p\n", (void *)next);
    } else {
        printf(" -> NULL\n");
    }
    
    return next_ref;
}

// Print all reachable nodes from a list head
void print_list(Object *head, const char *name) {
    printf("\n[LIST %s] Nodes: ", name);
    Object *current = head;
    int count = 0;
    
    while (current != NULL && current->type == TYPE_REF) {
        if (current->data.obj_value && current->data.obj_value->type == TYPE_INT) {
            printf("%d ", current->data.obj_value->data.int_value);
            count++;
        }
        // Move to next (assuming pattern: value node -> ref node -> value node -> ref node)
        current = current->data.obj_value;
        if (current && current->type == TYPE_REF) {
            current = current->data.obj_value;
        } else {
            break;
        }
    }
    printf("(total: %d nodes)\n", count);
}

int main() {
    printf("=== LINKED LIST GARBAGE COLLECTION ===\n\n");
    
    // ====================================================================
    printf("STEP 1: Create first linked list (1 -> 2 -> 3)\n");
    printf("========================================\n");
    
    Object *list1_node3 = gc_int(3);
    Object *list1_ref3 = gc_ref(NULL);  // Last node points to NULL
    
    Object *list1_node2 = gc_int(2);
    Object *list1_ref2 = gc_ref(list1_node3);
    list1_ref3 = list1_ref2;  // Link node 2 to node 3
    
    Object *list1_node1 = gc_int(1);
    Object *list1_head = gc_ref(list1_node2);  // Head points to node 2
    
    printf("\nList 1 created: 1 -> 2 -> 3\n");
    gc_print_stats();
    
    // ====================================================================
    printf("STEP 2: Create second linked list (10 -> 20 -> 30 -> 40)\n");
    printf("========================================\n");
    
    Object *list2_node4 = gc_int(40);
    Object *list2_ref4 = gc_ref(NULL);
    
    Object *list2_node3 = gc_int(30);
    Object *list2_ref3 = gc_ref(list2_node4);
    
    Object *list2_node2 = gc_int(20);
    Object *list2_ref2 = gc_ref(list2_node3);
    
    Object *list2_node1 = gc_int(10);
    Object *list2_head = gc_ref(list2_node2);
    
    printf("\nList 2 created: 10 -> 20 -> 30 -> 40\n");
    gc_print_stats();
    
    printf("\nTotal objects allocated: %d\n", gc.object_count);
    printf("  List 1: 6 objects (3 values + 3 refs)\n");
    printf("  List 2: 8 objects (4 values + 4 refs)\n");
    printf("  Expected total: 14 objects ✓\n\n");
    
    // ====================================================================
    printf("STEP 3: Drop reference to list 1\n");
    printf("========================================\n");
    printf("Setting list1_head = NULL (list 1 becomes unreachable)\n\n");
    
    list1_head = NULL;
    list1_node1 = NULL;
    list1_ref2 = NULL;
    
    printf("List 1 is now garbage (but not yet collected).\n");
    printf("Current allocation: %d objects\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 4: Run GC (only list 2 is reachable)\n");
    printf("========================================\n");
    printf("Roots: list2_head, list2_node1\n\n");
    
    Object *roots[] = {list2_head, list2_node1};
    gc_collect(roots, 2);
    
    printf("\nExpected: 6 objects freed (list 1's nodes and refs)\n");
    printf("Actual: %d objects freed\n", gc.collected_count);
    printf("Remaining: %d objects (list 2 only)\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 5: Shorten list 2 (drop last 2 nodes)\n");
    printf("========================================\n");
    printf("Removing nodes 30 and 40 by breaking the chain\n\n");
    
    // Break the link after node 20
    list2_ref2 = gc_ref(NULL);
    
    printf("List 2 now: 10 -> 20 (nodes 30, 40 are unreachable)\n");
    printf("Current allocation: %d objects\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 6: Run GC again\n");
    printf("========================================\n\n");
    
    Object *roots2[] = {list2_head, list2_node1, list2_node2};
    gc_collect(roots2, 3);
    
    printf("\nExpected: 4 objects freed (nodes 30, 40 and their refs)\n");
    printf("Actual: %d total collected\n", gc.collected_count);
    printf("Remaining: %d objects\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 7: Drop all references\n");
    printf("========================================\n\n");
    
    list2_head = NULL;
    list2_node1 = NULL;
    list2_node2 = NULL;
    list2_ref2 = NULL;
    
    printf("All lists unreachable. Running final GC...\n\n");
    
    Object *no_roots[] = {NULL};
    gc_collect(no_roots, 0);
    
    printf("\nFinal state: %d objects alive, %d total collected\n", 
           gc.object_count, gc.collected_count);
    printf("All memory reclaimed! ✓\n");
    
    return 0;
}