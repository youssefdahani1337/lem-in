#ifndef LEM_IN_H
# define LEM_IN_H

# include <stdlib.h>
# include <unistd.h>

# define INT_LIMIT 2147483647
# define MAX_LINES 100000000
# define OUT_SIZE 65536
# define READ_SIZE 65536

/* name points into farm->input: it is a slice, not a C string */
typedef struct s_room
{
	char	*name;
	size_t	len;
	int		x;
	int		y;
}	t_room;

typedef struct s_link
{
	int	a;
	int	b;
}	t_link;

/* edges are stored in pairs: edge e and its reverse e ^ 1 */
typedef struct s_edge
{
	int	to;
	int	next;
	int	cap;
	int	cost;
}	t_edge;

/* room i is split in two nodes: 2i (way in) and 2i + 1 (way out) */
typedef struct s_graph
{
	t_edge	*edges;
	int		edge_count;
	int		nodes;
	int		*head;
	int		*dist;
	int		*prev;
	int		*queue;
	char	*queued;
}	t_graph;

/* ants is a ring: ants[turn % len] is the ant launched on that turn */
typedef struct s_path
{
	int	*rooms;
	int	*ants;
	int	len;
	int	launched;
}	t_path;

typedef struct s_out
{
	char	buf[OUT_SIZE];
	size_t	len;
}	t_out;

typedef struct s_farm
{
	char	*input;
	size_t	input_len;
	size_t	input_cap;
	size_t	parsed;
	int		phase;
	int		next_is_start;
	int		next_is_end;
	int		ants;
	t_room	*rooms;
	int		room_count;
	t_link	*links;
	int		link_count;
	int		*table;
	size_t	table_size;
	int		start;
	int		end;
	int		direct;
	t_graph	graph;
	t_path	*paths;
	int		path_count;
	long	turns;
	t_out	out;
}	t_farm;

/* farm.c */
t_farm	*init_farm(void);
void	free_farm(t_farm *farm);
void	error_exit(t_farm *farm);

/* utils.c */
void	*ft_alloc(t_farm *farm, size_t count, size_t size);
void	ft_memcpy(char *dst, const char *src, size_t n);
int		ft_same(const char *a, const char *b, size_t n);
int		ft_isdigit(char c);
int		parse_int(const char *s, size_t len, int *value);

/* output.c */
void	out_flush(t_farm *farm);
void	out_write(t_farm *farm, const char *s, size_t n);
void	out_str(t_farm *farm, const char *s);
void	out_nbr(t_farm *farm, long n);

/* input.c */
void	read_input(t_farm *farm);
void	print_input(t_farm *farm);

/* parse.c */
void	parse_input(t_farm *farm);

/* parse_line.c */
int		parse_command(t_farm *farm, char *line, size_t len);
int		parse_ants(t_farm *farm, char *line, size_t len);
int		parse_room(t_farm *farm, char *line, size_t len);
int		parse_link(t_farm *farm, char *line, size_t len);

/* rooms.c */
void	init_rooms(t_farm *farm);
int		find_room(t_farm *farm, char *name, size_t len);
int		add_room(t_farm *farm, char *name, size_t len);

/* graph.c */
void	build_graph(t_farm *farm);

/* flow.c */
void	find_paths(t_farm *farm);

/* paths.c */
void	extract_paths(t_farm *farm);

/* simulate.c */
void	simulate(t_farm *farm);

#endif
