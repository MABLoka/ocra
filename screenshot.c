#include "ocra.h"

#include <spawn.h>
#include <sys/wait.h>
#include <time.h>

extern char **environ;

int run_grim(struct box b, const char *path) {
  char geom[64];
  snprintf(geom, sizeof geom, "%d,%d %dx%d", (int)b.x, (int)b.y, (int)b.w,
           (int)b.h);
  char *argv[] = {"grim", "-g", geom, (char *)path, NULL};
  pid_t pid;
  if (posix_spawnp(&pid, "grim", NULL, NULL, argv, environ) == 0)
    waitpid(pid, NULL, 0);
  else
    perror("grim");

  return 0;
}

int capture_box(struct box b) {

  hide_overlay();

  /* run grim */
  time_t now = time(NULL);
  char name[64];
  strftime(name, sizeof name, "%Y-%m-%d_%H%M%S-ocra.png", localtime(&now));
  char path[512];
  snprintf(path, sizeof path, "%s/Pictures/%s", getenv("HOME"), name);

  run_grim(b, path);
  return 0;
}
