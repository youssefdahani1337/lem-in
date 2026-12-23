#include "../includes/lem_in.h"

static t_path	**paths_to_array(t_farm *farm)
{
	t_path	**arr;
	t_path	*cur;
	int		i;

	arr = (t_path **)malloc(sizeof(t_path *) * farm->path_count);
	if (!arr)
		error_exit();
	cur = farm->paths;
	i = 0;
	while (cur)
	{
		arr[i++] = cur;
		cur = cur->next;
	}
	return (arr);
}

static char	*room_name(t_farm *farm, int idx)
{
	t_room	*cur;

	cur = farm->rooms;
	while (cur)
	{
		if (cur->index == idx)
			return (cur->name);
		cur = cur->next;
	}
	return (NULL);
}

static void	sort_paths(t_path **arr, int k)
{
	int		i;
	int		j;
	t_path	*tmp;

	i = 0;
	while (i < k - 1)
	{
		j = 0;
		while (j < k - i - 1)
		{
			if (arr[j]->len > arr[j + 1]->len)
			{
				tmp = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = tmp;
			}
			j++;
		}
		i++;
	}
}

static int	calc_turns_k(t_path **arr, int k, int n_ants)
{
	int	*lengths;
	int	t;
	int	i;

	/* Binary search on T: find min T such that
	   sum of max(1, T - (L[i]-2)) >= n_ants
	   Each path can hold floor(T - (L[i]-2)) ants if positive.
	   Since we must give each path at least 1 ant,
	   the min T needed just for lengths is max(L[i]-2+1) = max(L[i]-1) = L[k-1]-1
	*/
	lengths = (int *)malloc(sizeof(int) * k);
	if (!lengths)
		error_exit();
	i = 0;
	while (i < k)
	{
		lengths[i] = arr[i]->len;
		i++;
	}

	/* Binary search for min T */
	int lo = lengths[k - 1] - 1; /* min T for all paths to have >=1 ant */
	int hi = n_ants + lengths[k - 1]; /* upper bound */

	while (lo < hi)
	{
		int mid = (lo + hi) / 2;
		int sum = 0;
		i = 0;
		while (i < k)
		{
			int a = mid - (lengths[i] - 2);
			if (a < 1)
				a = 1;
			sum += a;
			i++;
		}
		if (sum >= n_ants)
			hi = mid;
		else
			lo = mid + 1;
	}

	t = lo;
	free(lengths);
	return (t);
}

static int	find_optimal_k(t_path **arr, int path_count, int n_ants,
	int *ants_per_path)
{
	int	best_turns;
	int	best_k;
	int	k;
	int	turns;
	int	i;
	int	t;
	int	a;
	int	sum_ants;

	best_turns = MY_INT_MAX;
	best_k = 1;

	k = 1;
	while (k <= path_count)
	{
		turns = calc_turns_k(arr, k, n_ants);
		if (turns < best_turns)
		{
			best_turns = turns;
			best_k = k;
		}
		k++;
	}

	/* Fill ants_per_path for best_k */
	t = best_turns;
	sum_ants = 0;
	i = 0;
	while (i < best_k)
	{
		a = t - (arr[i]->len - 2);
		if (a < 1)
			a = 1;
		ants_per_path[i] = a;
		sum_ants += a;
		i++;
	}
	/* Handle rounding: if sum > n_ants, subtract from last paths */
	i = best_k - 1;
	while (sum_ants > n_ants && i >= 0)
	{
		int excess = sum_ants - n_ants;
		int reduce = ants_per_path[i] - 1;
		if (reduce > excess)
			reduce = excess;
		ants_per_path[i] -= reduce;
		sum_ants -= reduce;
		i--;
	}
	/* If sum < n_ants (rounding up), add to shortest path */
	if (sum_ants < n_ants)
		ants_per_path[0] += (n_ants - sum_ants);

	return (best_k);
}

