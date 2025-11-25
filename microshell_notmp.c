#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
# include <string.h>
# include <stdio.h>

int	print_error(const char *msg)
{
	write(2, msg, strlen(msg));
	return (1);
}

int	exec_cd(char **args, int count)
{
	if (count != 2)
		return (print_error("error: cd : bad arguments\n"));
	if (chdir(args[1]) == -1)
	{
		print_error("error : cd : cannot change dir to "), print_error(args[1]), print_error("\n");
		return (1);
	}
	return (0);
}

void	set_pipe(int is_pipe, int *fd, int end)
{
	if (is_pipe && (dup2(fd[end], end) == -1 || close(fd[0]) == -1 || close(fd[1]) == -1))
		print_error("error: fatal\n"), exit(1);
}

int	exec_command(char **args, int count, char **envp)	
{
	int	pipe_fd[2];
	int pid;
	int	is_pipe;
	int status;

	is_pipe = args[count] && strcmp(args[count], "|") == 0;
	if (is_pipe && pipe(pipe_fd) == -1)
		return (print_error("error: fatal\n"));
	pid = fork();
	if (pid == -1)
		return (print_error("error: fatal\n"));
	if (pid == 0)
	{
		args[count] = NULL; /*coup ela commande avant "|" ou ";"*/
		set_pipe(is_pipe, pipe_fd, 1);
		execve(args[0], args, envp);
		print_error("error: cannot execute "), print_error(args[0]), print_error("\n"), exit(1);
	}
	if (waitpid(pid, &status, 0) == -1)
		return (print_error("error: fatal\n"));
	set_pipe(is_pipe, pipe_fd, 0);
	if (WIFEXITED(status))
		return (WEXITSTATUS (status));
	return (1);
}

int	main (int argc, char **argv, char **envp)
{
	int	i = 0;
	int	ret = 0;

	(void)argc;
	while (argv[i] && argv[++i])
	{
		argv = argv + i;
		i = 0;
		while (argv[i] && strcmp(argv[i], "|") && strcmp(argv[i], ";"))
			i++;
		if (!strcmp(argv[0], "cd"))
			ret = exec_cd (argv, i);
		else if (i > 0)
			ret = exec_command(argv, i, envp);
	}
	return (ret);
}
