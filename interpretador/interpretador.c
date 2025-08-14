#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <dirent.h>
#include <signal.h>
#include <ctype.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <limits.h>

#define MAX_ARGS 64
#define MAX_LINE 1024
#define MAX_PROCS 1024

struct proc_info {
    pid_t pid;
    pid_t ppid;
    char name[256];
};

int is_number(const char *s) {
    for (; *s; s++) {
        if (!isdigit((unsigned char)*s)) {
            return 0;
        }
    }
    return 1;
}

int collect_processes(struct proc_info *procs, int max) {
    DIR *dir = opendir("/proc");
    if (dir == NULL) {
        perror("opendir");
        return -1;
    }

    struct dirent *entry;
    int count = 0;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type != DT_DIR)
            continue;

        char *name = entry->d_name;
        if (!is_number(name))
            continue;

        char stat_path[PATH_MAX];
        snprintf(stat_path, sizeof(stat_path), "/proc/%s/stat", name);

        FILE *fp = fopen(stat_path, "r");
        if (fp == NULL)
            continue;

        char line[1024];
        if (fgets(line, sizeof(line), fp) == NULL) {
            fclose(fp);
            continue;
        }

        char *start_paren = strchr(line, '(');
        char *end_paren = strrchr(line, ')');
        if (start_paren == NULL || end_paren == NULL) {
            fclose(fp);
            continue;
        }

        *end_paren = '\0';
        char *comm = start_paren + 1;
        char *rest = end_paren + 1;

        pid_t pid = atoi(name);

        while (*rest == ' ')
            rest++;
        char *state_end = strchr(rest, ' ');
        if (state_end == NULL) {
            fclose(fp);
            continue;
        }
        *state_end = '\0';
        rest = state_end + 1;

        while (*rest == ' ')
            rest++;
        char *ppid_end = strchr(rest, ' ');
        if (ppid_end == NULL) {
            fclose(fp);
            continue;
        }
        *ppid_end = '\0';
        pid_t ppid = atoi(rest);

        if (count < max) {
            procs[count].pid = pid;
            procs[count].ppid = ppid;
            strncpy(procs[count].name, comm, sizeof(procs[count].name) - 1);
            procs[count].name[sizeof(procs[count].name) - 1] = '\0';
            count++;
        }

        fclose(fp);
    }

    closedir(dir);
    return count;
}

void print_children(pid_t ppid, int depth, struct proc_info *procs, int count) {
    for (int i = 0; i < count; i++) {
        if (procs[i].ppid == ppid) {
            for (int j = 0; j < depth; j++)
                printf("    ");
            printf("%s (%d)\n", procs[i].name, procs[i].pid);
            print_children(procs[i].pid, depth + 1, procs, count);
        }
    }
}

void handle_tree_command(char **args) {
    if (args[1] == NULL) {
        printf("Usage: tree PID\n");
        return;
    }

    char *endptr;
    pid_t root_pid = strtol(args[1], &endptr, 10);
    if (*endptr != '\0') {
        printf("Invalid PID: %s\n", args[1]);
        return;
    }

    struct proc_info procs[MAX_PROCS];
    int count = collect_processes(procs, MAX_PROCS);
    if (count < 0)
        return;

    int found = 0;
    struct proc_info *root_proc = NULL;
    for (int i = 0; i < count; i++) {
        if (procs[i].pid == root_pid) {
            found = 1;
            root_proc = &procs[i];
            break;
        }
    }

    if (!found) {
        printf("Process with PID %d not found.\n", root_pid);
        return;
    }

    printf("%s (%d)\n", root_proc->name, root_pid);
    print_children(root_pid, 1, procs, count);
}

void sigchld_handler(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int parse_line(char *line, char **args) {
    int argc = 0;
    char *token = strtok(line, " \t\n");
    while (token != NULL && argc < MAX_ARGS - 1) {
        args[argc++] = token;
        token = strtok(NULL, " \t\n");
    }
    args[argc] = NULL;
    return argc;
}

int main() {
    char line[MAX_LINE];
    char *args[MAX_ARGS];
    int bg;

    // Configurar tratamento para finalizar processos filhos (evita zumbis)
    signal(SIGCHLD, sigchld_handler);

    // Loop principal do shell
    while (1) {
        printf("> ");
        fflush(stdout);

        if (fgets(line, MAX_LINE, stdin) == NULL) {
            printf("\nEntrada finalizada. Encerrando...\n");
            break;
        }

        // Remove a quebra de linha no final, se existir
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
            line[--len] = '\0';

        // Verifica se o comando deve ser executado em background
        bg = 0;
        if (len > 0 && line[len - 1] == '&') {
            bg = 1;
            line[--len] = '\0';
            while (len > 0 && line[len - 1] == ' ')
                line[--len] = '\0';
        }

        int argc = parse_line(line, args);
        if (argc == 0)
            continue;

        // Comando especial "tree"
        if (strcmp(args[0], "tree") == 0) {
            handle_tree_command(args);
        } else {
            pid_t pid = fork();
            if (pid == 0) {
                // Processo filho: executa o comando
                execvp(args[0], args);
                perror("execvp");
                exit(EXIT_FAILURE);
            } else if (pid < 0) {
                perror("fork");
            } else {
                // Processo pai: aguarda a finalização se não for background
                if (!bg) {
                    waitpid(pid, NULL, 0);
                } else {
                    printf("[%d] executando em background\n", pid);
                }
            }
        }
    }

    return 0;
}
