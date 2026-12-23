#ifndef LEM_IN_H
# define LEM_IN_H

# include <stdlib.h>
# include <unistd.h>
# include <string.h>

# define MY_INT_MAX 2147483647

typedef struct		s_room
{
	char			*name;
	int				x;
	int				y;
	int				is_start;
	int				is_end;
	int				index;
	struct s_room	*next;
}					t_room;

typedef struct		s_path
{
	int				*rooms;
	int				len;
	struct s_path	*next;
}					t_path;

typedef struct		s_farm
{
	t_room			*rooms;
	int				room_count;
	int				*adj;		/* flat n*n matrix, adj[i*n+j]=1 if edge */
	int				ant_count;
	int				start;
	int				end;
	char			*input;
	int				input_len;
	int				input_cap;
	t_path			*paths;
	int				path_count;
}					t_farm;

/* init */
t_farm				*init_farm(void);
void				free_farm(t_farm *farm);

/* input */
void				read_input(t_farm *farm);
void				parse_input(t_farm *farm);

/* rooms */
t_room				*find_room(t_farm *farm, char *name);
int					get_room_index(t_farm *farm, char *name);
void				add_room(t_farm *farm, char *name, int x, int y);

/* links */
void				add_link(t_farm *farm, int from, int to);

/* algo */
void				find_paths(t_farm *farm);
int					bfs(t_farm *farm, int *parent);

/* simulation */
void				simulate(t_farm *farm);

/* output */
void				print_input(t_farm *farm);
void				ft_putstr(char *s);
void				ft_putnbr(int n);
void				ft_putchar(char c);
void				buf_flush(void);

/* utils */
char				*ft_strdup(const char *s);
char				*ft_strndup(const char *s, int n);
int					ft_strcmp(const char *s1, const char *s2);
int					ft_strlen(const char *s);
int					ft_atoi(const char *s);
char				*ft_strchr(const char *s, int c);
int					ft_isdigit(int c);
int					ft_isspace(int c);

void				error_exit(void);

#endif
