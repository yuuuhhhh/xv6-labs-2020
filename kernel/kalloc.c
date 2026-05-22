// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem[NCPU];

void
kinit()
{
  for(int i = 0;i < NCPU; i++){
    initlock(&kmem[i].lock, "kmem");
  }
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by v,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  push_off();  // 关中断
  int id = cpuid();

  acquire(&kmem[id].lock);
  r->next = kmem[id].freelist;
  kmem[id].freelist = r;
  release(&kmem[id].lock);

  pop_off();  //开中断
}

#define STEAL_N 1024

static struct run*
steal_pages(int id)
{
  struct run *r;
  struct run *tail;
  struct run *rest;

  for(int i = 0; i < NCPU; i++){
    if(i == id)
      continue;

    acquire(&kmem[i].lock);

    if(kmem[i].freelist == 0){
      release(&kmem[i].lock);
      continue;
    }

    // 从第 i 个 CPU 的 freelist 中取出最多 STEAL_N 个页
    r = kmem[i].freelist;
    tail = r;

    int n = 1;
    while(n < STEAL_N && tail->next != 0){
      tail = tail->next;
      n++;
    }

    kmem[i].freelist = tail->next;
    tail->next = 0;

    release(&kmem[i].lock);

    // r 作为本次 kalloc 的返回页
    // r 后面的页放入当前 CPU 的 freelist
    rest = r->next;
    r->next = 0;

    if(rest != 0){
      acquire(&kmem[id].lock);
      tail->next = kmem[id].freelist;
      kmem[id].freelist = rest;
      release(&kmem[id].lock);
    }

    return r;
  }

  return 0;
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  push_off();// 关中断
  int id = cpuid();

  acquire(&kmem[id].lock);
  r = kmem[id].freelist;
  if(r)
    kmem[id].freelist = r->next;
  release(&kmem[id].lock);

  if(r == 0)
    r = steal_pages(id);

  pop_off();

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}
