#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"
#include "user/user.h"

static void
shebangrun(char *path, char **argv, const char *want)
{
  enum { EXEC_FAILED = 42 };
  int fd[2], pid, status = -1;
  char buf[128];

  if (pipe(fd) < 0 || (pid = fork()) < 0) {
    fprintf(2, "shebang: pipe or fork failed\n");
    exit(1);
  }
  if (pid == 0) {
    close(fd[0]);
    close(1);
    if (dup(fd[1]) != 1)
      exit(1);
    close(fd[1]);
    exit(exec(path, argv) == -1 ? EXEC_FAILED : 1);
  }
  close(fd[1]);
  int child = wait(&status);
  int n = read(fd[0], buf, sizeof(buf));
  close(fd[0]);
  int expected = want ? strlen(want) : 0;
  if (child != pid || status != (want ? 0 : EXEC_FAILED) || n != expected ||
      (want && memcmp(buf, want, expected) != 0)) {
    fprintf(2, "shebang: %s had status %d and output length %d\n", path, status,
            n);
    exit(1);
  }
}

int
main(void)
{
  char longline[MAXPATH + 1];
  memset(longline, ' ', sizeof(longline));
  memmove(longline, "#!/echo", 7);
  longline[MAXPATH] = 0;
  struct {
    char *path;
    char *contents;
  } files[] = {
    {"sb1", "#! \t/echo\t-a b \t\r\nignored\n"},
    {"sb2", "#!/sb1 x\n"},
    {"sb3", "#!/sb2\n"},
    {"sb4", "#!/sb3\n"},
    {"sb5", "#!/sb4\n"},
    {"sbcycle", "#!/sbcycle\n"},
    {"sbmissing", "#!/sbnointerp\n"},
    {"sbbad", "#! \t\n"},
    {"sblong", longline},
    {"sbeof", "#!/echo"},
    {"sbgrep", "#!/grep ^a b$\na b\na c\n"},
    {"sbcmd", "#!/sh\nexport SHEBANG_MAX_DEPTH=5\n/sh sbcmd2\n"},
    {"sbcmd2", "./sb5 tail\n"},
  };
  char *args[] = {"discard", "tail", 0};
  char *empty[] = {0};
  char *full[MAXARG];

  for (int i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    int fd = open(files[i].path, O_CREATE | O_TRUNC | O_WRONLY);
    int len = strlen(files[i].contents);
    if (fd < 0 || write(fd, files[i].contents, len) != len) {
      fprintf(2, "shebang: cannot create %s\n", files[i].path);
      exit(1);
    }
    close(fd);
  }

  shebangrun("sbeof", empty, "sbeof\n");
  shebangrun("sbgrep", empty, "a b\n");
  shebangrun("sb1", args, "-a b sb1 tail\n");
  shebangrun("sb4", args, "-a b /sb1 x /sb2 /sb3 sb4 tail\n");
  shebangrun("sb5", args, 0);
  shebangrun("sbcycle", args, 0);
  shebangrun("sbmissing", args, 0);
  shebangrun("sbbad", args, 0);
  shebangrun("sblong", args, 0);
  for (int i = 0; i < MAXARG - 1; i++)
    full[i] = "arg";
  full[MAXARG - 1] = 0;
  shebangrun("sb1", full, 0);
  shebangrun("sbcmd", args, "-a b /sb1 x /sb2 /sb3 /sb4 ./sb5 tail\n");

  if (shebanglimit(1) < 0 || shebanglimit(-1) != -1 ||
      shebanglimit(SHEBANG_MAX + 1) != -1) {
    fprintf(2, "shebang: could not set limit\n");
    exit(1);
  }
  shebangrun("sb1", args, "-a b sb1 tail\n");
  shebangrun("sb2", args, 0);
  if (shebanglimit(0) < 0)
    exit(1);
  shebangrun("sb1", args, 0);
  shebangrun("echo", args, "tail\n");

  for (int i = 0; i < sizeof(files) / sizeof(files[0]); i++)
    unlink(files[i].path);
  printf("SHEBANG TESTS PASSED\n");
  exit(0);
}
