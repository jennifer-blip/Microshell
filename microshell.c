#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>

int tmp_fd;

int ft_strlen(char *str)
{
    int i;

    i = 0;
    if (!str)
        return (i);
    while (str[i])
        i++;
    return (i);
}

void    print_error(char *str)
{
    if (!str)
        return ;
    write (2, str, ft_strlen(str));
}

int exec_cd(char **cmd, int idx)
{
    int ret;

    if (!cmd || idx != 2)
        return (print_error("error: cd: bad arguments\n"), -1);
    ret = chdir(cmd[1]);
    if (ret == -1)
    {
        print_error("error: cd: cannot change directory to ");
        print_error(cmd[1]);
        print_error("\n");
    }
    return (ret);
}

int exec_command(char **cmd, int idx, char **envp)
{
    int pipe_fd[2];
    int is_pipe;
    int pid;
    int status;

    is_pipe = (cmd[idx] && strcmp(cmd[idx], "|") == 0);
    if (is_pipe)
    {
        if (pipe(pipe_fd) == -1)
        {
            print_error("error : fatal\n");
            exit (1);
        }
    }
    pid = fork();
    if (pid == -1)
    {
        print_error("error : fatal\n");
        exit (1);
    }
    if (pid == 0)
    {
        cmd[idx] = NULL;
        if (dup2(tmp_fd, STDIN_FILENO) == -1)
        {
            print_error("error : fatal\n");
            close (tmp_fd);
            exit (1);
        }
        close (tmp_fd);
        if (is_pipe)
        {
            if (dup2(pipe_fd[1], STDOUT_FILENO) == -1)
            {
                print_error("error : fatal\n");
                exit (1);
            }
            close (pipe_fd[0]);
            close (pipe_fd[1]);
        }
        execve(cmd[0], cmd, envp);
        print_error("error : cannot execute ");
        print_error(cmd[0]);
        print_error("\n");
        exit(1);
    }
    if (waitpid(pid, &status, 0) == -1)
        return (print_error("error : fatal\n"), 1);
    if (is_pipe)
    {
        close (pipe_fd[1]);
        close (tmp_fd);
        tmp_fd = dup(pipe_fd[0]);
        close (pipe_fd[0]);
    }
    if (WIFEXITED(status))
        return (WEXITSTATUS(status));
    return (1);
}

int main(int argc, char **argv, char **envp)
{
    int ret = 0;
    int i = 1; // On commence à 1 pour sauter le nom du programme
    tmp_fd = dup(STDIN_FILENO);

    while (i < argc)
    {
        int j = i;
        while (j < argc && strcmp(argv[j], "|") != 0 && strcmp(argv[j], ";") != 0)
            j++;

        if (strcmp(argv[i], "cd") == 0)
            ret = exec_cd(&argv[i], j - i);
        else if (j > i)
            ret = exec_command(&argv[i], j - i, envp);

        i = j + 1;
    }

    if (dup2(tmp_fd, STDIN_FILENO) == -1)
        print_error("error : fatal\n");
    close(tmp_fd);
    return (ret);
}

