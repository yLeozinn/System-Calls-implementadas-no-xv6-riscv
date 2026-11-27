# Trabalho de Sistemas Operacionais — Extensão do Kernel xv6-RISC-V

## 1. Identificação do Grupo e Repositório Base
- **Integrantes do Grupo:** `Leonardo Tavares Gonzaga Filho - 20250015789`, `Manuela Patusco Betta - 20250015813`, `João Lucas da Silva Almeida - 20250022792 `
- **Repositório Base:** `https://github.com/mit-pdos/xv6-riscv`
- **Commit Original (Base):** `4ded343`

---

## 2. Arquivos Modificados e Criados

### Espaço de Kernel (`kernel/`)
- `kernel/utsname.h` *(criado)*: Definição da `struct utsname` para informações de identificação do sistema.
- `kernel/sysinfo.h` *(criado)*: Definição da `struct sysinfo` para contabilização da memória física total e livre.
- `kernel/procinfo.h` *(criado)*: Definição da `struct procinfo` para exportação segura dos dados da tabela de processos.
- `kernel/resource.h` *(criado)*: Definição da `struct rlimit`, da constante `RLIMIT_AS` e do valor `RLIM_INFINITY`.
- `kernel/syscall.h`: Adição dos números das cinco novas chamadas ao sistema (`SYS_uname`, `SYS_sysinfo`, `SYS_getprocs`, `SYS_getrlimit`, `SYS_setrlimit`).
- `kernel/syscall.c`: Declaração dos protótipos `extern` e mapeamento na tabela de despacho (`syscalls[]`).
- `kernel/sysproc.c`: Implementação dos tratadores `sys_uname`, `sys_sysinfo`, `sys_getprocs`, `sys_getrlimit` e `sys_setrlimit`, além da verificação de limite de memória na alocação preguiçosa em `sys_sbrk`.
- `kernel/kalloc.c`: Implementação da função `kfreemem()` para contabilizar páginas livres na lista `kmem.freelist` sob proteção do spinlock `kmem.lock`.
- `kernel/proc.h`: Adição do campo `uint64 max_mem` na `struct proc` para armazenar o limite máximo de memória do processo.
- `kernel/proc.c`: Inicialização de `max_mem` em `allocproc()`, herança em `kfork()`, aplicação efetiva do bloqueio de alocação em `growproc()`, além da implementação de `getprocs()` (leitura sincronizada com `wait_lock` e `p->lock`) e `set_proc_memlimit()`.
- `kernel/defs.h`: Declaração dos protótipos das novas funções internas (`kfreemem`, `getprocs` e `set_proc_memlimit`).

### Espaço de Usuário (`user/`) e Build
- `user/user.h`: Declarações antecipadas das estruturas e assinaturas das chamadas `uname`, `sysinfo`, `getprocs`, `getrlimit` e `setrlimit`.
- `user/usys.pl`: Adição das entradas para geração dos *stubs* em assembly RISC-V (`ecall`).
- `user/uname.c` *(criado)*: Programa utilitário que exibe a identificação do sistema operacional e arquitetura.
- `user/free.c` *(criado)*: Programa utilitário que consulta `sysinfo` e exibe a memória física total, usada e livre (em bytes e KB).
- `user/ps.c` *(criado)*: Programa utilitário que consulta `getprocs` e exibe PID, PPID, estado, memória alocada e nome dos processos ativos.
- `user/ulimit.c` *(criado)*: Programa utilitário que consulta (`getrlimit`) ou altera (`setrlimit`) o teto de memória por processo em bytes.
- `user/test_trabalho.c` *(criado)*: Suíte de testes automatizados cobrindo casos de sucesso, validação de contrato, ponteiros inválidos, bloqueio efetivo de memória e concorrência.
- `Makefile`: Inclusão de `_uname`, `_free`, `_ps`, `_ulimit` e `_test_trabalho` na variável `UPROGS`.

---

## 3. Especificação das Interfaces Implementadas

### 3.1. `int uname(struct utsname *buf)` (Interface Linux)
- **Argumentos:** `buf` — ponteiro no espaço de usuário para uma `struct utsname` contendo cinco campos de 65 bytes (`sysname`, `nodename`, `release`, `version`, `machine`).
- **Comportamento:** Preenche os metadados do sistema operacional no kernel e os transfere de forma segura para o usuário via `copyout()`.
- **Retorno e Erros:** Retorna `0` em caso de sucesso ou `-1` se o endereço de destino for inválido ou ultrapassar o limite do processo (`p->sz`).
- **Simplificações frente ao Linux:** Os campos retornam identificadores estáticos do ambiente xv6-RISC-V (sem suporte a alteração dinâmica de *hostname* via `sethostname`).

### 3.2. `int sysinfo(struct sysinfo *info)` (Interface Linux adaptada)
- **Argumentos:** `info` — ponteiro no espaço de usuário para uma `struct sysinfo` (`uint64 totalram` e `uint64 freeram`, ambos em **bytes**).
- **Comportamento:** Calcula a RAM física total mapeada (`PHYSTOP - KERNBASE`) e percorre `kmem.freelist` (protegida por `kmem.lock`) multiplicando cada página livre por `PGSIZE` (4096 bytes), copiando o resultado com `copyout()`.
- **Retorno e Erros:** Retorna `0` em caso de sucesso ou `-1` se o ponteiro `info` for inválido.
- **Simplificações frente ao Linux:** No Linux, o comando `free` lê `/proc/meminfo`, e a syscall `sysinfo` retorna dezenas de métricas (uptime, cargas de CPU, swap, buffers). No xv6, a estrutura foi simplificada para expor exclusivamente a RAM física total e livre em bytes.

