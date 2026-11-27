# Extensão do Kernel xv6-RISC-V com Novas System Calls

Este repositório contém a implementação de quatro programas de usuário e suas respectivas chamadas ao sistema no kernel xv6-RISC-V: `uname`, `free` (`sysinfo`), `ps` (`getprocs`) e `ulimit` (`getrlimit` / `setrlimit`).

---

## Detalhes das Extensões

1. **`uname` (`sys_uname`)**
   * Preenche uma `struct utsname` no espaço de usuário com dados de identificação do sistema (`sysname`, `nodename`, `release`, `version` e `machine`).
   * **Uso:** `uname`

2. **`free` (`sys_sysinfo`)**
   * Percorre a lista encadeada de páginas livres (`kmem.freelist`) sob proteção de *spinlock* (`kmem.lock`) para expor a memória física total e livre real em bytes e kilobytes.
   * **Uso:** `free`

3. **`ps` (`sys_getprocs`)**
   * Consulta a tabela de processos do kernel (`proc[]`) com sincronização entre `wait_lock` e `p->lock`, retornando PID, PPID, estado, memória alocada e nome de cada processo ativo.
   * **Uso:** `ps`

4. **`ulimit` (`sys_getrlimit` e `sys_setrlimit`)**
   * Consulta e impõe um limite máximo de memória virtual (`RLIMIT_AS`) por processo, propagado via `fork()` e aplicado efetivamente pelo kernel em `growproc()` e `sys_sbrk()`.
   * **Uso:** `ulimit [bytes | unlimited]`

---

## Principais Arquivos Modificados e Criados

* `kernel/syscall.h` e `kernel/syscall.c`: Numeração e tabela de despacho (`syscalls[]`) para `SYS_uname`, `SYS_sysinfo`, `SYS_getprocs`, `SYS_getrlimit` e `SYS_setrlimit`.
* `kernel/sysproc.c`: Tratadores das novas chamadas de sistema e validação de limite em `sys_sbrk()`.
* `kernel/kalloc.c`: Função `kfreemem()` para contagem de páginas físicas livres.
* `kernel/proc.h` e `kernel/proc.c`: Campo `max_mem` na `struct proc`, herança em `kfork()`, aplicação do limite em `growproc()`, e implementação de `getprocs()` e `set_proc_memlimit()`.
* `kernel/utsname.h`, `kernel/sysinfo.h`, `kernel/procinfo.h`, `kernel/resource.h`: Estruturas compartilhadas entre kernel e espaço de usuário.
* `user/user.h` e `user/usys.pl`: Assinaturas e *stubs* (`ecall`) para as novas syscalls.
* `user/uname.c`, `user/free.c`, `user/ps.c`, `user/ulimit.c` e `user/test_trabalho.c`: Utilitários de espaço de usuário e suíte de testes automatizados.
* `Makefile`: Registro dos novos executáveis em `UPROGS`.

--------------------------

xv6 is a re-implementation of Dennis Ritchie's and Ken Thompson's Unix
Version 6 (v6).  xv6 loosely follows the structure and style of v6,
but is implemented for a modern RISC-V multiprocessor using ANSI C.

ACKNOWLEDGMENTS

xv6 is inspired by John Lions's Commentary on UNIX 6th Edition (Peer
to Peer Communications; ISBN: 1-57398-013-7; 1st edition (June 14,
2000)).  See also https://pdos.csail.mit.edu/6.1810/, which provides
pointers to on-line resources for v6.

The following people have made contributions: Russ Cox (context switching,
locking), Cliff Frey (MP), Xiao Yu (MP), Nickolai Zeldovich, and Austin
Clements.

We are also grateful for the bug reports and patches contributed by
Abhinavpatel00, Takahiro Aoyagi, Marcelo Arroyo, Hirbod Behnam, Silas
Boyd-Wickizer, Anton Burtsev, carlclone, Ian Chen, clivezeng, Dan
Cross, Cody Cutler, Mike CAT, Tej Chajed, Asami Doi,Wenyang Duan,
echtwerner, eyalz800, Nelson Elhage, Saar Ettinger, Alice Ferrazzi,
Nathaniel Filardo, flespark, Peter Froehlich, Yakir Goaron, Shivam
Handa, Matt Harvey, Bryan Henry, jaichenhengjie, Jim Huang, Matúš
Jókay, John Jolly, Alexander Kapshuk, Anders Kaseorg, kehao95,
Wolfgang Keller, Jungwoo Kim, Jonathan Kimmitt, Eddie Kohler, Vadim
Kolontsov, Austin Liew, Bruce Lowekamp, l0stman, Pavan Maddamsetti,
Imbar Marinescu, Yandong Mao, Matan Shabtay, Hitoshi Mitake, Carmi
Merimovich, mes900903, Mark Morrissey, mtasm, Joel Nider, Hayato Ohhashi,
OptimisticSide, papparapa, phosphagos, Harry Porter, Greg Price, Zheng
qhuo, Quancheng, RayAndrew, Jude Rich, segfault, Ayan Shafqat, Eldar
Sehayek, Yongming Shen, Fumiya Shigemitsu, snoire, Taojie, Cam Tenny,
tyfkda, Warren Toomey, Stephen Tu, Alissa Tung, Rafael Ubal, unicornx,
Amane Uehara, Pablo Ventura, Luc Videau, Xi Wang, WaheedHafez, Keiichi
Watanabe, Lucas Wolf, Nicolas Wolovick, wxdao, Grant Wu, x653, Andy
Zhang, Jindong Zhang, Icenowy Zheng, ZhUyU1997, and Zou Chang Wei.

ERROR REPORTS

Please send errors and suggestions to Frans Kaashoek and Robert Morris
(kaashoek,rtm@mit.edu).  The main purpose of xv6 is as a teaching
operating system for MIT's 6.1810, so we are more interested in
simplifications and clarifications than new features.

BUILDING AND RUNNING XV6

You will need a RISC-V "newlib" tool chain from
https://github.com/riscv/riscv-gnu-toolchain, and qemu compiled for
riscv64-softmmu.  Once they are installed, and in your shell
search path, you can run "make qemu".
