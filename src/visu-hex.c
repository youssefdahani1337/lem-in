#include <stdlib.h>
#include <unistd.h>
#include <time.h>

/* ── ANSI ── */
#define CLEAR    "\x1b[2J"
#define HOME     "\x1b[H"
#define HIDE_CUR "\x1b[?25l"
#define SHOW_CUR "\x1b[?25h"
#define RESET    "\x1b[0m"
#define BOLD     "\x1b[1m"

static const char *ANT_COL[] = {
	"\x1b[91m", "\x1b[92m", "\x1b[93m", "\x1b[94m",
	"\x1b[95m", "\x1b[96m", "\x1b[97m", "\x1b[33m"
};
#define NCOL 8

/* ── tiny stdlib ── */
static int	vs_len(const char *s)
{
	int i = 0;
	if (!s) return 0;
	while (s[i]) i++;
	return i;
}

static void	vs_out(const char *s)    { if (s) write(1, s, vs_len(s)); }


static char	*vs_ndup(const char *s, int n)
{
	char *d = malloc(n + 1);
	if (!d) { write(1, "ERROR\n", 6); exit(1); }
	int i = 0;
	while (i < n) { d[i] = s[i]; i++; }
	d[n] = '\0';
	return d;
}

static int	vs_cmp(const char *a, const char *b)
{
	while (*a && *a == *b) { a++; b++; }
	return (unsigned char)*a - (unsigned char)*b;
}

static int	vs_atoi(const char *s)
{
	int sign = 1, r = 0;
	while (*s == ' ' || *s == '\t') s++;
	if (*s == '-') { sign = -1; s++; }
	else if (*s == '+') s++;
	while (*s >= '0' && *s <= '9') { r = r * 10 + (*s - '0'); s++; }
	return sign * r;
}

static void	vs_putnbr(int n)
{
	char buf[12];
	int  len = 0, neg = 0, tmp;
	if (n < 0)  { neg = 1; n = -n; }
	if (n == 0) { buf[len++] = '0'; }
	else {
		tmp = n;
		while (tmp) { len++; tmp /= 10; }
		int i = len - 1;
		while (n)  { buf[i--] = '0' + n % 10; n /= 10; }
	}
	if (neg) write(1, "-", 1);
	write(1, buf, len);
}

static void	vs_goto(int row, int col)
{
	char buf[32];
	int  i = 0, tmp, tl, j;
	buf[i++] = '\x1b'; buf[i++] = '[';
	/* row */
	tl = 0; tmp = row;
	if (!tmp) { buf[i++] = '0'; }
	else {
		char t[8]; while (tmp) { t[tl++] = '0' + tmp % 10; tmp /= 10; }
		j = tl - 1; while (j >= 0) buf[i++] = t[j--];
	}
	buf[i++] = ';';
	/* col */
	tl = 0; tmp = col;
	if (!tmp) { buf[i++] = '0'; }
	else {
		char t[8]; while (tmp) { t[tl++] = '0' + tmp % 10; tmp /= 10; }
		j = tl - 1; while (j >= 0) buf[i++] = t[j--];
	}
	buf[i++] = 'H';
	write(1, buf, i);
}

/* ── Data structures ── */
#define MAX_ROOMS  4096
#define MAX_LINKS  16384
#define MAX_ANTS   4096
#define MAX_TURNS  65536
#define MAX_MOVES  4096

typedef struct { char *name; int x, y, is_start, is_end; }   t_vroom;
typedef struct { int from, to; }                               t_vlink;
typedef struct { int ant, room; }                              t_vmove;
typedef struct { t_vmove moves[MAX_MOVES]; int nmoves; }       t_vturn;

static t_vroom  g_rooms[MAX_ROOMS];
static int      g_nrooms = 0;
static t_vlink  g_links[MAX_LINKS];
static int      g_nlinks = 0;
static t_vturn  *g_turns  = NULL;
static int      g_nturns  = 0;
static int      g_nants   = 0;
static int      g_ant_room[MAX_ANTS + 1];

/* ── Canvas layout ── */
#define CW  118   /* canvas width  (cols) */
#define CH   40   /* canvas height (rows) */
#define ML    3   /* left margin */
#define MT    4   /* top margin (rows 1-3 = header) */

