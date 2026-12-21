// Tests for the waitpid system call.
//
//   waitpidtest          run all tests, print expected and actual values
//   waitpidtest zombie   slow demo: press Ctrl-P to see the zombie state

#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "user/user.h"

int main(int, char *[]);

static int failures;
static int checks;

static void
check(const char *what, int expected, int actual)
{
  int ok = expected == actual;

  checks++;
  if (!ok)
    failures++;
  printf("  %s: %s (expected %d, actual %d)\n", ok ? "PASS" : "FAIL", what,
         expected, actual);
}

// Check actual >= min, for elapsed times.
static void
checkmin(const char *what, int min, int actual)
{
  int ok = actual >= min;

  checks++;
  if (!ok)
    failures++;
  printf("  %s: %s (expected at least %d, actual %d)\n", ok ? "PASS" : "FAIL",
         what, min, actual);
}

static int
xfork(void)
{
  int pid = fork();

  if (pid < 0) {
    printf("FAIL: fork failed\n");
    exit(1);
  }
  return pid;
}

static void
xpipe(int *fds)
{
  if (pipe(fds) < 0) {
    printf("FAIL: pipe failed\n");
    exit(1);
  }
}

// Fork a child that pauses for some ticks, then exits with status.
static int
child(int ticks, int status)
{
  int pid = xfork();

  if (pid == 0) {
    if (ticks > 0)
      pause(ticks);
    exit(status);
  }
  return pid;
}

static void
running(void)
{
  int st = -99;
  int t0 = uptime();
  int pid = child(10, 7);

  printf("normal 1: child still running, so the parent blocks\n");
  check("returns the child's pid", pid, waitpid(pid, &st));
  check("exit status", 7, st);
  checkmin("ticks spent waiting", 9, uptime() - t0);
}

static void
zombie(void)
{
  int st = -99;
  int pid = child(0, 42);

  printf("normal 2: child is already a zombie\n");
  pause(5);
  check("returns the child's pid", pid, waitpid(pid, &st));
  check("exit status", 42, st);
}

// Children finish in the order B C A, but are reaped in the order A B C.
static void
order(void)
{
  static int delay[3] = {20, 5, 12};
  char finished[4];
  int fds[2], pid[3], i, st;

  printf("normal 3: finish order B C A, reap order A B C\n");
  xpipe(fds);
  for (i = 0; i < 3; i++) {
    pid[i] = xfork();
    if (pid[i] == 0) {
      char name = 'A' + i;
      pause(delay[i]);
      write(fds[1], &name, 1);
      exit(10 + i);
    }
  }
  close(fds[1]);
  // The first call blocks until A exits; by then B and C are zombies.
  for (i = 0; i < 3; i++) {
    st = -99;
    check("returns the requested pid", pid[i], waitpid(pid[i], &st));
    check("exit status", 10 + i, st);
  }
  memset(finished, 0, sizeof(finished));
  for (i = 0; i < 3 && read(fds[0], finished + i, 1) == 1; i++)
    ;
  close(fds[0]);
  printf("  finish order was %s\n", finished);
  check("finish order is BCA", 0, strcmp(finished, "BCA"));
}

static void
nullstatus(void)
{
  int pid = child(0, 5);

  printf("boundary 1: null status pointer\n");
  check("returns the child's pid", pid, waitpid(pid, 0));
}

// Another child's exit wakes the parent, but must not end the wait
// or be consumed by it.
static void
selective(void)
{
  int st = -99;
  int t0 = uptime();
  int slow = child(15, 1);
  int fast = child(3, 2);

  printf("boundary 2: a different child exits first\n");
  check("returns the slow child", slow, waitpid(slow, &st));
  check("slow child's status", 1, st);
  checkmin("ticks spent waiting", 14, uptime() - t0);
  st = -99;
  check("wait() still finds the fast child", fast, wait(&st));
  check("fast child's status", 2, st);
  check("wait() with no children left", -1, wait(0));
}

