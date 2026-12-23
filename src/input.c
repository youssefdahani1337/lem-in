#include "lem_in.h"

static void	grow_input(t_farm *farm)
{
	char	*bigger;
	size_t	cap;

	cap = farm->input_cap * 2 + READ_SIZE;
	bigger = malloc(cap);
	if (!bigger)
		error_exit(farm);
	ft_memcpy(bigger, farm->input, farm->input_len);
	free(farm->input);
	farm->input = bigger;
	farm->input_cap = cap;
}

void	read_input(t_farm *farm)
{
	ssize_t	n;

	n = 1;
	while (n > 0)
	{
		if (farm->input_cap - farm->input_len < READ_SIZE)
			grow_input(farm);
		n = read(0, farm->input + farm->input_len, READ_SIZE);
		if (n > 0)
			farm->input_len += n;
	}
	if (n < 0 || farm->input_len == 0)
		error_exit(farm);
}

/* echo only the lines that were accepted, then the separating empty line */
void	print_input(t_farm *farm)
{
	out_write(farm, farm->input, farm->parsed);
	if (farm->input[farm->parsed - 1] != '\n')
		out_str(farm, "\n");
	out_str(farm, "\n");
}
