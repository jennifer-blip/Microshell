#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <string.h>
#include <stdio.h>

int tmp_fd; // sauvegarde du stdin original

// Affiche un message d'erreur sur stderr
int print_error(const char *msg)
{
	write(2, msg, strlen(msg));
	return (1);
}

// Commande interne "cd"
int exec_cd(char **args, int count)
{
	if (count != 2)
		return (print_error("error: cd: bad arguments\n"));
	if (chdir(args[1]) == -1)
	{
		print_error("error: cd: cannot change dir to ");
		print_error(args[1]);
		print_error("\n");
		return (1);
	}
	return (0);
}

// Exécute une commande avec ou sans pipe
int exec_command(char **args, int count, char **envp)
{
	int pipe_fd[2];
	int is_pipe;
	int pid;
	int status;

	is_pipe = (args[count] && strcmp(args[count], "|") == 0);

	// Si la commande est suivie d’un pipe, on le crée
	if (is_pipe)
	{
		if (pipe(pipe_fd) == -1)
			return (print_error("error: fatal\n"));
	}

	pid = fork();
	if (pid == -1)
		return (print_error("error: fatal\n"));

	// --- Processus enfant ---
	if (pid == 0)
	{
		args[count] = NULL; // coupe la commande avant | ou ;

		// Redirige l'entrée standard depuis tmp_fd
		if (dup2(tmp_fd, STDIN_FILENO) == -1)
			return (print_error("error: fatal\n"));
		close(tmp_fd);

		// Si on a un pipe, rediriger la sortie vers pipe_fd[1]
		if (is_pipe)
		{
			if (dup2(pipe_fd[1], STDOUT_FILENO) == -1)
				return (print_error("error: fatal\n"));
			close(pipe_fd[0]);
			close(pipe_fd[1]);
		}

		execve(args[0], args, envp);
		print_error("error: cannot execute ");
		print_error(args[0]);
		print_error("\n");
		exit(1);
	}

	// --- Processus parent ---
	if (waitpid(pid, &status, 0) == -1)
		return (print_error("error: fatal\n"));

	// Si c’était un pipe, la prochaine commande doit lire son entrée
	if (is_pipe)
	{
		close(pipe_fd[1]);   // on ferme le côté écriture
		close(tmp_fd);       // on ferme l’ancien stdin sauvegardé
		tmp_fd = pipe_fd[0]; // on garde le côté lecture pour la commande suivante
	}
	else
	{
		// Sinon, on restaure le stdin d’origine
		close(tmp_fd);
		tmp_fd = dup(STDIN_FILENO);
	}

	if (WIFEXITED(status))
		return (WEXITSTATUS(status));
	return (1);
}

// Programme principal
int main(int argc, char **argv, char **envp)
{
	int i = 0;
	int ret = 0;

	(void)argc;
	tmp_fd = dup(STDIN_FILENO); // on sauvegarde l’entrée standard

	while (argv[i] && argv[++i])
	{
		argv = argv + i; // avancer dans argv après un ; ou une commande précédente
		i = 0;

		// Cherche le prochain séparateur | ou ;
		while (argv[i] && strcmp(argv[i], "|") && strcmp(argv[i], ";"))
			i++;

		// Si la commande est "cd"
		if (strcmp(argv[0], "cd") == 0)
			ret = exec_cd(argv, i);
		else if (i > 0)
			ret = exec_command(argv, i, envp);
	}

	// Restaure le stdin original à la fin
	if (dup2(STDIN_FILENO, tmp_fd) == -1)
		print_error("error: fatal\n");

	return (ret);
}
