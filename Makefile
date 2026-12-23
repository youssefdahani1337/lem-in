NAME		= lem-in
VISU		= visu-hex

CC		= gcc
CFLAGS		= -Wall -Wextra -Werror

SRCDIR		= src
INCDIR		= includes

SRCS		= $(SRCDIR)/main.c \
		  $(SRCDIR)/utils.c \
		  $(SRCDIR)/farm.c \
		  $(SRCDIR)/input.c \
		  $(SRCDIR)/algo.c \
		  $(SRCDIR)/simulate.c

OBJS		= $(SRCS:.c=.o)

VISU_SRC	= $(SRCDIR)/visu-hex.c

all:		$(NAME) $(VISU)

$(NAME):	$(OBJS)
		$(CC) $(CFLAGS) -o $(NAME) $(OBJS)

$(VISU):	$(VISU_SRC)
		$(CC) $(CFLAGS) -o $(VISU) $(VISU_SRC)

%.o:		%.c
		$(CC) $(CFLAGS) -I$(INCDIR) -c $< -o $@

clean:
		rm -f $(OBJS)

fclean:		clean
		rm -f $(NAME) $(VISU)

re:		fclean all

.PHONY:		all clean fclean re