static void
reverse(void)
{
  enum { N = 20 };
  int pid[N], i, st, bad = 0;

  printf("boundary 3: reap %d children in reverse order\n", N);
  for (i = 0; i < N; i++)
    pid[i] = child(0, i);
  for (i = N - 1; i >= 0; i--) {
    st = -99;
    if (waitpid(pid[i], &st) != pid[i] || st != i)
      bad++;
  }
  check("wrong results", 0, bad);
}

// More children than process slots, so a leaked slot makes fork fail.
// Waiting immediately also races exit() against waitpid().
static void
reuse(void)
{
  enum { N = 4 * NPROC };
  int i, pid, st, bad = 0;

  printf("boundary 4: %d children in turn, with %d process slots\n", N, NPROC);
  for (i = 0; i < N; i++) {
    st = -99;
    pid = child(0, i);
    if (waitpid(pid, &st) != pid || st != i)
      bad++;
  }
  check("wrong results", 0, bad);
}

// Several wrong children wake the parent during one wait.  Then waitpid()
// and wait() share the zombies that are left, and none is lost or repeated.
static void
mixed(void)
{
  enum { N = 5 };
  int quick[N], seen[N], slow, got, i, j, bad = 0;
  int st = -99;
  int t0 = uptime();

  printf("boundary 5: %d other children exit during one wait\n", N);
  slow = child(20, 50);
  for (i = 0; i < N; i++) {
    quick[i] = child(2 + 2 * i, i);
    seen[i] = 0;
  }
  check("returns the slow child", slow, waitpid(slow, &st));
  check("slow child's status", 50, st);
  checkmin("ticks spent waiting", 19, uptime() - t0);

  st = -99;
  check("waitpid() takes the middle zombie", quick[2], waitpid(quick[2], &st));
  check("its status", 2, st);
  seen[2] = 1;
  for (i = 0; i < N - 1; i++) {
    st = -99;
    got = wait(&st);
    for (j = 0; j < N && quick[j] != got; j++)
      ;
    if (j == N || seen[j] || st != j)
      bad++;
    else
      seen[j] = 1;
  }
  check("wrong results from wait() for the rest", 0, bad);
  check("wait() with no children left", -1, wait(0));
}

static void
invalid(void)
{
  int up[2], hold[2], me = getpid();
  int grandchild, middle, pid, st;
  char c;

  printf("invalid 1: pids that are not children\n");
  // Keep one real child alive throughout, so that -1 can't be because
  // the caller has no children at all.
  xpipe(up);
  xpipe(hold);
  middle = xfork();
  if (middle == 0) {
    int r = waitpid(me, 0);
    int g = xfork();
    if (g == 0) {
      close(hold[1]);
      read(hold[0], &c, 1); // returns at EOF
      exit(0);
    }
    write(up[1], &r, sizeof(r));
    write(up[1], &g, sizeof(g));
    close(hold[1]);
    exit(waitpid(g, 0) == g ? 0 : 1);
  }
  if (read(up[0], &st, sizeof(st)) != sizeof(st) ||
      read(up[0], &grandchild, sizeof(grandchild)) != sizeof(grandchild)) {
    printf("FAIL: pipe read failed\n");
    exit(1);
  }
  check("child waits for its parent", -1, st);
  check("pid 0", -1, waitpid(0, 0));
  check("pid -1", -1, waitpid(-1, 0));
  check("pid -5", -1, waitpid(-5, 0));
  check("pid that does not exist", -1, waitpid(0x7fffffff, 0));
  check("own pid", -1, waitpid(me, 0));
  check("init (pid 1)", -1, waitpid(1, 0));
  check("running grandchild", -1, waitpid(grandchild, 0));
  close(hold[1]);
  st = -99;
  check("real child still reapable", middle, waitpid(middle, &st));
  check("real child's status", 0, st);
  close(hold[0]);
  close(up[0]);
  close(up[1]);

  printf("invalid 2: child that was already reaped\n");
  pid = child(0, 3);
  check("first waitpid", pid, waitpid(pid, 0));
  st = -99;
  check("second waitpid", -1, waitpid(pid, &st));
  check("status left unchanged", -99, st);
  pid = child(0, 3);
  check("reaped by wait()", pid, wait(0));
  check("then waitpid", -1, waitpid(pid, 0));

  printf("invalid 3: bad status pointer, then a retry\n");
  pid = child(0, 9);
  check("bad pointer", -1, waitpid(pid, (int *)0xffffffffffffULL));
  st = -99;
  check("retry returns the pid", pid, waitpid(pid, &st));
  check("retry gets the status", 9, st);
}

