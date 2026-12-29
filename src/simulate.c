#include "lem_in.h"

static void	print_move(t_farm *farm, int ant, int room, int *first)
{
	if (!*first)
		out_str(farm, " ");
	*first = 0;
	out_str(farm, "L");
	out_nbr(farm, ant);
	out_str(farm, "-");
	out_write(farm, farm->rooms[room].name, farm->rooms[room].len);
}

/* an ant launched on turn t is now turn - t + 1 rooms away from start */
static void	move_path(t_farm *farm, t_path *path, int turn, int *first)
{
	int	launch;

	launch = turn - path->len + 1;
	if (launch < 1)
		launch = 1;
	while (launch <= path->launched)
	{
		print_move(farm, path->ants[launch % path->len],
			path->rooms[turn - launch + 1], first);
		launch++;
	}
}

/* rooms are the only limit: through a start-end tube everyone goes at once */
static void	simulate_direct(t_farm *farm)
{
	int	ant;
	int	first;

	first = 1;
	ant = 0;
	while (ant < farm->ants)
		print_move(farm, ++ant, farm->end, &first);
	out_str(farm, "\n");
}

/* an ant only leaves if it can still arrive before the last turn */
static void	play_turn(t_farm *farm, int turn, int *next_ant)
{
	t_path	*path;
	int		first;
	int		i;

	first = 1;
	i = 0;
	while (i < farm->path_count)
	{
		path = &farm->paths[i++];
		if (*next_ant < farm->ants && turn + path->len - 1 <= farm->turns)
		{
			path->ants[turn % path->len] = ++(*next_ant);
			path->launched = turn;
		}
		move_path(farm, path, turn, &first);
	}
	out_str(farm, "\n");
}

void	simulate(t_farm *farm)
{
	int	turn;
	int	next_ant;

	if (farm->direct)
	{
		simulate_direct(farm);
		return ;
	}
	next_ant = 0;
	turn = 0;
	while (turn < farm->turns)
		play_turn(farm, ++turn, &next_ant);
}
