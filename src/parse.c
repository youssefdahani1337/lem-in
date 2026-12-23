#include "lem_in.h"

/* returns 0 when the line is empty or non compliant */
static int	parse_line(t_farm *farm, char *line, size_t len)
{
	if (len == 0)
		return (0);
	if (line[0] == '#')
		return (parse_command(farm, line, len));
	if (farm->phase == 0)
		return (parse_ants(farm, line, len));
	if (farm->phase == 1 && parse_room(farm, line, len))
		return (1);
	return (parse_link(farm, line, len));
}

/* is there a tube going straight from start to end? */
static int	is_direct(t_farm *farm)
{
	t_link	*link;
	int		i;

	i = 0;
	while (i < farm->link_count)
	{
		link = &farm->links[i++];
		if ((link->a == farm->start && link->b == farm->end)
			|| (link->a == farm->end && link->b == farm->start))
			return (1);
	}
	return (0);
}

/* the first bad line stops the reading: what was read before is kept */
void	parse_input(t_farm *farm)
{
	size_t	pos;
	size_t	end;

	init_rooms(farm);
	pos = 0;
	while (pos < farm->input_len)
	{
		end = pos;
		while (end < farm->input_len && farm->input[end] != '\n')
			end++;
		if (!parse_line(farm, farm->input + pos, end - pos))
			break ;
		pos = end + (end < farm->input_len);
	}
	farm->parsed = pos;
	if (farm->ants <= 0 || farm->start < 0 || farm->end < 0
		|| farm->link_count == 0)
		error_exit(farm);
	farm->direct = is_direct(farm);
}