static int g_minx, g_maxx, g_miny, g_maxy;

static int	map_col(int x)
{
	if (g_maxx == g_minx) return CW / 2;
	return ML + (x - g_minx) * (CW - ML * 2) / (g_maxx - g_minx);
}

static int	map_row(int y)
{
	if (g_maxy == g_miny) return (MT + CH) / 2;
	return MT + (y - g_miny) * (CH - MT - 1) / (g_maxy - g_miny);
}

static int	room_index(const char *name)
{
	int i = 0;
	while (i < g_nrooms) {
		if (vs_cmp(g_rooms[i].name, name) == 0) return i;
		i++;
	}
	return -1;
}

/* ── Stdin reader ── */
static char	*read_all(int *outlen)
{
	int   cap = 131072, len = 0;
	char *buf = malloc(cap), tmp[4096];
	int   n;
	if (!buf) { write(1, "ERROR\n", 6); exit(1); }
	while ((n = read(0, tmp, 4096)) > 0) {
		if (len + n + 1 > cap) {
			cap = cap * 2 + n;
			char *nb = malloc(cap);
			if (!nb) { write(1, "ERROR\n", 6); exit(1); }
			int i = 0; while (i < len) { nb[i] = buf[i]; i++; }
			free(buf); buf = nb;
		}
		int i = 0; while (i < n) { buf[len++] = tmp[i++]; }
	}
	buf[len] = '\0';
	*outlen = len;
	return buf;
}

/* ── Parser ── */
static void	parse_all(char *data)
{
	char *p = data;
	int   flag_start = 0, flag_end = 0;
	int   ant_parsed = 0, phase = 0;

	g_turns = malloc(sizeof(t_vturn) * MAX_TURNS);
	if (!g_turns) { write(1, "ERROR\n", 6); exit(1); }

	while (*p)
	{
		/* get line */
		char *ls = p;
		while (*p && *p != '\n') p++;
		int llen = p - ls;
		if (*p == '\n') p++;
		if (llen == 0) continue;

		/* ── move line ── */
		if (ls[0] == 'L' && ls[1] >= '0' && ls[1] <= '9' && phase >= 1)
		{
			phase = 2;
			if (g_nturns < MAX_TURNS) {
				t_vturn *turn = &g_turns[g_nturns++];
				turn->nmoves = 0;
				char *q = ls;
				while (*q == 'L') {
					q++;
					int ant = 0;
					while (*q >= '0' && *q <= '9') { ant = ant*10 + (*q-'0'); q++; }
					if (*q != '-') break;
					q++;
					char *rs = q;
					while (*q && *q != ' ' && *q != '\n') q++;
					char *rname = vs_ndup(rs, q - rs);
					int ri = room_index(rname);
					free(rname);
					if (turn->nmoves < MAX_MOVES) {
						turn->moves[turn->nmoves].ant  = ant;
						turn->moves[turn->nmoves].room = ri;
						turn->nmoves++;
					}
					while (*q == ' ') q++;
				}
			}
			continue;
		}

		/* ── ## commands ── */
		if (ls[0] == '#' && ls[1] == '#') {
			char *cmd = vs_ndup(ls, llen);
			if (vs_cmp(cmd, "##start") == 0) flag_start = 1;
			else if (vs_cmp(cmd, "##end") == 0) flag_end = 1;
			free(cmd);
			continue;
		}

		/* ── # comments ── */
		if (ls[0] == '#') continue;

		/* ── ant count ── */
		if (!ant_parsed && ls[0] >= '1' && ls[0] <= '9') {
			g_nants = vs_atoi(ls);
			ant_parsed = 1; phase = 1;
			continue;
		}

		if (phase == 1) {
			/* room line: "name x y" */
			char *s1 = ls;
			while (s1 < ls + llen && *s1 != ' ') s1++;
			if (*s1 == ' ') {
				char *s2 = s1 + 1;
				int neg1 = (*s2 == '-'); if (neg1) s2++;
				if (*s2 >= '0' && *s2 <= '9') {
					while (*s2 >= '0' && *s2 <= '9') s2++;
					if (*s2 == ' ') {
						s2++;
						int neg2 = (*s2 == '-'); if (neg2) s2++;
						if (*s2 >= '0' && *s2 <= '9') {
							/* it's a room */
							char *name = vs_ndup(ls, s1 - ls);
							if (name[0] != 'L' && name[0] != '#'
								&& room_index(name) < 0
								&& g_nrooms < MAX_ROOMS)
							{
								int xi = vs_atoi(s1 + 1);
								char *yp = s1 + 1;
								while (*yp && *yp != ' ') yp++;
								int yi = vs_atoi(yp + 1);
								g_rooms[g_nrooms].name     = name;
								g_rooms[g_nrooms].x        = xi;
								g_rooms[g_nrooms].y        = yi;
								g_rooms[g_nrooms].is_start = flag_start;
								g_rooms[g_nrooms].is_end   = flag_end;
								g_nrooms++;
							} else free(name);
							flag_start = flag_end = 0;
							continue;
						}
					}
				}
			}
			/* link line: "name1-name2" */
			{
				char *d = ls;
				while (d < ls + llen && *d != '-') d++;
				if (*d == '-' && d > ls && d + 1 < ls + llen) {
					char *n1 = vs_ndup(ls, d - ls);
					char *n2 = vs_ndup(d + 1, llen - (d + 1 - ls));
					int r1 = room_index(n1), r2 = room_index(n2);
					free(n1); free(n2);
					if (r1 >= 0 && r2 >= 0 && g_nlinks < MAX_LINKS) {
						g_links[g_nlinks].from = r1;
						g_links[g_nlinks].to   = r2;
						g_nlinks++;
					}
				}
			}
		}
	}
}

