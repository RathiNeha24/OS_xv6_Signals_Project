//
// File descriptors
//

#include "types.h"
#include "defs.h"
#include "param.h"
#include "fs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "file.h"
#include "mmu.h"

struct devsw devsw[NDEV];

// one slab = one page from kalloc
// page layout: [slab header][file][file][file]....
struct slab {
  struct slab *next;
  struct slab *prev;
  int freecount;      // how many files are free in this page
};

#define MAXFILES ((PGSIZE - sizeof(struct slab)) / sizeof(struct file))

struct {
  struct spinlock lock;
  struct slab *first;   // first slab in the list
} ftable;

void
fileinit(void)
{
  initlock(&ftable.lock, "ftable");
  ftable.first = 0;     // no slab yet, first one comes on first filealloc
}

// gives pointer to the i th file inside a slab
static struct file*
getfile(struct slab *s, int i)
{
  struct file *base = (struct file*)((char*)s + sizeof(struct slab));
  return &base[i];
}

// makes a new slab and puts it at the front
// lock should already be held
static struct slab*
makeslab(void)
{
  struct slab *s = (struct slab*)kalloc();
  if(s == 0)
    return 0;
  memset(s, 0, PGSIZE);          // very important, ref of every file becomes 0
  s->freecount = MAXFILES;
  s->next = ftable.first;
  s->prev = 0;
  if(ftable.first != 0)
    ftable.first->prev = s;
  ftable.first = s;
  return s;
}

// Allocate a file structure.
struct file*
filealloc(void)
{
  struct slab *s;
  struct file *f;
  int i;

  acquire(&ftable.lock);

  // look for a slab which has some free space
  for(s = ftable.first; s != 0; s = s->next){
    if(s->freecount == 0)
      continue;               // this one is full, go next
    for(i = 0; i < MAXFILES; i++){
      f = getfile(s, i);
      if(f->ref == 0){
        f->ref = 1;
        s->freecount--;
        release(&ftable.lock);
        return f;
      }
    }
  }

  // no space anywhere, so make a new slab
  s = makeslab();
  if(s == 0){
    release(&ftable.lock);
    return 0;                 // out of memory
  }
  f = getfile(s, 0);
  f->ref = 1;
  s->freecount--;
  release(&ftable.lock);
  return f;
}

// Increment ref count for file f.
struct file*
filedup(struct file *f)
{
  acquire(&ftable.lock);
  if(f->ref < 1)
    panic("filedup");
  f->ref++;
  release(&ftable.lock);
  return f;
}

// Close file f.  (Decrement ref count, close when reaches 0.)
void
fileclose(struct file *f)
{
  struct file ff;
  struct slab *s;

  acquire(&ftable.lock);
  if(f->ref < 1)
    panic("fileclose");
  if(--f->ref > 0){
    release(&ftable.lock);
    return;
  }
  ff = *f;                    // copy it, we still need type/pipe/ip below
  f->ref = 0;
  f->type = FD_NONE;

  // page start address = slab header, so we can find our slab
  s = (struct slab*)PGROUNDDOWN((uint)f);
  s->freecount++;

  // if whole page is empty, give it back (but keep atleast one slab)
  if(s->freecount == MAXFILES && (s->prev != 0 || s->next != 0)){
    if(s->prev != 0)
      s->prev->next = s->next;
    else
      ftable.first = s->next;
    if(s->next != 0)
      s->next->prev = s->prev;
    kfree((char*)s);
  }
  release(&ftable.lock);

  if(ff.type == FD_PIPE)
    pipeclose(ff.pipe, ff.writable);
  else if(ff.type == FD_INODE){
    begin_op();
    iput(ff.ip);
    end_op();
  }
}

// Get metadata about file f.
int
filestat(struct file *f, struct stat *st)
{
  if(f->type == FD_INODE){
    ilock(f->ip);
    stati(f->ip, st);
    iunlock(f->ip);
    return 0;
  }
  return -1;
}

// Read from file f.
int
fileread(struct file *f, char *addr, int n)
{
  int r;

  if(f->readable == 0)
    return -1;
  if(f->type == FD_PIPE)
    return piperead(f->pipe, addr, n);
  if(f->type == FD_INODE){
    ilock(f->ip);
    if((r = readi(f->ip, addr, f->off, n)) > 0)
      f->off += r;
    iunlock(f->ip);
    return r;
  }
  panic("fileread");
}

//PAGEBREAK!
// Write to file f.
int
filewrite(struct file *f, char *addr, int n)
{
  int r;

  if(f->writable == 0)
    return -1;
  if(f->type == FD_PIPE)
    return pipewrite(f->pipe, addr, n);
  if(f->type == FD_INODE){
    // write a few blocks at a time to avoid exceeding
    // the maximum log transaction size, including
    // i-node, indirect block, allocation blocks,
    // and 2 blocks of slop for non-aligned writes.
    // this really belongs lower down, since writei()
    // might be writing a device like the console.
    int max = ((MAXOPBLOCKS-1-1-2) / 2) * 512;
    int i = 0;
    while(i < n){
      int n1 = n - i;
      if(n1 > max)
        n1 = max;

      begin_op();
      ilock(f->ip);
      if ((r = writei(f->ip, addr + i, f->off, n1)) > 0)
        f->off += r;
      iunlock(f->ip);
      end_op();

      if(r < 0)
        break;
      if(r != n1)
        panic("short filewrite");
      i += r;
    }
    return i == n ? n : -1;
  }
  panic("filewrite");
}

