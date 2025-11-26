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
//  WEB SERVER EXAMPLE
// ============================================================================

typedef struct {
    Object *request_id;      // Unique request ID
    Object *url;             // Request URL
    Object *body;            // Request body
    Object *response_body;   // Response data
} WebRequest;

WebRequest* process_request(int request_num)
{
    printf("================================\n");
    printf("Processing request #%d...\n", request_num);
    printf("================================\n");

    Object* request_id = gc_alloc(TYPE_INT);
    request_id->data.int_value = request_num;

    Object *url = gc_alloc(TYPE_STRING);
    url->data.str_value = (char*)malloc(50);
    sprintf(url->data.str_value, "/api/user/%d", request_num);

    Object* request_body = gc_alloc(TYPE_STRING);
    request_body->data.str_value = (char*)malloc(100);
    strcpy(request_body->data.str_value, "{\"name\": \"user\"}");

    printf("  - Processing with URL: %s\n", url->data.str_value);
    printf("  - Processing with body: %s\n\n", request_body->data.str_value);

    Object* response = gc_alloc(TYPE_STRING);
    response->data.str_value = (char*)malloc(100);
    sprintf(response->data.str_value, "Response for request #%d", request_num);
    
    printf("  - Created response object @ %p\n\n", (void *)response);

    WebRequest* req = (WebRequest*)malloc(sizeof(WebRequest));
    req->request_id = request_id;
    req->url = url;
    req->body = request_body;
    req->response_body = response;
    
    return req;

}

void archive_request(WebRequest *req) {
    printf("Archiving request...\n");
    // In real systems, we might save to database and release memory
    // For now, we're just keeping it in memory
    // But we remove it from the "active requests" list
}

int main() {
    printf("=== WEB SERVER REQUEST HANDLING ===\n\n");
    
    printf("STEP 1: Simulate 3 concurrent HTTP requests\n");
    printf("========================================\n\n");
    
    // Handle request 1
    WebRequest *req1 = process_request(1);
    gc_print_stats();
    
    // Handle request 2
    WebRequest *req2 = process_request(2);
    gc_print_stats();
    
    // Handle request 3
    WebRequest *req3 = process_request(3);
    gc_print_stats();
    
    printf("All 3 requests processed. Now we have 3 active requests.\n");
    printf("Each request created 4 objects (id, url, body, response).\n");
    printf("Total: 3 requests × 4 objects = 12 objects\n");
    printf("Current allocation: %d objects ✓\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 2: Request 1 is done, send response and close connection\n");
    printf("========================================\n");
    printf("User received response, moving on. Archiving request 1...\n\n");
    
    archive_request(req1);
    req1 = NULL;  // We lose the reference to req1
    
    printf("Now req1 is unreachable! But GC hasn't run yet.\n");
    printf("Current allocation: %d objects (still allocated)\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 3: Request 2 is done too\n");
    printf("========================================\n");
    printf("Request 2 archived...\n\n");
    
    archive_request(req2);
    req2 = NULL;  // We lose the reference to req2
    
    printf("Now req1 and req2 are unreachable!\n");
    printf("Current allocation: %d objects (still allocated)\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 4: GC runs (cleaning up unreachable requests)\n");
    printf("========================================\n");
    printf("Only req3 is still active (the only root).\n");
    printf("req1 and req2 objects should be garbage collected.\n\n");
    
    Object *active_roots[] = {req3->request_id, req3->url, req3->body, req3->response_body};
    gc_collect(active_roots, 4);
    
    printf("Expected: 8 objects freed (req1's 4 objects + req2's 4 objects)\n");
    printf("Actual: %d objects freed\n", gc.collected_count);
    printf("Remaining: %d objects (just req3)\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 5: Request 3 is also done\n");
    printf("========================================\n");
    printf("Archiving request 3...\n\n");
    
    archive_request(req3);
    req3 = NULL;  // We lose the reference to req3
    
    printf("Now ALL requests are unreachable!\n");
    printf("Current allocation: %d objects\n\n", gc.object_count);
    
    // ====================================================================
    printf("STEP 6: Final GC run (no active requests)\n");
    printf("========================================\n");
    printf("No active roots. Everything should be collected.\n\n");
    
    Object *no_roots[] = {NULL};
    gc_collect(no_roots, 0);
    
    printf("Final state: %d objects alive, %d objects collected\n", 
           gc.object_count, gc.collected_count);
    
    return 0;
}