void	simulate(t_farm *farm)
{
	t_path	**paths;
	int		*ants_per_path;
	/* ant_path[i] = which path ant i is on (-1 = unassigned) */
	int		*ant_path;
	/* ant_step[i] = current step index in path (0=at start, not yet entered) */
	int		*ant_step;
	/* occupied[room] = ant_id there (0=free), only intermediate rooms */
	int		*occupied;
	/* next_launch[path_i] = index (1-based ant_id) of next ant to launch per path */
	int		*path_start_ant; /* first ant id assigned to each path */
	int		*path_end_ant;   /* last ant id assigned to each path */
	int		*next_launch;    /* next ant (id) to launch for path_i */
	int		k;
	int		n;
	int		ant_id;
	int		path_i;
	int		moved;
	int		all_done;
	int		i;
	int		first_in_turn;
	char	*rname;

	paths = paths_to_array(farm);
	sort_paths(paths, farm->path_count);

	n = farm->ant_count;
	ants_per_path = (int *)malloc(sizeof(int) * farm->path_count);
	ant_path = (int *)malloc(sizeof(int) * (n + 1));
	ant_step = (int *)malloc(sizeof(int) * (n + 1));
	occupied = (int *)malloc(sizeof(int) * farm->room_count);
	path_start_ant = (int *)malloc(sizeof(int) * farm->path_count);
	path_end_ant = (int *)malloc(sizeof(int) * farm->path_count);
	next_launch = (int *)malloc(sizeof(int) * farm->path_count);
	if (!ants_per_path || !ant_path || !ant_step || !occupied
		|| !path_start_ant || !path_end_ant || !next_launch)
		error_exit();

	i = 0;
	while (i < farm->path_count)
	{
		ants_per_path[i] = 0;
		path_start_ant[i] = 0;
		path_end_ant[i] = 0;
		next_launch[i] = 0;
		i++;
	}
	i = 1;
	while (i <= n)
	{
		ant_path[i] = -1;
		ant_step[i] = 0;
		i++;
	}
	i = 0;
	while (i < farm->room_count)
	{
		occupied[i] = 0;
		i++;
	}

	k = find_optimal_k(paths, farm->path_count, n, ants_per_path);

	/* Assign ants to paths */
	ant_id = 1;
	path_i = 0;
	while (path_i < k && ant_id <= n)
	{
		path_start_ant[path_i] = ant_id;
		i = 0;
		while (i < ants_per_path[path_i] && ant_id <= n)
		{
			ant_path[ant_id] = path_i;
			ant_step[ant_id] = 0;
			ant_id++;
			i++;
		}
		path_end_ant[path_i] = ant_id - 1;
		next_launch[path_i] = path_start_ant[path_i];
		path_i++;
	}

	/* Simulation */
	all_done = 0;
	while (!all_done)
	{
		moved = 0;
		first_in_turn = 1;
		all_done = 1;

		path_i = 0;
		while (path_i < k)
		{
			t_path *p = paths[path_i];

			/* Collect ants in transit on this path (step 1..len-2), sort descending */
			int ants_here[4096];
			int ah_cnt = 0;
			int ai;
			ai = 1;
			while (ai <= n)
			{
				if (ant_path[ai] == path_i && ant_step[ai] > 0
					&& ant_step[ai] < p->len - 1)
					ants_here[ah_cnt++] = ai;
				ai++;
			}
			/* Sort descending by step */
			int ii, jj, ttmp;
			for (ii = 0; ii < ah_cnt - 1; ii++)
				for (jj = 0; jj < ah_cnt - ii - 1; jj++)
					if (ant_step[ants_here[jj]] < ant_step[ants_here[jj + 1]])
					{
						ttmp = ants_here[jj];
						ants_here[jj] = ants_here[jj + 1];
						ants_here[jj + 1] = ttmp;
					}

			for (ii = 0; ii < ah_cnt; ii++)
			{
				int a = ants_here[ii];
				int ns = ant_step[a] + 1;
				int room = p->rooms[ns];

				if (room == farm->end || occupied[room] == 0)
				{
					/* Free current room */
					if (ant_step[a] > 0 && p->rooms[ant_step[a]] != farm->start
						&& p->rooms[ant_step[a]] != farm->end)
						occupied[p->rooms[ant_step[a]]] = 0;
					/* Occupy next room */
					if (room != farm->end && room != farm->start)
						occupied[room] = a;
					ant_step[a] = ns;
					if (!first_in_turn)
						ft_putchar(' ');
					ft_putchar('L');
					ft_putnbr(a);
					ft_putchar('-');
					rname = room_name(farm, room);
					ft_putstr(rname);
					first_in_turn = 0;
					moved = 1;
				}
			}

			/* Launch next ant from start into path */
			if (next_launch[path_i] <= path_end_ant[path_i])
			{
				int found = next_launch[path_i];
				if (p->len > 1)
				{
					int first_room = p->rooms[1];
					int can_enter = (first_room == farm->end
						|| occupied[first_room] == 0);
					if (can_enter)
					{
						if (first_room != farm->end && first_room != farm->start)
							occupied[first_room] = found;
						ant_step[found] = 1;
						next_launch[path_i]++;
						if (!first_in_turn)
							ft_putchar(' ');
						ft_putchar('L');
						ft_putnbr(found);
						ft_putchar('-');
						rname = room_name(farm, first_room);
						ft_putstr(rname);
						first_in_turn = 0;
						moved = 1;
					}
				}
			}
			path_i++;
		}

		if (moved)
			ft_putchar('\n');

		/* Check completion */
		i = 1;
		while (i <= n)
		{
			if (ant_path[i] >= 0
				&& ant_step[i] < paths[ant_path[i]]->len - 1)
			{
				all_done = 0;
				break ;
			}
			i++;
		}
		if (!moved)
			break ;
	}

	free(paths);
	free(ants_per_path);
	free(ant_path);
	free(ant_step);
	free(occupied);
	free(path_start_ant);
	free(path_end_ant);
	free(next_launch);
}
