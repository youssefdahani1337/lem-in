#include "lem_in.h"

static void	reset_search(t_graph *graph, int source)
{
	int	i;

	i = 0;
	while (i < graph->nodes)
		graph->dist[i++] = INT_LIMIT;
	graph->dist[source] = 0;
	graph->queue[0] = source;
	graph->queued[source] = 1;
}

/* relax the edges leaving node, returns the new end of the queue */
static int	relax(t_graph *graph, int node, int back)
{
	t_edge	*edge;
	int		e;

	e = graph->head[node];
	while (e >= 0)
	{
		edge = &graph->edges[e];
		if (edge->cap && graph->dist[node] + edge->cost < graph->dist[edge->to])
		{
			graph->dist[edge->to] = graph->dist[node] + edge->cost;
			graph->prev[edge->to] = e;
			if (!graph->queued[edge->to])
			{
				graph->queued[edge->to] = 1;
				graph->queue[back] = edge->to;
				back = (back + 1) % graph->nodes;
			}
		}
		e = edge->next;
	}
	return (back);
}

/* Bellman-Ford with a queue: undoing a tube costs -1, so BFS is not enough */
static int	shortest_path(t_farm *farm)
{
	t_graph	*graph;
	int		front;
	int		back;
	int		node;

	graph = &farm->graph;
	reset_search(graph, 2 * farm->start + 1);
	front = 0;
	back = 1 % graph->nodes;
	node = 2 * farm->start + 1;
	while (graph->queued[node])
	{
		graph->queued[node] = 0;
		back = relax(graph, node, back);
		front = (front + 1) % graph->nodes;
		node = graph->queue[front];
	}
	return (graph->dist[2 * farm->end]);
}

static void	push_flow(t_farm *farm)
{
	t_graph	*graph;
	int		node;
	int		e;

	graph = &farm->graph;
	node = 2 * farm->end;
	while (node != 2 * farm->start + 1)
	{
		e = graph->prev[node];
		graph->edges[e].cap--;
		graph->edges[e ^ 1].cap++;
		node = graph->edges[e ^ 1].to;
	}
	farm->path_count++;
}

/*
** Each round adds one path at the lowest cost. With k paths of total length
** sum, n ants need ceil((n + sum) / k) - 1 turns. Costs never decrease, so
** once a new path is longer than that, no later one can help either.
*/
void	find_paths(t_farm *farm)
{
	long	sum;
	int		len;

	if (farm->direct)
		return ;
	build_graph(farm);
	sum = 0;
	farm->turns = INT_LIMIT - 1;
	while (farm->path_count < farm->ants)
	{
		len = shortest_path(farm);
		if (len > farm->turns)
			break ;
		push_flow(farm);
		sum += len;
		farm->turns = (farm->ants + sum - 1) / farm->path_count;
	}
	if (farm->path_count == 0)
		error_exit(farm);
	extract_paths(farm);
}
