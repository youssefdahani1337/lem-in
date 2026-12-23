#include "visu.h"

static void	screen_size(t_visu *visu)
{
	struct winsize	size;

	visu->rows = 40;
	visu->cols = 120;
	if (ioctl(1, TIOCGWINSZ, &size) == 0 && size.ws_row > 0 && size.ws_col > 0)
	{
		visu->rows = size.ws_row - 1;
		visu->cols = size.ws_col;
	}
	if (visu->rows < HEADER_ROWS + 5)
		visu->rows = HEADER_ROWS + 5;
	if (visu->cols < 20)
		visu->cols = 20;
}

static void	find_bounds(t_farm *farm, t_room *min, t_room *max)
{
	int	i;

	*min = farm->rooms[0];
	*max = farm->rooms[0];
	i = 1;
	while (i < farm->room_count)
	{
		if (farm->rooms[i].x < min->x)
			min->x = farm->rooms[i].x;
		if (farm->rooms[i].x > max->x)
			max->x = farm->rooms[i].x;
		if (farm->rooms[i].y < min->y)
			min->y = farm->rooms[i].y;
		if (farm->rooms[i].y > max->y)
			max->y = farm->rooms[i].y;
		i++;
	}
}

/* scale the coordinates of the rooms to the size of the terminal */
static void	place_rooms(t_visu *visu)
{
	t_room	min;
	t_room	max;
	long	width;
	long	height;
	int		i;

	find_bounds(visu->farm, &min, &max);
	width = (long)max.x - min.x;
	height = (long)max.y - min.y;
	i = 0;
	while (i < visu->farm->room_count)
	{
		visu->pos[i].row = (HEADER_ROWS + visu->rows) / 2;
		visu->pos[i].col = visu->cols / 2;
		if (height > 0)
			visu->pos[i].row = HEADER_ROWS + 1 + ((long)visu->farm->rooms[i].y
					- min.y) * (visu->rows - HEADER_ROWS - 3) / height;
		if (width > 0)
			visu->pos[i].col = 5 + ((long)visu->farm->rooms[i].x
					- min.x) * (visu->cols - 11) / width;
		i++;
	}
}

void	setup_visu(t_visu *visu, t_farm *farm)
{
	int	i;

	visu->farm = farm;
	visu->turn = 0;
	visu->arrived = 0;
	visu->cursor = farm->parsed;
	visu->turns = count_turns(farm);
	screen_size(visu);
	visu->map = ft_alloc(farm, visu->rows * visu->cols, sizeof(t_cell));
	visu->screen = ft_alloc(farm, visu->rows * visu->cols, sizeof(t_cell));
	visu->pos = ft_alloc(farm, farm->room_count, sizeof(t_point));
	visu->from = ft_alloc(farm, (size_t)farm->ants + 1, sizeof(int));
	visu->to = ft_alloc(farm, (size_t)farm->ants + 1, sizeof(int));
	i = 0;
	while (i < farm->ants)
	{
		visu->from[++i] = farm->start;
		visu->to[i] = farm->start;
	}
	place_rooms(visu);
	draw_map(visu);
}

void	free_visu(t_visu *visu)
{
	free(visu->map);
	free(visu->screen);
	free(visu->pos);
	free(visu->from);
	free(visu->to);
}
