#ifndef VISU_H
# define VISU_H

# include <signal.h>
# include <sys/ioctl.h>
# include <time.h>
# include "lem_in.h"

# define HEADER_ROWS 3
# define FRAMES 6
# define FRAME_MS 50
# define LABEL_LEN 6
# define MAX_LABELS 150

# define GREY "\x1b[0;90m"
# define WHITE "\x1b[0;37m"
# define GREEN "\x1b[1;32m"
# define RED "\x1b[1;31m"
# define RESET "\x1b[0m"

extern volatile sig_atomic_t	g_stop;

typedef struct s_cell
{
	char		c;
	const char	*color;
}	t_cell;

typedef struct s_point
{
	int	row;
	int	col;
}	t_point;

/* ant i walks from[i] -> to[i] during the current turn */
typedef struct s_visu
{
	t_farm	*farm;
	t_cell	*map;
	t_cell	*screen;
	t_point	*pos;
	int		*from;
	int		*to;
	int		rows;
	int		cols;
	size_t	cursor;
	int		turn;
	int		turns;
	int		arrived;
}	t_visu;

/* setup.c */
void	setup_visu(t_visu *visu, t_farm *farm);
void	free_visu(t_visu *visu);

/* moves.c */
int		count_turns(t_farm *farm);
int		next_turn(t_visu *visu);

/* draw.c */
void	put_cell(t_visu *visu, t_point at, char c, const char *color);
void	draw_map(t_visu *visu);

/* render.c */
void	render(t_visu *visu, int frame);

#endif