/* ── Bresenham link drawing ── */
static void	draw_link_line(int r1, int c1, int r2, int c2)
{
	int dr = r2 - r1, dc = c2 - c1;
	int adr = dr < 0 ? -dr : dr;
	int adc = dc < 0 ? -dc : dc;
	int steps = adr > adc ? adr : adc;
	if (steps == 0) return;
	int fr = r1 * 65536, fc = c1 * 65536;
	int sr = dr * 65536 / steps, sc = dc * 65536 / steps;
	char ch;
	if (adr > adc * 2) ch = '|';
	else if (adc > adr * 2) ch = '-';
	else if ((dr > 0) == (dc > 0)) ch = '\\';
	else ch = '/';
	vs_out("\x1b[90m");
	int i = 0;
	while (i <= steps) {
		int row = fr / 65536, col = fc / 65536;
		if (row >= MT && row <= CH && col >= 1 && col <= CW) {
			vs_goto(row, col);
			write(1, &ch, 1);
		}
		fr += sr; fc += sc; i++;
	}
	vs_out(RESET);
}

/* ── Room rendering ── */
static void	draw_room(int ri, int ant_id)
{
	int row = map_row(g_rooms[ri].y);
	int col = map_col(g_rooms[ri].x);
	const char *color;

	if (ant_id > 0)
		color = ANT_COL[(ant_id - 1) % NCOL];
	else if (g_rooms[ri].is_start)
		color = "\x1b[1;32m";
	else if (g_rooms[ri].is_end)
		color = "\x1b[1;31m";
	else
		color = "\x1b[37m";

	/* label: [name] truncated to 5 chars */
	char label[12];
	int  ll = 0;
	label[ll++] = '[';
	const char *nm = g_rooms[ri].name;
	int ni = 0;
	while (nm[ni] && ni < 5) { label[ll++] = nm[ni++]; }
	label[ll++] = ']';
	label[ll]   = '\0';

	vs_goto(row, col);
	vs_out(color);
	write(1, label, ll);
	vs_out(RESET);
}

