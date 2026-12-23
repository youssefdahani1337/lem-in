#include "lem_in.h"

/* there cannot be more rooms or links than lines in the input */
void	init_rooms(t_farm *farm)
{
	size_t	lines;
	size_t	i;

	lines = 1;
	i = 0;
	while (i < farm->input_len)
		lines += (farm->input[i++] == '\n');
	if (lines > MAX_LINES)
		error_exit(farm);
	farm->table_size = 16;
	while (farm->table_size < lines * 2)
		farm->table_size *= 2;
	farm->rooms = ft_alloc(farm, lines, sizeof(t_room));
	farm->links = ft_alloc(farm, lines, sizeof(t_link));
	farm->table = ft_alloc(farm, farm->table_size, sizeof(int));
}

/* slot of the room, or the free slot where it belongs */
static size_t	find_slot(t_farm *farm, char *name, size_t len)
{
	size_t	slot;
	size_t	i;
	t_room	*room;

	slot = 5381;
	i = 0;
	while (i < len)
		slot = slot * 33 + (unsigned char)name[i++];
	slot = (slot ^ (slot >> 17)) & (farm->table_size - 1);
	while (farm->table[slot])
	{
		room = &farm->rooms[farm->table[slot] - 1];
		if (room->len == len && ft_same(room->name, name, len))
			break ;
		slot = (slot + 1) & (farm->table_size - 1);
	}
	return (slot);
}

/* the table holds index + 1 so that 0 means "free" */
int	find_room(t_farm *farm, char *name, size_t len)
{
	return (farm->table[find_slot(farm, name, len)] - 1);
}

int	add_room(t_farm *farm, char *name, size_t len)
{
	farm->room_count++;
	farm->table[find_slot(farm, name, len)] = farm->room_count;
	return (1);
}
