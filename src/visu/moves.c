#include "visu.h"

int	count_turns(t_farm *farm)
{
	size_t	i;
	int		count;

	count = 0;
	i = farm->parsed;
	while (i < farm->input_len)
	{
		if (farm->input[i] == 'L' && farm->input[i - 1] == '\n')
			count++;
		i++;
	}
	return (count);
}

/* word is "Lx-name"; anything else is ignored */
static void	apply_move(t_visu *visu, char *word, size_t len)
{
	size_t	dash;
	int		ant;
	int		room;

	dash = 1;
	while (dash < len && word[dash] != '-')
		dash++;
	if (dash >= len || word[0] != 'L' || !parse_int(word + 1, dash - 1, &ant))
		return ;
	room = find_room(visu->farm, word + dash + 1, len - dash - 1);
	if (room < 0 || ant < 1 || ant > visu->farm->ants)
		return ;
	visu->to[ant] = room;
}

static void	end_last_turn(t_visu *visu)
{
	int	ant;

	ant = 1;
	while (ant <= visu->farm->ants)
	{
		visu->from[ant] = visu->to[ant];
		ant++;
	}
}

/* read the next line of moves, returns 0 when there is none left */
int	next_turn(t_visu *visu)
{
	t_farm	*farm;
	size_t	word;

	farm = visu->farm;
	end_last_turn(visu);
	while (visu->cursor < farm->input_len && farm->input[visu->cursor] != 'L')
		visu->cursor++;
	if (visu->cursor >= farm->input_len)
		return (0);
	while (visu->cursor < farm->input_len && farm->input[visu->cursor] != '\n')
	{
		word = visu->cursor;
		while (visu->cursor < farm->input_len
			&& farm->input[visu->cursor] != ' '
			&& farm->input[visu->cursor] != '\n')
			visu->cursor++;
		apply_move(visu, farm->input + word, visu->cursor - word);
		if (visu->cursor < farm->input_len && farm->input[visu->cursor] == ' ')
			visu->cursor++;
	}
	visu->turn++;
	return (1);
}
