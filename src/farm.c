#include "lem_in.h"

t_farm	*init_farm(void)
{
	t_farm	*farm;

	farm = ft_alloc(NULL, 1, sizeof(t_farm));
	farm->start = -1;
	farm->end = -1;
	return (farm);
}

static void	free_graph(t_graph *graph)
{
	free(graph->edges);
	free(graph->head);
	free(graph->dist);
	free(graph->prev);
	free(graph->queue);
	free(graph->queued);
}

void	free_farm(t_farm *farm)
{
	int	i;

	if (!farm)
		return ;
	i = 0;
	while (farm->paths && i < farm->path_count)
	{
		free(farm->paths[i].rooms);
		free(farm->paths[i].ants);
		i++;
	}
	free(farm->paths);
	free_graph(&farm->graph);
	free(farm->input);
	free(farm->rooms);
	free(farm->links);
	free(farm->table);
	free(farm);
}

void	error_exit(t_farm *farm)
{
	free_farm(farm);
	if (write(1, "ERROR\n", 6) < 0)
		exit(2);
	exit(1);
}
