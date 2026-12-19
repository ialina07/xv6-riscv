#include "kernel/types.h"
#include "user/user.h"

int global_var = 42;

int main() {
    int stack_var = 100;
    
    printf("Initial page table\n");
    pgtdump();
    
    char *heap = malloc(4096 * 3); 
    if (heap == 0) {
        printf("malloc failed\n");
        exit(1);
    }
    
    printf("\nAfter malloc (3 pages)\n");
    pgtdump();
    
    char c = heap[100];
    printf("\nRead from heap: %d\n", c);

    stack_var = stack_var + global_var;
    printf("Stack + Global = %d\n", stack_var);
    
    printf("\nAfter read (A flag should appear)\n");
    pgtdump();
    
    heap[5000] = 'X';
    printf("\nWrote to heap: %c\n", heap[5000]);
    
    printf("\nAfter write (A and D flags should appear)\n");
    pgtdump();
    
    free(heap);
    
    printf("\nAfter free\n");
    pgtdump();
    
    exit(0);
}