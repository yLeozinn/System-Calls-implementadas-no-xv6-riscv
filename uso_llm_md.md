# Declaração de Uso de Modelos de Linguagem de Grande Porte (LLM)

Este documento registra de forma transparente o uso de ferramentas de Inteligência Artificial durante o desenvolvimento do trabalho prático de Sistemas Operacionais (extensão do kernel `xv6-RISC-V`), conforme exigido na especificação da disciplina.

---

## 1. Identificação da Ferramenta e Integrantes

* **Ferramenta e Modelo Utilizado:** Google Gemini (interface web, modelo Gemini 3 Flash).
* **Integrantes que utilizaram a ferramenta:** `[PREENCHER: Nome Completo do(s) Integrante(s) que interagiram com a LLM]`
* **Integrantes que não utilizaram (se aplicável):** `[PREENCHER: Nome Completo ou "Todos os integrantes utilizaram para consulta/revisão"]`

---

## 2. Onde a Ferramenta Foi Utilizada

A LLM foi utilizada como ferramenta de apoio técnico ao estudo, planejamento arquitetural, geração inicial de código-base, depuração e estruturação de testes, abrangendo os seguintes componentes do projeto:

* **Configuração de Ambiente e Arquitetura:** Orientação sobre compilação cruzada RISC-V no WSL2, emulação via QEMU e fluxo de chamadas de sistema (`ecall`, *trap*, *dispatcher* e proteção de memória).
* **Comando `uname` (`sys_uname`):** Criação de `kernel/utsname.h` e `user/uname.c`; registro em `kernel/syscall.h`, `kernel/syscall.c`, `user/user.h`, `user/usys.pl` e `Makefile`; implementação de `sys_uname()` em `kernel/sysproc.c`.
* **Comando `free` (`sys_sysinfo`):** Criação de `kernel/sysinfo.h` e `user/free.c`; implementação de `kfreemem()` em `kernel/kalloc.c` (com sincronização via `kmem.lock`) e `sys_sysinfo()` em `kernel/sysproc.c`.
* **Comando `ps` (`sys_getprocs`):** Criação de `kernel/procinfo.h` e `user/ps.c`; implementação de `getprocs()` em `kernel/proc.c` (sincronização com `wait_lock` e `p->lock`) e `sys_getprocs()` em `kernel/sysproc.c`.
* **Comando `ulimit` (`sys_getrlimit` / `sys_setrlimit`):** Criação de `kernel/resource.h` e `user/ulimit.c`; extensão da `struct proc` em `kernel/proc.h`; ajustes em `allocproc()`, `kfork()`, `growproc()` e criação de `set_proc_memlimit()` em `kernel/proc.c`; implementação de `sys_getrlimit()`, `sys_setrlimit()` e trava em `sys_sbrk()` em `kernel/sysproc.c`.
* **Testes e Documentação:** Elaboração da suíte automatizada `user/test_trabalho.c` e revisão estrutural de `README-TRABALHO.md`.

---

## 3. Como a Ferramenta Foi Utilizada (Consultas, Adaptações e Rejeições)

O uso da ferramenta ocorreu de forma iterativa, etapa por etapa, com o grupo revisando cada trecho antes de integrá-lo ao repositório:

1. **Planejamento e Escolha dos Comandos:**
   * *Objetivo:* Selecionar quatro comandos do Anexo A que cobrissem os eixos de processos, gerenciamento de memória e restrição efetiva de recursos no kernel.
   * *Decisão do Grupo:* Escolhemos `uname`, `sysinfo` (`free`), `getprocs` (`ps`) e `ulimit` (`getrlimit`/`setrlimit`), definindo o controle de limite de memória por processo (`RLIMIT_AS`) em bytes.

