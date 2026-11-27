#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/sysinfo.h"

int
main(int argc, char *argv[])
{
  struct sysinfo info;

  if(sysinfo(&info) < 0){
    fprintf(2, "free: falha ao obter informacoes de memoria\n");
    exit(1);
  }

  uint64 used = info.totalram - info.freeram;

  printf("              total        used        free\n");
  printf("Mem (B):   %d    %d    %d\n", (int)info.totalram, (int)used, (int)info.freeram);
  printf("Mem (KB):  %d       %d       %d\n", (int)(info.totalram / 1024), (int)(used / 1024), (int)(info.freeram / 1024));

  exit(0);
}