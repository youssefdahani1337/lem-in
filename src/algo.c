#include "../includes/lem_in.h"

/* Flat matrix access macros */
#define ADJ(m, n, i, j)  ((m)[(i) * (n) + (j)])

static int	*alloc_flat(int n)
{
	int	*m;
	int	i;

	m = (int *)malloc(sizeof(int) * n * n);
	if (!m)
		error_exit();
	i = 0;
	while (i < n * n)
	{
		m[i] = 0;
		i++;
	}
	return (m);
}

static int	bfs_aug(int *res, int n, int src, int sink, int *parent)
{
	int	*visited;
	int	*queue;
	int	front;
	int	rear;
	int	u;
	int	v;
	int	i;

	visited = (int *)malloc(sizeof(int) * n);
	queue = (int *)malloc(sizeof(int) * n);
	if (!visited || !queue)
		error_exit();
	i = 0;
	while (i < n)
	{
		visited[i] = 0;
		parent[i] = -1;
		i++;
	}
	front = 0;
	rear = 0;
	queue[rear++] = src;
	visited[src] = 1;
	while (front < rear)
	{
		u = queue[front++];
		v = 0;
		while (v < n)
		{
			if (!visited[v] && ADJ(res, n, u, v) > 0)
			{
				parent[v] = u;
				visited[v] = 1;
				if (v == sink)
				{
					free(visited);
					free(queue);
					return (1);
				}
				queue[rear++] = v;
			}
			v++;
		}
	}
	free(visited);
	free(queue);
	return (0);
}

int	bfs(t_farm *farm, int *parent)
{
	return (bfs_aug(farm->adj, farm->room_count,
		farm->start, farm->end, parent));
}

static void	add_path(t_farm *farm, int *rooms, int len)
{
	t_path	*path;
	t_path	*cur;
	int		i;

	path = (t_path *)malloc(sizeof(t_path));
	if (!path)
		error_exit();
	path->rooms = (int *)malloc(sizeof(int) * len);
	if (!path->rooms)
		error_exit();
	i = 0;
	while (i < len)
	{
		path->rooms[i] = rooms[i];
		i++;
	}
	path->len = len;
	path->next = NULL;
	farm->path_count++;
	if (!farm->paths)
	{
		farm->paths = path;
		return ;
	}
	cur = farm->paths;
	while (cur->next)
		cur = cur->next;
	cur->next = path;
}

static void	cancel_counterflows(int *flow, int n)
{
	int	i;
	int	j;
	int	cancel;

	i = 0;
	while (i < n)
	{
		j = i + 1;
		while (j < n)
		{
			if (ADJ(flow, n, i, j) > 0 && ADJ(flow, n, j, i) > 0)
			{
				cancel = ADJ(flow, n, i, j) < ADJ(flow, n, j, i)
					? ADJ(flow, n, i, j) : ADJ(flow, n, j, i);
				ADJ(flow, n, i, j) -= cancel;
				ADJ(flow, n, j, i) -= cancel;
			}
			j++;
		}
		i++;
	}
}

static int	extract_simple_path(int *flow, int n, int src, int sink,
	int *path_buf)
{
	int	*visited;
	int	cur;
	int	len;
	int	v;
	int	i;
	int	found;

	visited = (int *)malloc(sizeof(int) * n);
	if (!visited)
		error_exit();
	i = 0;
	while (i < n)
	{
		visited[i] = 0;
		i++;
	}
	cur = src;
	len = 0;
	path_buf[len++] = cur;
	visited[cur] = 1;
	while (cur != sink)
	{
		found = -1;
		v = 0;
		while (v < n)
		{
			if (!visited[v] && ADJ(flow, n, cur, v) > 0)
			{
				found = v;
				break ;
			}
			v++;
		}
		if (found == -1)
		{
			free(visited);
			return (0);
		}
		ADJ(flow, n, cur, found)--;
		cur = found;
		path_buf[len++] = cur;
		visited[cur] = 1;
	}
	free(visited);
	return (len);
}

void	find_paths(t_farm *farm)
{
	int		n;
	int		*residual;
	int		*flow;
	int		*parent;
	int		*path_buf;
	int		i;
	int		u;
	int		v;
	int		path_len;

	n = farm->room_count;

	/* Copy adj to residual (flat) */
	residual = alloc_flat(n);
	i = 0;
	while (i < n * n)
	{
		residual[i] = farm->adj[i];
		i++;
	}

	flow = alloc_flat(n);

	parent = (int *)malloc(sizeof(int) * n);
	path_buf = (int *)malloc(sizeof(int) * (n + 2));
	if (!parent || !path_buf)
		error_exit();

	/* Edmonds-Karp max flow */
	while (bfs_aug(residual, n, farm->start, farm->end, parent))
	{
		v = farm->end;
		while (v != farm->start)
		{
			u = parent[v];
			ADJ(residual, n, u, v) -= 1;
			ADJ(residual, n, v, u) += 1;
			if (ADJ(farm->adj, n, u, v) > 0)
				ADJ(flow, n, u, v) += 1;
			else
				ADJ(flow, n, v, u) -= 1;
			v = u;
		}
	}

	free(residual);
	free(parent);

	cancel_counterflows(flow, n);

	while (1)
	{
		path_len = extract_simple_path(flow, n, farm->start, farm->end,
			path_buf);
		if (path_len == 0)
			break ;
		add_path(farm, path_buf, path_len);
	}

	free(flow);
	free(path_buf);

	if (farm->path_count == 0)
		error_exit();
}
