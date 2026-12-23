#include "../includes/lem_in.h"

t_farm	*init_farm(void)
{
	t_farm	*farm;

	farm = (t_farm *)malloc(sizeof(t_farm));
	if (!farm)
		error_exit();
	farm->rooms = NULL;
	farm->room_count = 0;
	farm->adj = NULL;
	farm->ant_count = 0;
	farm->start = -1;
	farm->end = -1;
	farm->input = NULL;
	farm->input_len = 0;
	farm->input_cap = 0;
	farm->paths = NULL;
	farm->path_count = 0;
	return (farm);
}

void	free_path_list(t_path *paths)
{
	t_path	*tmp;

	while (paths)
	{
		tmp = paths->next;
		free(paths->rooms);
		free(paths);
		paths = tmp;
	}
}

void	free_rooms(t_room *rooms)
{
	t_room	*tmp;

	while (rooms)
	{
		tmp = rooms->next;
		free(rooms->name);
		free(rooms);
		rooms = tmp;
	}
}

void	free_farm(t_farm *farm)
{
	if (!farm)
		return ;
	free_rooms(farm->rooms);
	if (farm->adj)
		free(farm->adj);
	free_path_list(farm->paths);
	if (farm->input)
		free(farm->input);
	free(farm);
}

void	add_room(t_farm *farm, char *name, int x, int y)
{
	t_room	*room;
	t_room	*cur;

	room = (t_room *)malloc(sizeof(t_room));
	if (!room)
		error_exit();
	room->name = ft_strdup(name);
	room->x = x;
	room->y = y;
	room->is_start = 0;
	room->is_end = 0;
	room->index = farm->room_count;
	room->next = NULL;
	farm->room_count++;
	if (!farm->rooms)
	{
		farm->rooms = room;
		return ;
	}
	cur = farm->rooms;
	while (cur->next)
		cur = cur->next;
	cur->next = room;
}

t_room	*find_room(t_farm *farm, char *name)
{
	t_room	*cur;

	cur = farm->rooms;
	while (cur)
	{
		if (ft_strcmp(cur->name, name) == 0)
			return (cur);
		cur = cur->next;
	}
	return (NULL);
}

int		get_room_index(t_farm *farm, char *name)
{
	t_room	*r;

	r = find_room(farm, name);
	if (!r)
		return (-1);
	return (r->index);
}

void	add_link(t_farm *farm, int from, int to)
{
	int	n;

	if (!farm->adj || from < 0 || to < 0
		|| from >= farm->room_count || to >= farm->room_count)
		return ;
	n = farm->room_count;
	farm->adj[from * n + to] = 1;
	farm->adj[to * n + from] = 1;
}
