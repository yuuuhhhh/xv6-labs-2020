#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  // 管道是单向通行 需要建立两个管道
  int p1[2];// 父-->子
  int p2[2];// 子-->父
  char buf[1];

  pipe(p1);
  pipe(p2);
  // 创建子进程：fork()复制当前进程
  int pid = fork();
  // 子进程创建失败
  if(pid < 0){
    fprintf(2, "fork failed\n");
    exit(1);
  }
  // pid==0: 当前代码在运行子进程 
  if(pid == 0){
    // p1[0] 父进程读取一个字节
    read(p1[0], buf, 1);
    // getpid 获取当前进程的pid
    printf("%d: received ping\n", getpid());
    // p2[1] 子进程写回一个字节
    write(p2[1], buf, 1);
    exit(0);
    
  // pid>0: 当前代码在运行父进程
  } else {
    // p1[1] 父进程写一个字节
    write(p1[1], "x", 1);
    // p2[0] 子进程读一个字节
    read(p2[0], buf, 1);
    printf("%d: received pong\n", getpid());
    exit(0);
  }
}