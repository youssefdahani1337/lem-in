#include "visu.h"

volatile sig_atomic_t	g_stop = 0;

static void	on_signal(int sig)
{
	(void)sig;
	g_stop = 1;
}

static void	sleep_ms(int ms)
{
	struct timespec	ts;

	ts.tv_sec = ms / 1000;
	ts.tv_nsec = (ms % 1000) * 1000000L;
	nanosleep(&ts, NULL);
}

static void	play(t_visu *visu)
{
	int	frame;

	render(visu, FRAMES);
	sleep_ms(700);
	while (!g_stop && next_turn(visu))
	{
		frame = 1;
		while (!g_stop && frame <= FRAMES)
		{
			render(visu, frame++);
			sleep_ms(FRAME_MS);
		}
	}
}

/* the terminal is always restored, even after Ctrl+C */
int	main(void)
{
	t_farm	*farm;
	t_visu	visu;

	farm = init_farm();
	read_input(farm);
	parse_input(farm);
	setup_visu(&visu, farm);
	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);
	signal(SIGPIPE, SIG_IGN);
	out_str(farm, "\x1b[?25l\x1b[2J");
	play(&visu);
	out_str(farm, RESET "\n\x1b[?25h");
	out_flush(farm);
	free_visu(&visu);
	free_farm(farm);
	return (0);
}
