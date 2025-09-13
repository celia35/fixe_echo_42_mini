#include "minishell.h"

static int	is_redir_token(int type)
{
	return (type == INPUT || type == TRUNC
		|| type == APPEND || type == HEREDOC);
}

static int	count_cmd_args(t_token *start)
{
	t_token	*tmp;
	int		count;

	tmp = start;
	count = 0;
	while (tmp && tmp->type != PIPE)
	{
		if (is_redir_token(tmp->type))
		{
			tmp = tmp->next;
			if (tmp)
				tmp = tmp->next;
			continue ;
		}
		if (tmp->type == CMD || tmp->type == ARG)
			count++;
		tmp = tmp->next;
	}
	return (count);
}

static void	fill_cmd_args(char **cmd, t_token *start, t_mini *mini)
{
	t_token	*tmp;
	int		i;

	tmp = start;
	i = 0;
	while (tmp && tmp->type != PIPE)
	{
		if (is_redir_token(tmp->type))
		{
			tmp = tmp->next;
			if (tmp)
				tmp = tmp->next;
			continue ;
		}
		if (tmp->type == CMD || tmp->type == ARG)
			cmd[i++] = rb_strdup(tmp->str, mini->rb);
		tmp = tmp->next;
	}
	cmd[i] = NULL;
}

char	**token_to_cmd(t_token **current, t_mini *mini)
{
	t_token	*start;
	int		count;
	char	**cmd;

	start = *current;
	count = count_cmd_args(start);
	cmd = rb_calloc(count + 1, sizeof(char *), mini->rb);
	if (!cmd)
		return (NULL);
	fill_cmd_args(cmd, start, mini);
	while (*current && (*current)->type != PIPE)
		*current = (*current)->next;
	return (cmd);
}

int	has_pipe(t_token *tokens)
{
	int	number;

	number = 0;
	while (tokens)
	{
		if (tokens->type == PIPE)
			number += 1;
		tokens = tokens->next;
	}
	return (number);
}


static void	wait_pipeline(t_mini *mini, pid_t *tab_pid)
{
	printf("[DEBUG] Entered wait_pipeline\n");
	int		status;
	int		i = 0;

	while (tab_pid[i])
	{
		waitpid(tab_pid[i], &status, 0);
		if (tab_pid[i + 1] == 0) // si dernier process
		{
			if (WIFEXITED(status))
				mini->exit_status = WEXITSTATUS(status);
			else if (WIFSIGNALED(status))
				mini->exit_status = 128 + WTERMSIG(status);
			else
				mini->exit_status = 1;
		}
		i++;
	}
	printf("Last process exited with code %d\n", mini->exit_status);
}

void	execute_pipeline(t_mini *mini)
{
	t_pipex	pipex;
	pid_t	*tab_pid;

	ft_memset(&pipex, 0, sizeof(t_pipex));
	tab_pid = rb_calloc(has_pipe(mini->first) + 2, sizeof(pid_t), mini->rb);
	pipex.infile = STDIN_FILENO;
	pipex.outfile = STDOUT_FILENO;
	if (mini->first && mini->first->type == PIPE)
		mini->first = mini->first->next;
	ft_pipex_loop(&pipex, mini->first, mini, tab_pid);
	wait_pipeline(mini, tab_pid);
}