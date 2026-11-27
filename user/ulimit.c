#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/resource.h"

int
main(int argc, char *argv[])
{
  struct rlimit rlim;

  if(argc == 1){
    if(getrlimit(RLIMIT_AS, &rlim) < 0){
      fprintf(2, "ulimit: falha ao consultar limite\n");
      exit(1);
    }
    if(rlim.rlim_cur == RLIM_INFINITY){
      printf("memoria maxima por processo: unlimited\n");
    } else {
      printf("memoria maxima por processo: %d bytes\n", (int)rlim.rlim_cur);
    }
    exit(0);
  }

  if(argc == 2){
    uint64 new_limit;
    if(strcmp(argv[1], "unlimited") == 0){
      new_limit = RLIM_INFINITY;
    } else {
      new_limit = atoi(argv[1]);
      if(new_limit == 0 && argv[1][0] != '0'){
        fprintf(2, "Uso: ulimit [bytes | unlimited]\n");
        exit(1);
      }
    }

    rlim.rlim_cur = new_limit;
    rlim.rlim_max = new_limit;

    if(setrlimit(RLIMIT_AS, &rlim) < 0){
      fprintf(2, "ulimit: falha ao definir limite\n");
      exit(1);
    }
    exit(0);
  }

  fprintf(2, "Uso: ulimit [bytes | unlimited]\n");
  exit(1);
}