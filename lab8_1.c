
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {
    int fd[2];
    pid_t pid1, pid2;

    // Створення каналу
    if (pipe(fd) == -1) {
        perror("Помилка створення каналу");
        return 1;
    }

    // Перший дочірній процес
    pid1 = fork();

    if (pid1 == -1) {
        perror("Помилка fork");
        return 1;
    }

    if (pid1 == 0) {
        close(fd[0]);

        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);

        execlp("ls", "ls", "-l", NULL);

        perror("Помилка запуску ls");
        exit(1);
    }

    // Другий дочірній процес
    pid2 = fork();

    if (pid2 == -1) {
        perror("Помилка fork");
        return 1;
    }

    if (pid2 == 0) {
        close(fd[1]);

        dup2(fd[0], STDIN_FILENO);
        close(fd[0]);

        execlp("grep", "grep", "\\.c$", NULL);

        perror("Помилка запуску grep");
        exit(1);
    }

    // Батьківський процес закриває канал
    close(fd[0]);
    close(fd[1]);

    // Очікування завершення процесів
    int status1, status2;

    waitpid(pid1, &status1, 0);
    waitpid(pid2, &status2, 0);

    if (WIFEXITED(status1) && WEXITSTATUS(status1) == 0 &&
        WIFEXITED(status2) && WEXITSTATUS(status2) == 0) {
        printf("\n[Батьківський процес]: Конвеєр "
               "(PID %d | PID %d) успішно виконано.\n",
               pid1, pid2);
    } else {
        printf("\n[Батьківський процес]: Помилка виконання конвеєра.\n");
    }

    return 0;
}
