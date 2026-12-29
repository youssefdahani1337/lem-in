#include "visu.h"

void	put_cell(t_visu *visu, t_point at, char c, const char *color)
{
	t_cell	*cell;

	if (at.row < HEADER_ROWS || at.row >= visu->rows
		|| at.col < 0 || at.col >= visu->cols)
		return ;
	cell = &visu->screen[at.row * visu->cols + at.col];
	cell->c = c;
	cell->color = color;
}

static int	ft_abs(int n)
{
	if (n < 0)
		return (-n);
	return (n);
}

static void	draw_tube(t_visu *visu, t_point a, t_point b)
{
	t_point	at;
	int		steps;
	int		i;
	char	c;

	b.row -= a.row;
	b.col -= a.col;
	c = '/';
	if (ft_abs(b.row) > ft_abs(b.col) * 2)
		c = '|';
	else if (ft_abs(b.col) > ft_abs(b.row) * 2)
		c = '-';
	else if ((b.row > 0) == (b.col > 0))
		c = '\\';
	steps = ft_abs(b.row);
	if (ft_abs(b.col) > steps)
		steps = ft_abs(b.col);
	i = 0;
	while (++i < steps)
	{
		at.row = a.row + b.row * i / steps;
		at.col = a.col + b.col * i / steps;
		put_cell(visu, at, c, GREY);
	}
}

/* big farms only get a dot per room, names would hide everything */
static void	draw_room(t_visu *visu, int id, const char *color)
{
	t_room	*room;
	t_point	at;
	size_t	len;
	size_t	i;

	room = &visu->farm->rooms[id];
	at = visu->pos[id];
	put_cell(visu, at, 'o', color);
	if (visu->farm->room_count > MAX_LABELS
		&& id != visu->farm->start && id != visu->farm->end)
		return ;
	len = room->len;
	if (len > LABEL_LEN)
		len = LABEL_LEN;
	at.row++;
	at.col -= len / 2;
	i = 0;
	while (i < len)
	{
		put_cell(visu, at, room->name[i++], color);
		at.col++;
	}
}

/* the farm never changes: draw it once, then copy it for each frame */
void	draw_map(t_visu *visu)
{
	t_farm	*farm;
	int		i;

	farm = visu->farm;
	i = 0;
	while (i < visu->rows * visu->cols)
	{
		visu->screen[i].c = ' ';
		visu->screen[i++].color = WHITE;
	}
	i = -1;
	while (++i < farm->link_count)
		draw_tube(visu, visu->pos[farm->links[i].a],
			visu->pos[farm->links[i].b]);
	i = -1;
	while (++i < farm->room_count)
		draw_room(visu, i, WHITE);
	draw_room(visu, farm->start, GREEN);
	draw_room(visu, farm->end, RED);
	ft_memcpy((char *)visu->map, (char *)visu->screen,
		sizeof(t_cell) * visu->rows * visu->cols);
}
