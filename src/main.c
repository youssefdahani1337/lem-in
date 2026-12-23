#include "../includes/lem_in.h"

int	main(void)
{
	t_farm	*farm;

	farm = init_farm();
	read_input(farm);
	parse_input(farm);
	find_paths(farm);
	print_input(farm);
	simulate(farm);
	buf_flush();
	free_farm(farm);
	return (0);
}
