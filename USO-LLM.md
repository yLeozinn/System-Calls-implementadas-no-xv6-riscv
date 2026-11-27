## 1. Ferramenta Utilizada:

* `Google Gemini 4 Hydrogen`

## 2. Por quem foi utilizada:
* Leonardo Tavares Gonzaga Filho, Manuela Patusco Betta, João Lucas da Silva Almeida

## 3. Onde foi utilizada:
### Etapas:
* Estudo, depuração e revisão do código.
### Arquivos afetados:
* **Comando `ps` (`sys_getprocs`):** Auxiliou na sincronização com `wait_lock` e `p->lock` e na implementação de `sys_getprocs()` em `kernel/sysproc.c` e posteriormente na formatação correta da saída do comando.
* **Comando `ulimit` (`sys_getrlimit` / `sys_setrlimit`):** Criação de `kernel/resource.h` e `user/ulimit.c`; extensão da `struct proc` em `kernel/proc.h`; ajustes em `allocproc()`, `kfork()`, `growproc()` e criação de `set_proc_memlimit()` em `kernel/proc.c`; implementação de `sys_getrlimit()`, `sys_setrlimit()` e trava em `sys_sbrk()` em `kernel/sysproc.c`.
* **Testes e Documentação:** Elaboração da test suite `user/test_trabalho.c`.

## 4. Como foi utilizada:
### Objetivo:
* Houve dificuldade em compreender como e quais arquivos teriam que ser alterados, como por exemplo a alteração do arquivo `user/usys.pl` o qual não tinhamos ideia de que teríamos que adicionar `entry(operação)` para que os comandos fossem funcionar.
### Adaptações e Rejeições: 
* **1ª Adaptação:** A primeira versão do arquivo `user/ps.c` utilizava tabulações (`\t`), o que desalinhava as colunas no terminal quando qualquer estado que não fosse escrito com 8 caracteres ou mais era utilizado. O grupo solicitou e adaptou funções auxiliares de preenchimento por largura fixa (`print_col` e `print_int_col`) sem dependências externas.
* **2ª Adaptação:** Como o `ulimit` no xv6 é um executável externo, foi necessário adaptar `set_proc_memlimit()` em `kernel/proc.c` para atualizar o limite tanto do processo atual quanto de seu processo pai (`sh`), garantindo a herança nos comandos subsequentes via `fork()`.
* **Rejeição:** A LLM sugeriu alterar o `Makefile` para injetar o hash do commit e a data de compilação via macros `-DXV6_RELEASE` e `-DXV6_VERSION`. O grupo optou por **rejeitar** essa complexidade adicional no build e manter strings fixas limpas no `sys_uname`.