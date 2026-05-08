#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "user/user.h"

#define MAXLINE 512

void
run(char *cmd, char *args[])
{
  int pid = fork();

  if(pid < 0){
    fprintf(2, "xargs: fork failed\n");
    exit(1);
  }

  if(pid == 0){
    exec(cmd, args);
    fprintf(2, "xargs: exec %s failed\n", cmd);
    exit(1);
  } else {
    wait(0);
  }
}

int
main(int argc, char *argv[])
{
  char line[MAXLINE];
  char *xargv[MAXARG];
  int base_argc;
  int n;
  char c;

  if(argc < 2){
    fprintf(2, "usage: xargs command [args...]\n");
    exit(1);
  }

  for(int i = 1; i < argc; i++){
    xargv[i - 1] = argv[i];
  }
  base_argc = argc - 1;

  n = 0;
  while(read(0, &c, 1) == 1){
    if(c == '\n'){
      line[n] = 0;

      int xargc = base_argc;
      char *p = line;

      while(*p){
        while(*p == ' ')
          p++;

        if(*p == 0)
          break;

        xargv[xargc++] = p;

        while(*p && *p != ' ')
          p++;

        if(*p){
          *p = 0;
          p++;
        }
      }

      xargv[xargc] = 0;

      if(xargc > base_argc){
        run(xargv[0], xargv);
      }

      n = 0;
    } else {
      if(n < MAXLINE - 1){
        line[n++] = c;
      }
    }
  }

  if(n > 0){
    line[n] = 0;

    int xargc = base_argc;
    char *p = line;

    while(*p){
      while(*p == ' ')
        p++;

      if(*p == 0)
        break;

      xargv[xargc++] = p;

      while(*p && *p != ' ')
        p++;

      if(*p){
        *p = 0;
        p++;
      }
    }

    xargv[xargc] = 0;

    if(xargc > base_argc){
      run(xargv[0], xargv);
    }
  }

  exit(0);
}