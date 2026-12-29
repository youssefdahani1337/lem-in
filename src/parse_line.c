#include "lem_in.h"

/* comments and unknown commands are accepted and ignored */
int	parse_command(t_farm *farm, char *line, size_t len)
{
	if (len == 7 && ft_same(line, "##start", 7))
		farm->next_is_start = 1;
	else if (len == 5 && ft_same(line, "##end", 5))
		farm->next_is_end = 1;
	return (1);
}

int	parse_ants(t_farm *farm, char *line, size_t len)
{
	if (farm->next_is_start || farm->next_is_end || !ft_isdigit(line[0]))
		return (0);
	if (!parse_int(line, len, &farm->ants) || farm->ants == 0)
		return (0);
	farm->phase = 1;
	return (1);
}

/* a room cannot be both start and end, and each can only be set once */
static int	set_role(t_farm *farm, int room)
{
	if (farm->next_is_start && (farm->next_is_end || farm->start >= 0))
		return (0);
	if (farm->next_is_end && farm->end >= 0)
		return (0);
	if (farm->next_is_start)
		farm->start = room;
	if (farm->next_is_end)
		farm->end = room;
	farm->next_is_start = 0;
	farm->next_is_end = 0;
	return (1);
}

int	parse_room(t_farm *farm, char *line, size_t len)
{
	size_t	i;
	size_t	j;
	t_room	room;

	i = 0;
	while (i < len && line[i] != ' ')
		i++;
	j = i + 1;
	while (j < len && line[j] != ' ')
		j++;
	if (i == 0 || j >= len || line[0] == 'L')
		return (0);
	if (!parse_int(line + i + 1, j - i - 1, &room.x)
		|| !parse_int(line + j + 1, len - j - 1, &room.y)
		|| find_room(farm, line, i) >= 0
		|| !set_role(farm, farm->room_count))
		return (0);
	room.name = line;
	room.len = i;
	farm->rooms[farm->room_count] = room;
	return (add_room(farm, line, i));
}

/* names may contain '-': keep the first split where both rooms exist */
int	parse_link(t_farm *farm, char *line, size_t len)
{
	size_t	i;
	t_link	link;

	if (farm->next_is_start || farm->next_is_end)
		return (0);
	i = 0;
	while (i < len)
	{
		if (line[i] == '-')
		{
			link.a = find_room(farm, line, i);
			link.b = find_room(farm, line + i + 1, len - i - 1);
			if (link.a >= 0 && link.b >= 0)
			{
				farm->links[farm->link_count++] = link;
				farm->phase = 2;
				return (1);
			}
		}
		i++;
	}
	return (0);
}