// A status pointer that can be read but not written, and the order in
// which a bad pid and a bad pointer are noticed.
static void
readonly(void)
{
  int *text = (int *)((uint64)main & ~3ULL); // program code is read-only
  int before = *text;
  int st = -99, pid, t0;

  printf("invalid 4: read-only status pointer\n");
  t0 = uptime();
  pid = child(10, 6);
  check("bad pid and bad pointer", -1, waitpid(0x7fffffff, text));
  check("bad pid is rejected without waiting", 1, uptime() - t0 < 9);
  check("read-only pointer", -1, waitpid(pid, text));
  checkmin("noticed only after the child exits, ticks", 9, uptime() - t0);
  check("program code unchanged", 1, *text == before);
  check("retry returns the pid", pid, waitpid(pid, &st));
  check("retry gets the status", 6, st);
}

// Kill a process that is blocked in waitpid.
static void
killedwaiter(void)
{
  int fds[2], waiter, sleeper, st = -99, t0;

  printf("failure 1: caller is killed while blocked in waitpid\n");
  xpipe(fds);
  waiter = xfork();
  if (waiter == 0) {
    int pid = child(100, 0);
    write(fds[1], &pid, sizeof(pid));
    waitpid(pid, 0);
    exit(0); // not reached if the kill works
  }
  if (read(fds[0], &sleeper, sizeof(sleeper)) != sizeof(sleeper)) {
    printf("FAIL: pipe read failed\n");
    exit(1);
  }
  close(fds[0]);
  close(fds[1]);
  pause(5); // let the waiter block
  t0 = uptime();
  kill(waiter);
  check("killed waiter is reaped", waiter, waitpid(waiter, &st));
  check("killed waiter's status", -1, st);
  check("did not wait for its child", 1, uptime() - t0 < 50);
  kill(sleeper); // now init's child
}

static void
demo(void)
{
  int a = child(0, 1);
  int b = child(300, 2);
  int st = -99;

  printf("child %d has exited, child %d is sleeping\n", a, b);
  printf("DEMO 1: not reaped yet, press Ctrl-P (%d is a zombie)\n", a);
  pause(80);
  printf("waitpid(%d) returned %d", a, waitpid(a, &st));
  printf(", status %d\n", st);
  printf("DEMO 2: reaped, press Ctrl-P (%d is gone)\n", a);
  pause(80);
  printf("DEMO 3: blocked in waitpid(%d), press Ctrl-P (%d is asleep)\n", b,
         getpid());
  printf("waitpid(%d) returned %d", b, waitpid(b, &st));
  printf(", status %d\nDEMO END\n", st);
}

int
main(int argc, char *argv[])
{
  if (argc == 2 && strcmp(argv[1], "zombie") == 0) {
    demo();
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "Usage: waitpidtest [zombie]\n");
    exit(1);
  }

  running();
  zombie();
  order();
  nullstatus();
  selective();
  reverse();
  reuse();
  mixed();
  invalid();
  readonly();
  killedwaiter();

  if (failures) {
    printf("WAITPIDTEST FAILED: %d of %d checks\n", failures, checks);
    exit(1);
  }
  printf("WAITPIDTEST PASSED: %d checks\n", checks);
  exit(0);
}
