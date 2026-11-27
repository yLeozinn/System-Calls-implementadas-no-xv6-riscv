#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/utsname.h"

int main(int argc, char *argv[]) {
    struct utsname name;

    if (uname(&name) < 0) {
        fprintf(2, "uname error\n");
        exit(1);
    }

    printf("%s \n%s \n%s \n%s \n%s\n", name.sysname, name.nodename, name.release, name.version, name.machine);
}