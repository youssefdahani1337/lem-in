#include "../includes/lem_in.h"

static void	append_input(t_farm *farm, char *buf, int n)
{
	char	*new_buf;
	int		new_cap;
	int		i;

	if (farm->input_len + n + 1 > farm->input_cap)
	{
		new_cap = farm->input_cap * 2 + n + 4096;
		new_buf = (char *)malloc(new_cap);
		if (!new_buf)
			error_exit();
		if (farm->input)
		{
			i = 0;
			while (i < farm->input_len)
			{
				new_buf[i] = farm->input[i];
				i++;
			}
			free(farm->input);
		}
		farm->input = new_buf;
		farm->input_cap = new_cap;
	}
	i = 0;
	while (i < n)
	{
		farm->input[farm->input_len + i] = buf[i];
		i++;
	}
	farm->input_len += n;
	farm->input[farm->input_len] = '\0';
}

void	read_input(t_farm *farm)
{
	char	buf[4096];
	int		n;

	while ((n = read(0, buf, 4096)) > 0)
		append_input(farm, buf, n);
	if (farm->input_len == 0)
		error_exit();
}

static char	*get_line(char *start, char **end_ptr)
{
	char	*end;
	char	*line;
	int		len;

	if (!start || *start == '\0')
		return (NULL);
	end = start;
	while (*end && *end != '\n')
		end++;
	len = end - start;
	line = ft_strndup(start, len);
	if (*end == '\n')
		end++;
	*end_ptr = end;
	return (line);
}

static int	is_comment(char *line)
{
	return (line[0] == '#' && line[1] != '#');
}

static int	is_command(char *line)
{
	return (line[0] == '#' && line[1] == '#');
}

static int	is_link(char *line)
{
	int	i;

	i = 0;
	while (line[i] && line[i] != '-')
		i++;
	return (line[i] == '-' && i > 0 && line[i + 1] != '\0');
}

static int	is_room_line(char *line)
{
	int	i;

	if (!line || line[0] == '#' || line[0] == '\0')
		return (0);
	i = 0;
	while (line[i] && line[i] != ' ')
		i++;
	if (line[i] != ' ')
		return (0);
	i++;
	if (line[i] == '-' || line[i] == '+')
		i++;
	if (!ft_isdigit(line[i]))
		return (0);
	while (ft_isdigit(line[i]))
		i++;
	if (line[i] != ' ')
		return (0);
	i++;
	if (line[i] == '-' || line[i] == '+')
		i++;
	if (!ft_isdigit(line[i]))
		return (0);
	return (1);
}

static void	build_adj(t_farm *farm)
{
	int	n;
	int	i;

	n = farm->room_count;
	farm->adj = (int *)malloc(sizeof(int) * n * n);
	if (!farm->adj)
		error_exit();
	i = 0;
	while (i < n * n)
	{
		farm->adj[i] = 0;
		i++;
	}
}

static void	parse_room_line(t_farm *farm, char *line, int flag_start,
	int flag_end)
{
	char	*ptr;
	char	*name;
	int		x;
	int		y;
	int		name_len;
	t_room	*room;

	ptr = line;
	name_len = 0;
	while (ptr[name_len] && ptr[name_len] != ' ')
		name_len++;
	name = ft_strndup(ptr, name_len);
	if (name[0] == 'L' || name[0] == '#')
	{
		free(name);
		return ;
	}
	if (find_room(farm, name))
	{
		free(name);
		return ;
	}
	ptr += name_len + 1;
	x = ft_atoi(ptr);
	while (*ptr && *ptr != ' ')
		ptr++;
	ptr++;
	y = ft_atoi(ptr);
	add_room(farm, name, x, y);
	room = find_room(farm, name);
	if (flag_start)
	{
		room->is_start = 1;
		farm->start = room->index;
	}
	if (flag_end)
	{
		room->is_end = 1;
		farm->end = room->index;
	}
	free(name);
}

static void	parse_link_line(t_farm *farm, char *line)
{
	char	*dash;
	char	*name1;
	char	*name2;
	int		from;
	int		to;
	int		len1;

	dash = ft_strchr(line, '-');
	if (!dash)
		return ;
	len1 = dash - line;
	name1 = ft_strndup(line, len1);
	name2 = ft_strdup(dash + 1);
	from = get_room_index(farm, name1);
	to = get_room_index(farm, name2);
	if (from != -1 && to != -1)
		add_link(farm, from, to);
	free(name1);
	free(name2);
}

void	print_input(t_farm *farm)
{
	int	i;

	i = 0;
	while (i < farm->input_len)
	{
		ft_putchar(farm->input[i]);
		i++;
	}
	ft_putchar('\n');
}

void	parse_input(t_farm *farm)
{
	char	*ptr;
	char	*next;
	char	*line;
	int		flag_start;
	int		flag_end;
	int		ant_parsed;
	int		phase;

	ptr = farm->input;
	flag_start = 0;
	flag_end = 0;
	ant_parsed = 0;
	phase = 0;
	while (ptr && *ptr)
	{
		line = get_line(ptr, &next);
		if (!line)
			break ;
		if (line[0] == '\0')
		{
			free(line);
			ptr = next;
			continue ;
		}
		if (!ant_parsed)
		{
			if (ft_isdigit(line[0]))
			{
				farm->ant_count = ft_atoi(line);
				if (farm->ant_count <= 0)
				{
					free(line);
					error_exit();
				}
				ant_parsed = 1;
				phase = 1;
			}
			free(line);
			ptr = next;
			continue ;
		}
		if (is_command(line))
		{
			if (ft_strcmp(line, "##start") == 0)
				flag_start = 1;
			else if (ft_strcmp(line, "##end") == 0)
				flag_end = 1;
			free(line);
			ptr = next;
			continue ;
		}
		if (is_comment(line))
		{
			free(line);
			ptr = next;
			continue ;
		}
		if (phase == 1)
		{
			if (is_room_line(line))
			{
				parse_room_line(farm, line, flag_start, flag_end);
				flag_start = 0;
				flag_end = 0;
			}
			else if (is_link(line))
			{
				if (farm->adj == NULL)
					build_adj(farm);
				parse_link_line(farm, line);
			}
		}
		free(line);
		ptr = next;
	}
	if (farm->adj == NULL && farm->room_count > 0)
		build_adj(farm);
	if (farm->ant_count <= 0 || farm->start == -1 || farm->end == -1
		|| farm->room_count == 0)
		error_exit();
}
