#include "kernel/types.h"
#include "user/user.h"

#define PGSIZE 4096

// A and D bits in the RISC-V PTE
#define TEST_PTE_A (1L << 6)
#define TEST_PTE_D (1L << 7)

#define TEST_MASK (TEST_PTE_A | TEST_PTE_D)

// global variable
int global_var = 42;


void
check_page_flags(char *name, void *addr, uint64 len)
{
  int a = checkflags((uint64)addr, len, TEST_PTE_A);
  int d = checkflags((uint64)addr, len, TEST_PTE_D);

  printf("%s: A=%d, D=%d\n", name, a, d);
}

int
main(int argc, char *argv[])
{
    int stack_var = 10;
    int stack_array[100];
    stack_array[0] = 123;
    int heap_size = 3 * PGSIZE;
    char *heap_array;

    printf("\n========== INITIAL PAGE TABLE ==========\n");
    pgtdump();

    // allocate memory on the heap
    heap_array = malloc(heap_size);

    if (heap_array == 0) {
        printf("malloc failed\n");
        exit(1);
    }
    memset(heap_array, 0, heap_size);

    printf("\n========== AFTER MALLOC ==========\n");
    pgtdump();

    // clear the A and D bits of the objects being examined
    clearflags((uint64)&global_var, sizeof(global_var), TEST_MASK);
    clearflags((uint64)&stack_var, sizeof(stack_var), TEST_MASK);
    clearflags((uint64)stack_array, sizeof(stack_array), TEST_MASK);
    clearflags((uint64)heap_array, heap_size, TEST_MASK);

    printf("\n========== CHECK AFTER CLEARFLAGS ==========\n");

    check_page_flags("Global", &global_var, sizeof(global_var));
    check_page_flags("Stack", &stack_var, sizeof(stack_var));
    check_page_flags("Heap[100]", &heap_array[100], 1);
    check_page_flags("Heap[5000]", &heap_array[5000], 1);
    check_page_flags("Heap[9000]", &heap_array[9000], 1);
    
    printf("\n========== AFTER CLEARFLAGS ==========\n");
    pgtdump();

    // read data
    printf("\n========== READING DATA ==========\n");

    printf("Global: %d\n", global_var);
    printf("Stack: %d\n", stack_var);
    printf("Stack array: %d\n", stack_array[0]);

    printf("Heap[100]: %d\n", heap_array[100]);
    printf("Heap[5000]: %d\n", heap_array[5000]);
    printf("Heap[9000]: %d\n", heap_array[9000]);

    printf("\n========== CHECK AFTER READ ==========\n");

    check_page_flags("Global", &global_var, sizeof(global_var));
    check_page_flags("Heap[100]", &heap_array[100], 1);
    check_page_flags("Heap[5000]", &heap_array[5000], 1);
    check_page_flags("Heap[9000]", &heap_array[9000], 1);

    printf("\n========== AFTER READ ==========\n");
    pgtdump();

    // clear the flags again
    clearflags((uint64)&global_var, sizeof(global_var), TEST_MASK);
    clearflags((uint64)&stack_var, sizeof(stack_var), TEST_MASK);
    clearflags((uint64)stack_array, sizeof(stack_array), TEST_MASK);
    clearflags((uint64)heap_array, heap_size, TEST_MASK);

    global_var = 100;
    stack_var = 200;
    stack_array[0] = 300;

    heap_array[100] = 'A';
    heap_array[5000] = 'B';
    heap_array[9000] = 'C';


    printf("\n========== CHECK AFTER WRITE ==========\n");

    check_page_flags("Global", &global_var, sizeof(global_var));
    check_page_flags("Heap[100]", &heap_array[100], 1);
    check_page_flags("Heap[5000]", &heap_array[5000], 1);
    check_page_flags("Heap[9000]", &heap_array[9000], 1);

    printf("\n========== AFTER WRITE ==========\n");
    pgtdump();

    // free the allocated memory
    free(heap_array);

    
    printf("\n========== CHECK AFTER FREE ==========\n");

    check_page_flags("Heap[100]", &heap_array[100], 1);
    check_page_flags("Heap[5000]", &heap_array[5000], 1);
    check_page_flags("Heap[9000]", &heap_array[9000], 1);

    pgtdump();

    printf("\n========== AFTER FREE ==========\n");
    pgtdump();

    exit(0);
}
