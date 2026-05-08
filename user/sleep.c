#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
// argc 参数数量 argv 参数字符串数组
main(int argc, char *argv[])
{
  //检查参数数量：参数错误
  if(argc != 2){
    // 2：标准错误
    fprintf(2, "Usage: sleep ticks\n");
    // 异常退出
    exit(1);
  }
  //atoi：把字符串转成整数
  sleep(atoi(argv[1]));
  // 正常退出
  exit(0);
}
