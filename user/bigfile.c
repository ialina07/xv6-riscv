#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"
#include "kernel/fcntl.h"

static uint64 rng_state;

static void rng_seed(uint64 s) {
  rng_state = s;
}

static uint64 rng_next(void) {
  rng_state = rng_state * 6364136223846793005ULL + 1442695040888963407ULL;
  return rng_state;
}

static void fill_buf(char *buf, int n) {
  int i = 0;
  while (i < n) {
    uint64 v = rng_next();
    for (int k = 0; k < 8 && i < n; k++, i++) {
      buf[i] = (char)((v >> (56 - 8 * k)) & 0xff);
    }
  }
}

#define CHUNK BSIZE  

static int do_create(char *path, uint size, uint64 seed) {
  int fd;
  char buf[CHUNK];
  uint off = 0;

  unlink(path);
  fd = open(path, O_CREATE | O_RDWR);
  if (fd < 0) {
    printf("bigfile: cannot create %s\n", path);
    return 1;
  }
  rng_seed(seed);
  while (off < size) {
    uint n = size - off;
    if (n > CHUNK) n = CHUNK;
    fill_buf(buf, n);
    int w = write(fd, buf, n);
    if (w != (int)n) {
      printf("bigfile: write error at offset %d (wrote %d of %d)\n", off, w, n);
      close(fd);
      return 1;
    }
    off += n;
  }
  close(fd);
  printf("bigfile: created %s (%d bytes)\n", path, size);
  return 0;
}

static int do_verify(char *path, uint size, uint64 seed) {
  int fd;
  char buf[CHUNK];
  char expect[CHUNK];
  uint off = 0;
  struct stat st;

  fd = open(path, O_RDONLY);
  if (fd < 0) {
    printf("bigfile: cannot open %s\n", path);
    return 1;
  }
  if (fstat(fd, &st) < 0) {
    printf("bigfile: fstat failed\n");
    close(fd);
    return 1;
  }
  if ((uint)st.size != size) {
    printf("bigfile: size mismatch: file=%d expected=%d\n", (int)st.size, size);
    close(fd);
    return 1;
  }
  rng_seed(seed);
  while (off < size) {
    uint n = size - off;
    if (n > CHUNK) n = CHUNK;
    int r = read(fd, buf, n);
    if (r != (int)n) {
      printf("bigfile: read error at offset %d (read %d of %d)\n", off, r, n);
      close(fd);
      return 1;
    }
    fill_buf(expect, n);
    for (uint i = 0; i < n; i++) {
      if (buf[i] != expect[i]) {
        printf("bigfile: content mismatch at offset %d: got %d expected %d\n",
               off + i, (uchar)buf[i], (uchar)expect[i]);
        close(fd);
        return 1;
      }
    }
    off += n;
  }
  close(fd);
  printf("bigfile: %s verified OK (%d bytes)\n", path, size);
  return 0;
}

static int do_corrupt(char *path, uint off, int val) {
  int fd = open(path, O_RDWR);
  char c = (char)val;
  char buf[BSIZE];
  uint current_off = 0;

  if (fd < 0) {
    printf("bigfile: cannot open %s\n", path);
    return 1;
  }
  
  while (current_off + BSIZE <= off) {
    if (read(fd, buf, BSIZE) != BSIZE) {
      printf("bigfile: seek read failed at %d\n", current_off);
      close(fd);
      return 1;
    }
    current_off += BSIZE;
  }
  while (current_off < off) {
    if (read(fd, buf, 1) != 1) {
      printf("bigfile: seek read failed at %d\n", current_off);
      close(fd);
      return 1;
    }
    current_off++;
  }

  if (write(fd, &c, 1) != 1) {
    printf("bigfile: corrupt write failed\n");
    close(fd);
    return 1;
  }
  close(fd);
  printf("bigfile: corrupted %s at offset %d to %d\n", path, off, val);
  return 0;
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    printf("usage: bigfile create|verify|corrupt ...\n");
    exit(1);
  }
  if (strcmp(argv[1], "create") == 0) {
    if (argc < 5) { printf("usage: bigfile create <path> <size> <seed>\n"); exit(1); }
    exit(do_create(argv[2], atoi(argv[3]), (uint64)atoi(argv[4])));
  }
  if (strcmp(argv[1], "verify") == 0) {
    if (argc < 5) { printf("usage: bigfile verify <path> <size> <seed>\n"); exit(1); }
    exit(do_verify(argv[2], atoi(argv[3]), (uint64)atoi(argv[4])));
  }
  if (strcmp(argv[1], "corrupt") == 0) {
    if (argc < 5) { printf("usage: bigfile corrupt <path> <offset> <value>\n"); exit(1); }
    exit(do_corrupt(argv[2], atoi(argv[3]), atoi(argv[4])));
  }
  printf("bigfile: unknown mode %s\n", argv[1]);
  exit(1);
}