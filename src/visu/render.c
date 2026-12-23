#include "visu.h"

static const char	*ant_color(int ant)
{
	static const char	*colors[6] = {"\x1b[1;93m", "\x1b[1;96m",
		"\x1b[1;95m", "\x1b[1;94m", "\x1b[1;92m", "\x1b[1;91m"};

	return (colors[ant % 6]);
}

/* ants waiting in start or already in end are only counted in the header */
static void	draw_ants(t_visu *visu, int frame)
{
	t_point	from;
	t_point	to;
	int		ant;

	ant = 0;
	while (++ant <= visu->farm->ants)
	{
		if (visu->from[ant] == visu->to[ant]
			&& (visu->to[ant] == visu->farm->start
				|| visu->to[ant] == visu->farm->end))
			continue ;
		from = visu->pos[visu->from[ant]];
		to = visu->pos[visu->to[ant]];
		from.row += (to.row - from.row) * frame / FRAMES;
		from.col += (to.col - from.col) * frame / FRAMES;
		put_cell(visu, from, '@', ant_color(ant));
	}
}

static void	print_header(t_visu *visu)
{
	t_farm	*farm;

	farm = visu->farm;
	out_str(farm, "\x1b[H" RESET " visu-hex | turn ");
	out_nbr(farm, visu->turn);
	out_str(farm, "/");
	out_nbr(farm, visu->turns);
	out_str(farm, " | arrived ");
	out_nbr(farm, visu->arrived);
	out_str(farm, "/");
	out_nbr(farm, farm->ants);
	out_str(farm, " | rooms ");
	out_nbr(farm, farm->room_count);
	out_str(farm, "\x1b[K\x1b[2;1H " GREEN "start " RED "end ");
	out_str(farm, "\x1b[1;93m@ ant" GREY " (Ctrl+C to quit)\x1b[K");
}

/* one buffered write per frame, colors are sent only when they change */
static void	print_screen(t_visu *visu)
{
	const char	*color;
	t_cell		*cell;
	int			row;
	int			col;

	color = NULL;
	row = HEADER_ROWS;
	while (row < visu->rows)
	{
		out_str(visu->farm, "\x1b[");
		out_nbr(visu->farm, row + 1);
		out_str(visu->farm, ";1H");
		col = 0;
		while (col < visu->cols)
		{
			cell = &visu->screen[row * visu->cols + col];
			if (cell->color != color)
				out_str(visu->farm, cell->color);
			color = cell->color;
			out_write(visu->farm, &cell->c, 1);
			col++;
		}
		row++;
	}
}

/* the arrival of the ants is counted on the last frame of the turn */
void	render(t_visu *visu, int frame)
{
	int	ant;

	if (frame == FRAMES)
	{
		visu->arrived = 0;
		ant = 0;
		while (++ant <= visu->farm->ants)
			visu->arrived += (visu->to[ant] == visu->farm->end);
	}
	ft_memcpy((char *)visu->screen, (char *)visu->map,
		sizeof(t_cell) * visu->rows * visu->cols);
	draw_ants(visu, frame);
	print_header(visu);
	print_screen(visu);
	out_flush(visu->farm);
}
