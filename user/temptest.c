#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "user/user.h"

#define NPG 3
#define TRAMPOLINE_ADDR (MAXVA - PGSIZE)
#define TRAPFRAME_ADDR  (MAXVA - 2 * PGSIZE)

#define CLR(p, l, m) clearflags((uint64)(p), (uint64)(l), (uint64)(m))
#define CHK(p, l, m) checkflags((uint64)(p), (uint64)(l), (uint64)(m))

static int fails = 0;
static volatile char sink;
static volatile int gvar;

static void
chk(int got, int want, char *what)
{
  if (got == want) {
    printf("  ok   %s -> %d\n", what, got);
  } else {
    printf("  FAIL %s: got %d, want %d\n", what, got, want);
    fails++;
  }
}

int
main(void)
{
  char *heap, *end;
  int svar;

  printf("=== clearflags self-test ===\n");

  heap = malloc(NPG * PGSIZE);
  if (heap == 0) {
    printf("malloc failed\n");
    exit(1);
  }
  memset(heap, 0, NPG * PGSIZE);

  // [1] invalid masks must be rejected
  printf("\n[1] masks\n");
  chk(CLR(heap, 64, 0),            -1, "mask=0");
  chk(CLR(heap, 64, PTE_V),        -1, "mask=PTE_V");
  chk(CLR(heap, 64, PTE_R),        -1, "mask=PTE_R");
  chk(CLR(heap, 64, PTE_W),        -1, "mask=PTE_W");
  chk(CLR(heap, 64, PTE_U),        -1, "mask=PTE_U");
  chk(CLR(heap, 64, PTE_A | PTE_R),-1, "mask=PTE_A|PTE_R");
  chk(CLR(heap, 64, ~0ULL),        -1, "mask=~0");

  // [2] ranges outside the address space must be rejected
  printf("\n[2] range\n");
  end = (char *)PGROUNDUP((uint64)sbrk(0));
  chk(CLR(end, PGSIZE, PTE_A),               -1, "page past sz");
  chk(CLR(end - 8, 2 * PGSIZE, PTE_A),       -1, "tail past sz");
  chk(CLR((uint64)-1, 16, PTE_A),            -1, "addr=(uint64)-1");
  chk(CLR(MAXVA - PGSIZE, 2 * PGSIZE, PTE_A),-1, "len hits MAXVA");
  chk(CLR(heap, 0, PTE_A),                    0, "len=0 (no-op)");

  // [3] mapped but not a user page
  printf("\n[3] no PTE_U\n");
  chk(CLR(TRAMPOLINE_ADDR, PGSIZE, PTE_A), -1, "TRAMPOLINE");
  chk(CLR(TRAPFRAME_ADDR,  PGSIZE, PTE_A), -1, "TRAPFRAME");

  // [4] clear A|D on all pages of the buffer
  printf("\n[4] clearflags(heap, 3*PGSIZE, PTE_A|PTE_D)\n");
  memset(heap, 0, NPG * PGSIZE);
  printf("  BEFORE: heap pages should have A and D  (RW_UAD_)\n");
  pgtdump();

  chk(CLR(heap, NPG * PGSIZE, PTE_A | PTE_D), 0, "clearflags whole buffer");
  printf("  AFTER: A and D on those pages -> '_'  (RW_U___)\n");
  pgtdump();

  // [5] read -> A is set, D stays clear
  printf("\n[5] read heap[PGSIZE+10]\n");
  sink = heap[PGSIZE + 10];
  printf("  EXPECT: A on the middle page, no D\n");
  pgtdump();

  // [6] write -> A and D
  printf("\n[6] write heap[2*PGSIZE+5]\n");
  heap[2 * PGSIZE + 5] = 'x';
  printf("  EXPECT: A and D on the third page\n");
  pgtdump();

  // [7] unaligned buffer crossing a page boundary
  printf("\n[7] clearflags(heap+PGSIZE-8, 16, PTE_A|PTE_D)\n");
  memset(heap, 0, NPG * PGSIZE);
  chk(CLR(heap + PGSIZE - 8, 16, PTE_A | PTE_D), 0, "crosses page boundary");
  printf("  EXPECT: pages 0 and 1 clean, page 2 still A|D\n");
  pgtdump();

  // [8] end offset within its page is smaller than the start offset
  printf("\n[8] clearflags(heap+4000, 200, PTE_A|PTE_D)\n");
  memset(heap, 0, NPG * PGSIZE);
  chk(CLR(heap + 4000, 200, PTE_A | PTE_D), 0, "offset_end < offset_start");
  printf("  EXPECT: pages 0 and 1 clean, page 2 still A|D\n");
  pgtdump();

  // [9] buffer fits inside a single page
  printf("\n[9] clearflags(heap+100, 50, PTE_A|PTE_D)\n");
  memset(heap, 0, NPG * PGSIZE);
  chk(CLR(heap + 100, 50, PTE_A | PTE_D), 0, "inside a single page");
  printf("  EXPECT: only page 0 clean\n");
  pgtdump();

  // [10] stack and global variables
  printf("\n[10] stack and global variable\n");
  svar = 7;
  gvar = 8;
  chk(CLR(&gvar, sizeof(gvar), PTE_A | PTE_D), 0, "global");
  chk(CLR(&svar, sizeof(svar), PTE_A | PTE_D), 0, "stack");

  // [11] free does not return the pages to the kernel
  printf("\n[11] after free(heap): pages STAY in the page table\n");
  printf("     (K&R malloc keeps them in the freelist, never calls sbrk(-n))\n");
  free(heap);
  pgtdump();

  printf("\n=== %s (%d fails) ===\n", fails ? "FAILED" : "ALL OK", fails);
  exit(fails != 0);
}
