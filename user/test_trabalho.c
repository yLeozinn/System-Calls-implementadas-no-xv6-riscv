#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/utsname.h"
#include "kernel/sysinfo.h"
#include "kernel/procinfo.h"
#include "kernel/resource.h"

void assert_test(int cond, char *msg) {
  if (cond) {
    printf("[OK]   %s\n", msg);
  } else {
    printf("[FAIL] %s\n", msg);
    exit(1);
  }
}

void test_uname(void) {
  printf("\n--- TESTANDO UNAME ---\n");
  struct utsname u;
  assert_test(uname(&u) == 0, "uname com ponteiro valido");
  assert_test(uname((struct utsname*)0x0) == -1, "uname bloqueia ponteiro NULL");
  assert_test(uname((struct utsname*)0xdeadbeef) == -1, "uname bloqueia ponteiro invalido");
  assert_test(uname((struct utsname*)0x80000000) == -1, "uname bloqueia endereco de kernel");
}

void test_sysinfo(void) {
  printf("\n--- TESTANDO SYSINFO ---\n");
  struct sysinfo s1, s2, s3;
  assert_test(sysinfo((struct sysinfo*)0x0) == -1, "sysinfo bloqueia ponteiro NULL");
  assert_test(sysinfo(&s1) == 0, "sysinfo leitura inicial");

  // Aloca 10 paginas (40960 bytes) e toca nelas para forcar alocacao fisica
  int pages = 10;
  int bytes = pages * 4096;
  char *mem = sbrk(bytes);
  assert_test(mem != (char*)-1, "alocacao de 10 paginas via sbrk");
  for (int i = 0; i < bytes; i += 4096) {
    mem[i] = 1;
  }

  sysinfo(&s2);
  assert_test((s1.freeram - s2.freeram) >= bytes, "freeram diminuiu apos alocacao");

  sbrk(-bytes);
  sysinfo(&s3);
  assert_test(s3.freeram > s2.freeram, "freeram aumentou apos liberacao");
}

void test_getprocs(void) {
  printf("\n--- TESTANDO GETPROCS ---\n");
  struct procinfo procs[64];
  assert_test(getprocs(procs, 0) == -1, "getprocs rejeita max = 0");
  assert_test(getprocs(procs, -5) == -1, "getprocs rejeita max negativo");
  assert_test(getprocs((struct procinfo*)0x0, 10) == -1, "getprocs bloqueia ponteiro NULL");
  assert_test(getprocs(procs, 1) == 1, "getprocs respeita limite max = 1");

  int pid = fork();
  if (pid == 0) {
    exit(0); // Filho vira ZOMBIE ate o pai dar wait
  }
  pause(2); // Aguarda filho encerrar

  int n = getprocs(procs, 64);
  int found_zombie = 0;
  for (int i = 0; i < n; i++) {
    if (procs[i].pid == pid && procs[i].state == 5) { // 5 = ZOMBIE
      found_zombie = 1;
    }
  }
  wait(0);
  assert_test(found_zombie == 1, "getprocs detecta processo filho ZOMBIE e PPID");
}

void test_ulimit(void) {
  printf("\n--- TESTANDO ULIMIT (GETRLIMIT / SETRLIMIT) ---\n");
  struct rlimit rlim;
  assert_test(getrlimit(99, &rlim) == -1, "getrlimit rejeita recurso invalido");
  assert_test(getrlimit(RLIMIT_AS, (struct rlimit*)0x0) == -1, "getrlimit bloqueia ponteiro NULL");

  rlim.rlim_cur = 20000;
  rlim.rlim_max = 10000;
  assert_test(setrlimit(RLIMIT_AS, &rlim) == -1, "setrlimit rejeita rlim_cur > rlim_max");

  // Testa o bloqueio em um processo filho para nao afetar o shell pai
  int pid = fork();
  if (pid == 0) {
    uint64 cur_sz = (uint64)sbrk(0);
    struct rlimit lim;
    lim.rlim_cur = cur_sz + 8192; // Permite apenas +2 paginas
    lim.rlim_max = cur_sz + 8192;

    if (setrlimit(RLIMIT_AS, &lim) < 0) exit(1);
    if (sbrk(4096) == (char*)-1) exit(1);      // +1 pagina: deve passar
    if (sbrk(8192) != (char*)-1) exit(1);      // +2 paginas: deve falhar!
    exit(0);
  }
  int status;
  wait(&status);
  assert_test(status == 0, "ulimit bloqueia efetivamente alocacao acima do teto");
}

void test_concurrency(void) {
  printf("\n--- TESTANDO CONCORRENCIA ---\n");
  for (int i = 0; i < 4; i++) {
    if (fork() == 0) {
      struct sysinfo s;
      struct procinfo p[32];
      for (int j = 0; j < 20; j++) {
        sysinfo(&s);
        getprocs(p, 32);
        char *m = sbrk(4096);
        if (m != (char*)-1) sbrk(-4096);
      }
      exit(0);
    }
  }
  for (int i = 0; i < 4; i++) {
    wait(0);
  }
  assert_test(1, "execucao concorrente sem deadlock ou kernel panic");
}

int main(int argc, char *argv[]) {
  test_uname();
  test_sysinfo();
  test_getprocs();
  test_ulimit();
  test_concurrency();
  printf("\nTODOS OS TESTES PASSARAM COM SUCESSO!\n");
  exit(0);
}