#include "lem_in.h"

/* zeroed allocation that never returns NULL */
void	*ft_alloc(t_farm *farm, size_t count, size_t size)
{
	char	*mem;
	size_t	i;

	if (count == 0)
		count = 1;
	if (count > (size_t)-1 / size)
		error_exit(farm);
	mem = malloc(count * size);
	if (!mem)
		error_exit(farm);
	i = 0;
	while (i < count * size)
		mem[i++] = 0;
	return (mem);
}

void	ft_memcpy(char *dst, const char *src, size_t n)
{
	size_t	i;

	i = 0;
	while (i < n)
	{
		dst[i] = src[i];
		i++;
	}
}

int	ft_same(const char *a, const char *b, size_t n)
{
	size_t	i;

	i = 0;
	while (i < n && a[i] == b[i])
		i++;
	return (i == n);
}

int	ft_isdigit(char c)
{
	return (c >= '0' && c <= '9');
}

/* the whole slice must be one integer that fits in an int */
int	parse_int(const char *s, size_t len, int *value)
{
	long	n;
	int		sign;
	size_t	i;

	i = 0;
	n = 0;
	sign = 1;
	if (len > 0 && (s[0] == '-' || s[0] == '+'))
	{
		if (s[0] == '-')
			sign = -1;
		i++;
	}
	if (i == len)
		return (0);
	while (i < len)
	{
		if (!ft_isdigit(s[i]))
			return (0);
		n = n * 10 + (s[i++] - '0');
		if (n > (long)INT_LIMIT + (sign < 0))
			return (0);
	}
	*value = (int)(n * sign);
	return (1);
}
