// Measurements for the waitpid analysis.  Run with CPUS=1.
//
//   waitbench order   exit order against reap order, wait() and waitpid()
//   waitbench spin    a CPU-bound child while its parent blocks or spins

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define NCHILD 3
#define WORKTICKS 20

struct report {
  int id;
  int tick;
};

static int
xfork(void)
{
  int pid = fork();

  if (pid < 0) {
    fprintf(2, "waitbench: fork failed\n");
    exit(1);
  }
  return pid;
}

static void
xpipe(int *fds)
{
  if (pipe(fds) < 0) {
    fprintf(2, "waitbench: pipe failed\n");
    exit(1);
  }
}

static void
order(int run, int specific)
{
  static int delay[NCHILD] = {30, 10, 20};
  int pid[NCHILD], exited[NCHILD], reaped[NCHILD], seq[NCHILD];
  int fds[2], i, j, got, t0;
  struct report r;

  xpipe(fds);
  t0 = uptime();
  for (i = 0; i < NCHILD; i++) {
    pid[i] = xfork();
    if (pid[i] == 0) {
      pause(delay[i]);
      r.id = i;
      r.tick = uptime() - t0;
      write(fds[1], &r, sizeof(r));
      exit(0);
    }
  }
  close(fds[1]);

  for (i = 0; i < NCHILD; i++) {
    got = specific ? waitpid(pid[i], 0) : wait(0);
    for (j = 0; j < NCHILD && pid[j] != got; j++)
      ;
    if (j == NCHILD) {
      fprintf(2, "waitbench: unexpected pid %d\n", got);
      exit(1);
    }
    reaped[j] = uptime() - t0;
    seq[i] = j;
  }
  for (i = 0; i < NCHILD; i++) {
    if (read(fds[0], &r, sizeof(r)) != sizeof(r)) {
      fprintf(2, "waitbench: short read\n");
      exit(1);
    }
    exited[r.id] = r.tick;
  }
  close(fds[0]);

  for (i = 0; i < NCHILD; i++) {
    j = seq[i];
    printf("ORDER run=%d call=%s reap=%d child=%c exit_tick=%d reap_tick=%d "
           "zombie_ticks=%d\n",
           run, specific ? "waitpid" : "wait", i + 1, 'A' + j, exited[j],
           reaped[j], reaped[j] - exited[j]);
  }
}

static void
work(int n)
{
  volatile int x = 0;

  for (int i = 0; i < n; i++)
    for (int j = 0; j < 10000; j++)
      x += j;
}

// How many units of work fit in WORKTICKS ticks on an idle CPU.  Work in
// large batches, so that the cost of calling uptime() is negligible.
static int
calibrate(void)
{
  int n = 0, t = uptime();

  while (uptime() == t)
    ;
  t = uptime();
  while (uptime() - t < WORKTICKS) {
    work(500);
    n += 500;
  }
  return n;
}

// Return the ticks a child needs for n units of work.  xv6 has no
// non-blocking wait, so the spinning parent polls uptime() for long
// enough to be sure to outlast the child, and only then reaps it.
static int
timechild(int n, int spin, int *polls)
{
  int fds[2], pid, t0, ticks;

  xpipe(fds);
  t0 = uptime();
  pid = xfork();
  if (pid == 0) {
    work(n);
    ticks = uptime() - t0;
    write(fds[1], &ticks, sizeof(ticks));
    exit(0);
  }
  *polls = 0;
  if (spin) {
    while (uptime() - t0 < 3 * WORKTICKS)
      (*polls)++;
  }
  if (waitpid(pid, 0) != pid ||
      read(fds[0], &ticks, sizeof(ticks)) != sizeof(ticks)) {
    fprintf(2, "waitbench: lost the child\n");
    exit(1);
  }
  close(fds[0]);
  close(fds[1]);
  return ticks;
}

int
main(int argc, char *argv[])
{
  int i, n, polls, ticks;

  if (argc == 2 && strcmp(argv[1], "order") == 0) {
    for (i = 1; i <= 3; i++) {
      order(i, 0);
      order(i, 1);
    }
  } else if (argc == 2 && strcmp(argv[1], "spin") == 0) {
    n = calibrate();
    printf("SPIN work units=%d (about %d ticks alone)\n", n, WORKTICKS);
    for (i = 1; i <= 5; i++) {
      ticks = timechild(n, 0, &polls);
      printf("SPIN run=%d parent=blocks child_ticks=%d polls=%d\n", i, ticks,
             polls);
      ticks = timechild(n, 1, &polls);
      printf("SPIN run=%d parent=spins child_ticks=%d polls=%d\n", i, ticks,
             polls);
    }
  } else {
    fprintf(2, "Usage: waitbench order|spin\n");
    exit(1);
  }
  printf("WAITBENCH DONE\n");
  exit(0);
}
