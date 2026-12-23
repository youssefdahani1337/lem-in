NAME		= lem-in
VISU		= visu-hex

CC			= gcc
CFLAGS		= -Wall -Wextra -Werror
CPPFLAGS	= -Iincludes -MMD -MP

SRCDIR		= src
OBJDIR		= obj

COMMON		= farm.c utils.c output.c input.c parse.c parse_line.c rooms.c
SRCS		= main.c $(COMMON) graph.c flow.c paths.c simulate.c
VISU_SRCS	= $(COMMON) visu/main.c visu/setup.c visu/moves.c visu/draw.c \
			  visu/render.c

OBJS		= $(SRCS:%.c=$(OBJDIR)/%.o)
VISU_OBJS	= $(VISU_SRCS:%.c=$(OBJDIR)/%.o)
DEPS		= $(OBJS:.o=.d) $(VISU_OBJS:.o=.d)

all:		$(NAME) $(VISU)

bonus:		$(VISU)

$(NAME):	$(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(VISU):	$(VISU_OBJS)
	$(CC) $(CFLAGS) -o $@ $(VISU_OBJS)

$(OBJDIR)/%.o:	$(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR)

fclean:		clean
	rm -f $(NAME) $(VISU)

re:
	$(MAKE) fclean
	$(MAKE) all

-include $(DEPS)

.PHONY:		all bonus clean fclean re
