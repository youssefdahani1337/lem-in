#include "lem_in.h"

/* even edges are real tubes; a used one has no capacity left */
static int	next_used(t_graph *graph, int e)
{
	while (e >= 0 && (e % 2 == 1 || graph->edges[e].cap > 0))
		e = graph->edges[e].next;
	return (e);
}

/* the queue is not needed anymore: use it to hold the rooms of the path */
static void	fill_path(t_farm *farm, t_path *path, int e)
{
	int	*rooms;
	int	i;

	rooms = farm->graph.queue;
	path->len = 0;
	while (e >= 0)
	{
		rooms[++path->len] = farm->graph.edges[e].to / 2;
		if (rooms[path->len] == farm->end)
			break ;
		e = next_used(&farm->graph,
				farm->graph.head[2 * rooms[path->len] + 1]);
	}
	path->rooms = ft_alloc(farm, path->len + 1, sizeof(int));
	path->ants = ft_alloc(farm, path->len, sizeof(int));
	i = 0;
	while (++i <= path->len)
		path->rooms[i] = rooms[i];
}

/* shortest first, so that the first ants take the shortest paths */
static void	sort_paths(t_farm *farm)
{
	t_path	path;
	int		i;
	int		j;

	i = 1;
	while (i < farm->path_count)
	{
		path = farm->paths[i];
		j = i;
		while (j > 0 && farm->paths[j - 1].len > path.len)
		{
			farm->paths[j] = farm->paths[j - 1];
			j--;
		}
		farm->paths[j] = path;
		i++;
	}
}

void	extract_paths(t_farm *farm)
{
	int	e;
	int	i;

	farm->paths = ft_alloc(farm, farm->path_count, sizeof(t_path));
	e = next_used(&farm->graph, farm->graph.head[2 * farm->start + 1]);
	i = 0;
	while (e >= 0 && i < farm->path_count)
	{
		fill_path(farm, &farm->paths[i], e);
		e = next_used(&farm->graph, farm->graph.edges[e].next);
		i++;
	}
	sort_paths(farm);
}
