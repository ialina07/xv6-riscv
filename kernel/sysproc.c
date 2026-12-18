#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64 sys_pgtdump(void) {
  struct proc *p = myproc();
  
  printk("PAGETABLE %p\n", (void*)p->pagetable);
  
  vmprint_recursive(p->pagetable, 2);
  
  return 0;
}

// callback для map_buffer_to_pages: снять флаги mask у одной страницы
static int
clearflags_page(pte_t *pte, void *arg)
{
  uint64 mask = *(uint64 *)arg;
  *pte &= ~mask;
  return 0; // продолжаем обход
}

// Clear the A and/or D flags of the pages that hold the given buffer.
uint64
sys_clearflags(void)
{
  uint64 addr, len, mask;
  int r;

  argaddr(0, &addr);
  argaddr(1, &len);
  argaddr(2, &mask);

  // only PTE_A and/or PTE_D are allowed; an empty mask is invalid
  if (mask == 0 || (mask & ~(uint64)(PTE_A | PTE_D)) != 0)
    return -1;

  r = map_buffer_to_pages(addr, len, clearflags_page, &mask);
  if (r < 0)
    return -1;

  // the cleared A/D bits must not survive in the TLB
  sfence_vma();
  return 0;
}

// STUB FOR PARTICIPANT 3 (replace with the checkflags implementation)
uint64
sys_checkflags(void)
{
  return 0;
}
