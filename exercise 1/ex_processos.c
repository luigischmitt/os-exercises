#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>     // fork(criar um novo processo a partir do atual), execl(executar o código), getpid(pegar o ID do processo atual), getppid(pegar o ID do processo pai)
#include <sys/types.h>
#include <sys/wait.h>   // bloquear a execução de um processo até um determinado evento, como o término de algum dos processos filho ou algum específico.

int main(void) {
    pid_t pid_f1, pid_f2;    // Armazenar os PIDs de F1 e F2
    int status;

    // Primeiro fork: cria F1
    pid_f1 = fork();

    if (pid_f1 < 0) {
        perror("Erro ao criar F1");
        exit(EXIT_FAILURE);
    }

    if (pid_f1 == 0) {
        // CÓDIGO DO PROCESSO F1
        pid_t pid_n1, pid_n2; // Armazenar os PIDs de N1 e N2

        // Cria N1 
        pid_n1 = fork();
        if (pid_n1 < 0) {
            perror("Erro ao criar N1");
            exit(EXIT_FAILURE);
        }

        if (pid_n1 == 0) {
            // Código do processo N1
            execl("/bin/ls", "ls", "-l", (char *)NULL);
            perror("Erro em execl de N1");
            exit(EXIT_FAILURE);
        }

        // Cria N2
        pid_n2 = fork();
        if (pid_n2 < 0) {
            perror("Erro ao criar N2");
            exit(EXIT_FAILURE);
        }

        if (pid_n2 == 0) {
            // Código do processo N2
            execl("/bin/ps", "ps", (char *)NULL);
            perror("Erro em execl de N2");
            exit(EXIT_FAILURE);
        }

        // F1 espera N1 e N2 terminarem
        waitpid(pid_n1, &status, 0);
        waitpid(pid_n2, &status, 0);

        printf("\n[F1] N1 (PID=%d) e N2 (PID=%d) sao processos filhos de F1.\n", pid_n1, pid_n2);
        printf("[F1] Meu PID = %d\n", getpid());
        printf("[F1] PID do meu pai (P1) = %d\n\n", getppid());

        exit(EXIT_SUCCESS);
        // FIM DO CÓDIGO DE F1
    } else {
        // AQUI AINDA É P1

        // Segundo fork: cria F2
        pid_f2 = fork();

        if (pid_f2 < 0) {
            perror("Erro ao criar F2");
            exit(EXIT_FAILURE);
        }

        if (pid_f2 == 0) {
            // CÓDIGO DO PROCESSO F2
            pid_t pid_n3, pid_n4; // Armazenar os PIDs de N3 e N4

            // Cria N3
            pid_n3 = fork();
            if (pid_n3 < 0) {
                perror("Erro ao criar N3");
                exit(EXIT_FAILURE);
            }

            if (pid_n3 == 0) {
                // Código do processo N3
                execl("/bin/date", "date", (char *)NULL);
                perror("Erro em execl de N3");
                exit(EXIT_FAILURE);
            }

            // Cria N
            pid_n4 = fork();
            if (pid_n4 < 0) {
                perror("Erro ao criar N4");
                exit(EXIT_FAILURE);
            }

            if (pid_n4 == 0) {
                // Código do processo N4
                execl("/usr/bin/whoami", "whoami", (char *)NULL);
                perror("Erro em execl de N4");
                exit(EXIT_FAILURE);
            }

            // F2 espera N3 e N4 terminarem
            waitpid(pid_n3, &status, 0);
            waitpid(pid_n4, &status, 0);

            printf("\n[F2] N3 (PID=%d) e N4 (PID=%d) sao processos filhos de F2.\n", pid_n3, pid_n4);
            printf("[F2] Meu PID = %d\n", getpid());
            printf("[F2] PID do meu pai (P1) = %d\n\n", getppid());

            exit(EXIT_SUCCESS);
            // FIM DO CÓDIGO DE F2
        } else {
            // AQUI CONTINUA P1

            // P1 espera F1 e F2 terminarem
            waitpid(pid_f1, &status, 0);
            waitpid(pid_f2, &status, 0);

            printf("[P1] Sou pai de F1 e de F2.\n");
            printf("[P1] Meu PID = %d\n", getpid());
            printf("[P1] Encerrando o programa.\n\n");

            return EXIT_SUCCESS;
        }
    }
}
