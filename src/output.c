#include "lem_in.h"

void	out_flush(t_farm *farm)
{
	size_t	done;
	ssize_t	n;

	done = 0;
	while (done < farm->out.len)
	{
		n = write(1, farm->out.buf + done, farm->out.len - done);
		if (n <= 0)
		{
			free_farm(farm);
			exit(2);
		}
		done += n;
	}
	farm->out.len = 0;
}

void	out_write(t_farm *farm, const char *s, size_t n)
{
	size_t	part;

	while (n > 0)
	{
		if (farm->out.len == OUT_SIZE)
			out_flush(farm);
		part = OUT_SIZE - farm->out.len;
		if (part > n)
			part = n;
		ft_memcpy(farm->out.buf + farm->out.len, s, part);
		farm->out.len += part;
		s += part;
		n -= part;
	}
}

void	out_str(t_farm *farm, const char *s)
{
	size_t	len;

	len = 0;
	while (s[len])
		len++;
	out_write(farm, s, len);
}

/* only used for numbers >= 0 */
void	out_nbr(t_farm *farm, long n)
{
	char	digits[24];
	int		i;

	i = 24;
	if (n == 0)
		digits[--i] = '0';
	while (n > 0)
	{
		digits[--i] = '0' + n % 10;
		n /= 10;
	}
	out_write(farm, digits + i, 24 - i);
}