/* ── Full frame render ── */
static void	render(int turn)
{
	int i;

	/* Links */
	i = 0;
	while (i < g_nlinks) {
		int from = g_links[i].from, to = g_links[i].to;
		int r1 = map_row(g_rooms[from].y), c1 = map_col(g_rooms[from].x) + 1;
		int r2 = map_row(g_rooms[to].y),   c2 = map_col(g_rooms[to].x)   + 1;
		draw_link_line(r1, c1, r2, c2);
		i++;
	}

	/* Occupancy */
	int occ[MAX_ROOMS];
	i = 0; while (i < g_nrooms) { occ[i] = 0; i++; }
	i = 1;
	while (i <= g_nants && i <= MAX_ANTS) {
		int rm = g_ant_room[i];
		if (rm >= 0 && rm < g_nrooms) occ[rm] = i;
		i++;
	}

	/* Rooms */
	i = 0;
	while (i < g_nrooms) { draw_room(i, occ[i]); i++; }

	/* Header */
	vs_goto(1, 1);
	vs_out(BOLD "\x1b[97m");
	vs_out("  visu-hex  \x1b[90m|\x1b[97m  ants: ");
	vs_putnbr(g_nants);
	vs_out("  rooms: ");
	vs_putnbr(g_nrooms);
	vs_out("  turn: ");
	vs_putnbr(turn);
	vs_out(" / ");
	vs_putnbr(g_nturns);
	vs_out("                  ");
	vs_out(RESET);

	vs_goto(2, 1);
	vs_out("  ");
	vs_out("\x1b[1;32m"); vs_out("[start]"); vs_out(RESET);
	vs_out("  ");
	vs_out("\x1b[1;31m"); vs_out("[end]"); vs_out(RESET);
	vs_out("  ");
	vs_out(ANT_COL[0]); vs_out("ant"); vs_out(RESET);
	vs_out("  \x1b[90m(Ctrl+C to quit)\x1b[0m        ");

	vs_goto(3, 1);
	vs_out("\x1b[90m");
	i = 0;
	while (i < CW) { write(1, "─", 3); i++; } /* UTF-8 box-drawing */
	vs_out(RESET);
}

/* ── nanosleep wrapper ── */
static void	sleep_ms(int ms)
{
	struct timespec ts;
	ts.tv_sec  = ms / 1000;
	ts.tv_nsec = (ms % 1000) * 1000000L;
	nanosleep(&ts, NULL);
}

/* ── main ── */
int	main(void)
{
	int   i, t, data_len;
	char *data;

	data = read_all(&data_len);
	parse_all(data);
	free(data);

	if (g_nrooms == 0 || g_nturns == 0) {
		vs_out("visu-hex: nothing to display.\n");
		return (1);
	}

	/* Coordinate bounds */
	g_minx = g_maxx = g_rooms[0].x;
	g_miny = g_maxy = g_rooms[0].y;
	i = 1;
	while (i < g_nrooms) {
		if (g_rooms[i].x < g_minx) g_minx = g_rooms[i].x;
		if (g_rooms[i].x > g_maxx) g_maxx = g_rooms[i].x;
		if (g_rooms[i].y < g_miny) g_miny = g_rooms[i].y;
		if (g_rooms[i].y > g_maxy) g_maxy = g_rooms[i].y;
		i++;
	}

	/* Initial positions: all at start */
	int start_ri = -1, end_ri = -1;
	i = 0;
	while (i < g_nrooms) {
		if (g_rooms[i].is_start && start_ri < 0) start_ri = i;
		if (g_rooms[i].is_end   && end_ri   < 0) end_ri   = i;
		i++;
	}
	i = 1;
	while (i <= g_nants && i <= MAX_ANTS) { g_ant_room[i] = start_ri; i++; }

	/* Terminal init */
	vs_out(HIDE_CUR);
	vs_out(CLEAR);

	/* Frame 0 */
	render(0);
	sleep_ms(700);

	/* Animate */
	t = 0;
	while (t < g_nturns)
	{
		/* Apply turn */
		i = 0;
		while (i < g_turns[t].nmoves) {
			int ant  = g_turns[t].moves[i].ant;
			int room = g_turns[t].moves[i].room;
			if (ant >= 1 && ant <= MAX_ANTS)
				g_ant_room[ant] = (room < 0) ? end_ri : room;
			i++;
		}
		vs_out(CLEAR);
		render(t + 1);
		sleep_ms(280);
		t++;
	}

	sleep_ms(2500);
	vs_out(CLEAR);
	vs_out(HOME);
	vs_out(SHOW_CUR);

	vs_out(BOLD "\x1b[92m");
	vs_out("Done! ");
	vs_putnbr(g_nants);
	vs_out(" ants crossed in ");
	vs_putnbr(g_nturns);
	vs_out(" turns.\n");
	vs_out(RESET);

	i = 0;
	while (i < g_nrooms) { free(g_rooms[i].name); i++; }
	free(g_turns);
	return (0);
}
