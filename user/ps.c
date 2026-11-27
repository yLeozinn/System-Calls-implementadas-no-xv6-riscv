#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/procinfo.h"

#define MAX_PROCS 64

static char *states[] = {
  [0] "UNUSED",
  [1] "USED",
  [2] "SLEEPING",
  [3] "RUNNABLE",
  [4] "RUNNING",
  [5] "ZOMBIE"
};

void
print_col(char *s, int width)
{
  int len = strlen(s);
  printf("%s", s);
  for(int i = len; i < width; i++){
    printf(" ");
  }
}

void
print_int_col(int val, int width) // essa funcao eh so para o comando 'ps' imprimir
{                                 // sempre formatado bonitinho, se nao qualquer nome
  char buf[16];                   // de processo com menos de 8 letras faz a formatacao
  int i = 0;                      // ficar errada

  if(val == 0){
    buf[i++] = '0';
  } else {
    char rev[16];
    int r = 0;
    while(val > 0){
      rev[r++] = '0' + (val % 10);
      val /= 10;
    }
    while(r > 0){
      buf[i++] = rev[--r];
    }
  }
  buf[i] = '\0';
  print_col(buf, width);
}

int
main(int argc, char *argv[])
{
  struct procinfo procs[MAX_PROCS];
  int n = getprocs(procs, MAX_PROCS);

  if(n < 0){
    fprintf(2, "ps: falha ao obter lista de processos\n");
    exit(1);
  }

  print_col("PID", 8);
  print_col("PPID", 8);
  print_col("STATE", 12);
  print_col("MEM (B)", 12);
  printf("NAME\n");

  for(int i = 0; i < n; i++){
    char *st = (procs[i].state >= 0 && procs[i].state <= 5) ? states[procs[i].state] : "UNKNOWN";
    print_int_col(procs[i].pid, 8);
    print_int_col(procs[i].ppid, 8);
    print_col(st, 12);
    print_int_col((int)procs[i].sz, 12);
    printf("%s\n", procs[i].name);
  }

  exit(0);
}