### 3.3. `int getprocs(struct procinfo *buf, int max)` (Interface Didática)
- **Argumentos:** `buf` — ponteiro para um vetor de `struct procinfo` (`pid`, `ppid`, `state`, `sz` em bytes, `name[16]`); `max` — capacidade máxima de elementos do vetor.
- **Comportamento:** Percorre a tabela global `proc[NPROC]` adquirindo `wait_lock` e `p->lock` em ordem segura para evitar condições de corrida, copiando os dados de cada processo com estado diferente de `UNUSED` via `copyout()`.
- **Retorno e Erros:** Retorna o número inteiro de processos copiados (`0` a `max`) em caso de sucesso, ou `-1` se `max <= 0` ou se houver falha no `copyout()`.
- **Simplificações frente ao Linux:** No Linux não existe syscall `getprocs` (o utilitário `ps` percorre o sistema de arquivos virtual `/proc`). Optou-se por uma interface didática direta para evitar a implementação de um pseudo-sistema de arquivos no kernel.

### 3.4. `int getrlimit(int resource, struct rlimit *rlim)` e `int setrlimit(int resource, const struct rlimit *rlim)` (Interfaces Linux)
- **Argumentos:** `resource` — identificador do recurso (suporta `RLIMIT_AS = 0`, limite de espaço de endereçamento em **bytes**); `rlim` — ponteiro para `struct rlimit` (`uint64 rlim_cur` e `uint64 rlim_max`).
- **Comportamento:** `getrlimit` lê `p->max_mem` e copia para o usuário via `copyout()`. `setrlimit` valida os limites (`rlim_cur <= rlim_max`), lê via `copyin()` e aplica o novo teto ao processo atual e ao processo pai (`sh`) para propagação via `fork()`. O kernel bloqueia efetivamente qualquer crescimento acima de `p->max_mem` tanto em `sys_sbrk()` (alocação preguiçosa) quanto em `growproc()` (alocação imediata).
- **Retorno e Erros:** Retorna `0` em caso de sucesso ou `-1` se `resource != RLIMIT_AS`, se `rlim_cur > rlim_max`, ou se o ponteiro `rlim` for inválido.
- **Simplificações frente ao Linux:** Implementado apenas o recurso `RLIMIT_AS` (memória por processo), sem distinção de privilégios de superusuário (`CAP_SYS_RESOURCE`) para elevar o *hard limit*.

---

## 4. Versões das Ferramentas e Ambiente
- **SO Ambiente:** `Ubuntu/WSL2, utilizada em um Windows 11`
- **Compilador Cruzado:** `riscv64-linux-gnu-gcc` Versão 13.3.0
- **Emulador:** `qemu-system-riscv64` Versão 8.2.2

---

## 5. Instruções de Compilação, Execução e Testes

1. **Compilação limpa e inicialização do emulador:**
   ```bash
   make clean
   make qemu
   ```
   *(Para encerrar o emulador QEMU e retornar ao terminal do host, pressione `Ctrl+A` seguido de `X`.)*

2. **Exemplos de uso no shell do xv6 (`$`):**
   ```sh
   $ uname
   xv6 xv6-os 1.0 1.0 riscv64

   $ free
                 total        usada        livre
   Mem (B):   134217728    966656    133251072
   Mem (KB):  131072       944       130128

   $ ps
   PID     PPID    STATE       MEM (B)     NAME
   1       0       SLEEPING    16384       init
   2       1       SLEEPING    20480       sh
   3       2       RUNNING     16384       ps

   $ ulimit
   memoria maxima por processo: unlimited

   $ ulimit 65536
   $ ulimit
   memoria maxima por processo: 65536 bytes

   $ ulimit unlimited
   ```

3. **Execução dos testes automatizados e de regressão:**
   ```sh
   $ test_trabalho
   $ usertests
   ```

---

## 6. Limitações Conhecidas
- **Propagação do `ulimit` como utilitário externo:** No Linux, `ulimit` é um comando interno do shell. Como no xv6 ele foi implementado como programa externo, o `setrlimit` atualiza tanto o processo `ulimit` quanto seu processo pai direto (`sh`) para que comandos subsequentes herdem o limite.
- **Limite mínimo para operação do shell (`sh`):** O shell do xv6 consome cerca de `20 KB` de base e solicita mais `16 KB` via `malloc()` antes de executar comandos filhos (`fork` + `exec`). Definir um `ulimit` global abaixo de `36.864 bytes` (36 KB) fará com que o `sh` tenha sua alocação negada pelo kernel (`scause 0xf`) ao tentar lançar novos programas; por isso, testes de bloqueio estrito devem ser executados em processos filhos isolados (como feito em `test_trabalho`).
- **Aritmética inteira na saída do `free`:** Como o kernel e a biblioteca padrão do xv6 não possuem suporte nativo a ponto flutuante, os valores em KB exibidos por `free` sofrem divisão inteira.