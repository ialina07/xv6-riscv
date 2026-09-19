#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
    int pid = fork();
    int status;
    int child_pid;

    if (pid < 0) {
        printf("fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // ребенок
        pause(15);
        exit(1);
    }

    printf("Parent PID: %d, Child PID: %d\n", getpid(), pid);

    //если аргумент task b, посылаем kill
    if (argc > 1 && argv[1][0] == 'b') {
        printf("Sending kill to child %d\n", pid);
        kill(pid);
    } else {
        printf("Waiting for child...\n");
    }

    child_pid = wait(&status);

    printf("Child %d exited with status %d\n", child_pid, status);

    exit(0);
}