2. **Adaptações e Rejeições de Sugestões:**
   * **Versão dinâmica no `uname` (Rejeitada):** A LLM sugeriu alterar o `Makefile` para injetar o hash do commit e a data de compilação via macros `-DXV6_RELEASE` e `-DXV6_VERSION`. O grupo optou por **rejeitar** essa complexidade adicional no build e manter strings fixas limpas no `sys_uname`.
   * **Alinhamento tabular no `ps` (Adaptada):** A primeira versão gerada para `user/ps.c` utilizava tabulações (`\t`), o que desalinhava as colunas no terminal quando o estado mudava de `SLEEPING` (8 caracteres) para `RUNNING` (7 caracteres). O grupo solicitou e adaptou funções auxiliares de preenchimento por largura fixa (`print_col` e `print_int_col`) sem dependências externas.
   * **Propagação do `ulimit` no shell (Adaptada):** Como o `ulimit` no xv6 é um executável externo (e não *built-in* do `sh`), foi necessário adaptar `set_proc_memlimit()` em `kernel/proc.c` para atualizar o limite tanto do processo atual quanto de seu processo pai (`sh`), garantindo a herança nos comandos subsequentes via `fork()`.

---

## 4. Auditoria, Verificação no Código-Base e Erros Corrigidos

Todas as sugestões recebidas foram confrontadas diretamente com o código-fonte do repositório oficial `mit-pdos/xv6-riscv`, com os erros de compilação do `riscv64-linux-gnu-gcc` (`-Wall -Werror`) e com a suíte de regressão nativa (`usertests`). Durante esse processo, o grupo identificou e corrigiu quatro problemas relevantes:

1. **Incompatibilidade de assinaturas (`copyout`, `copyin` e `argaddr`):**
   * *Erro identificado:* O código sugerido inicialmente pela LLM seguia revisões antigas do xv6, onde `argaddr` retornava `int` e `copyin`/`copyout` recebiam 4 argumentos. Na versão atual clonada pelo grupo, o compilador acusou erro em `kernel/sysproc.c` (`void value not ignored` e `too few arguments`).
   * *Correção:* Inspecionamos `kernel/defs.h` e ajustamos todas as chamadas para `argaddr(0, &addr)` (retorno `void`) e para as assinaturas de 5 argumentos exigidas pelo kernel atual: `copyout(p->pagetable, p->sz, addr, ...)` e `copyin(p->pagetable, p->sz, ...)`.

2. **Escopo da trava `wait_lock` em `kernel/sysproc.c`:**
   * *Erro identificado:* A sugestão inicial tentava adquirir `wait_lock` diretamente dentro de `sys_setrlimit()` em `kernel/sysproc.c`, gerando erro de compilação (`‘wait_lock’ undeclared`), pois essa trava é estática/privada ao módulo `kernel/proc.c`.
   * *Correção:* Encapsulamos a atualização sincronizada do limite na função `set_proc_memlimit()` dentro de `kernel/proc.c`, expondo apenas seu protótipo em `kernel/defs.h`.

3. **Regressão de *Kernel Panic* no teste `lazy_sbrk` (`panic: mappages: remap`):**
   * *Erro identificado:* Ao executar a suíte de regressão `usertests`, o teste `lazy_sbrk` provocou um *kernel panic* (`mappages: remap`). Diagnosticamos via `git diff kernel/proc.c` que a reescrita sugerida para `growproc()` havia removido acidentalmente a verificação original de fronteira contra o endereço `TRAPFRAME` (`if (sz + n > TRAPFRAME)`). Como `p->max_mem` inicia em `RLIM_INFINITY`, solicitações gigantescas invadiam a página já mapeada do `TRAPFRAME`.
   * *Correção:* Restauramos a verificação `sz + n > TRAPFRAME` junto à checagem `sz + n > p->max_mem` em `growproc()`, resolvendo o *panic* e fazendo a suíte `usertests` completa finalizar com `ALL TESTS PASSED`.

4. **Consumo mínimo de memória do shell (`sh`) sob `ulimit` baixo:**
   * *Erro identificado:* Ao testar `ulimit 24576` no terminal, os comandos seguintes falhavam com `usertrap(): unexpected scause 0xf` no `sh`. Verificamos que o `sh` ocupa `20.480 bytes` de base e solicita mais `16.384 bytes` via `malloc()` antes do `exec`, exigindo ao menos `36.864 bytes` para operar.
   * *Correção:* Documentamos esse comportamento nas limitações conhecidas e isolamos os testes de bloqueio estrito do `ulimit` dentro de processos filhos dedicados na suíte `user/test_trabalho.c`.