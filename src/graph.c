#include "lem_in.h"

static void	push_edge(t_graph *graph, int from, t_edge edge)
{
	edge.next = graph->head[from];
	graph->edges[graph->edge_count] = edge;
	graph->head[from] = graph->edge_count++;
}

/* capacity 1 from -> to, plus its reverse edge used to undo the flow */
static void	add_edge(t_graph *graph, int from, int to, int cost)
{
	t_edge	edge;

	edge.next = -1;
	edge.to = to;
	edge.cap = 1;
	edge.cost = cost;
	push_edge(graph, from, edge);
	edge.to = from;
	edge.cap = 0;
	edge.cost = -cost;
	push_edge(graph, to, edge);
}

/* one way of a tube: nobody goes back to start or leaves end */
static void	add_tube(t_farm *farm, int a, int b)
{
	if (a != b && b != farm->start && a != farm->end)
		add_edge(&farm->graph, 2 * a + 1, 2 * b, 1);
}

static void	alloc_graph(t_farm *farm)
{
	t_graph	*graph;
	int		i;

	graph = &farm->graph;
	graph->nodes = 2 * farm->room_count;
	graph->edges = ft_alloc(farm, 2 * (size_t)farm->room_count
			+ 4 * (size_t)farm->link_count, sizeof(t_edge));
	graph->head = ft_alloc(farm, graph->nodes, sizeof(int));
	graph->dist = ft_alloc(farm, graph->nodes, sizeof(int));
	graph->prev = ft_alloc(farm, graph->nodes, sizeof(int));
	graph->queue = ft_alloc(farm, graph->nodes, sizeof(int));
	graph->queued = ft_alloc(farm, graph->nodes, sizeof(char));
	i = 0;
	while (i < graph->nodes)
		graph->head[i++] = -1;
}

/* the in -> out edge of capacity 1 is what allows one ant per room */
void	build_graph(t_farm *farm)
{
	int	i;

	alloc_graph(farm);
	i = 0;
	while (i < farm->room_count)
	{
		if (i != farm->start && i != farm->end)
			add_edge(&farm->graph, 2 * i, 2 * i + 1, 0);
		i++;
	}
	i = 0;
	while (i < farm->link_count)
	{
		add_tube(farm, farm->links[i].a, farm->links[i].b);
		add_tube(farm, farm->links[i].b, farm->links[i].a);
		i++;
	}
}
