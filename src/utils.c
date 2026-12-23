#include "../includes/lem_in.h"

/* Output buffer for efficient writing */
static char	g_buf[65536];
static int	g_buf_len = 0;

void	buf_flush(void)
{
	if (g_buf_len > 0)
	{
		write(1, g_buf, g_buf_len);
		g_buf_len = 0;
	}
}

static void	buf_write(const char *s, int n)
{
	int	i;

	i = 0;
	while (i < n)
	{
		if (g_buf_len >= 65536)
			buf_flush();
		g_buf[g_buf_len++] = s[i];
		i++;
	}
}

void	ft_putchar(char c)
{
	buf_write(&c, 1);
}

void	ft_putstr(char *s)
{
	if (!s)
		return ;
	buf_write(s, ft_strlen(s));
}

void	ft_putnbr(int n)
{
	char	buf[12];
	int		len;
	int		neg;
	int		tmp;
	int		i;

	neg = 0;
	len = 0;
	if (n < 0)
	{
		neg = 1;
		n = -n;
	}
	if (n == 0)
	{
		buf[len++] = '0';
	}
	else
	{
		tmp = n;
		while (tmp > 0)
		{
			len++;
			tmp /= 10;
		}
		i = len - 1;
		while (n > 0)
		{
			buf[i--] = '0' + (n % 10);
			n /= 10;
		}
	}
	if (neg)
	{
		char minus = '-';
		buf_write(&minus, 1);
	}
	buf_write(buf, len);
}

void	ft_raw_write(const char *s, int n)
{
	write(1, s, n);
}

int		ft_strlen(const char *s)
{
	int	i;

	i = 0;
	if (!s)
		return (0);
	while (s[i])
		i++;
	return (i);
}

char	*ft_strdup(const char *s)
{
	char	*dst;
	int		len;
	int		i;

	if (!s)
		return (NULL);
	len = ft_strlen(s);
	dst = (char *)malloc(len + 1);
	if (!dst)
		return (NULL);
	i = 0;
	while (i < len)
	{
		dst[i] = s[i];
		i++;
	}
	dst[i] = '\0';
	return (dst);
}

char	*ft_strndup(const char *s, int n)
{
	char	*dst;
	int		i;

	if (!s)
		return (NULL);
	dst = (char *)malloc(n + 1);
	if (!dst)
		return (NULL);
	i = 0;
	while (i < n && s[i])
	{
		dst[i] = s[i];
		i++;
	}
	dst[i] = '\0';
	return (dst);
}

int		ft_strcmp(const char *s1, const char *s2)
{
	while (*s1 && *s1 == *s2)
	{
		s1++;
		s2++;
	}
	return ((unsigned char)*s1 - (unsigned char)*s2);
}

int		ft_atoi(const char *s)
{
	int	sign;
	int	result;

	sign = 1;
	result = 0;
	while (*s == ' ' || (*s >= 9 && *s <= 13))
		s++;
	if (*s == '-' || *s == '+')
	{
		if (*s == '-')
			sign = -1;
		s++;
	}
	while (*s >= '0' && *s <= '9')
	{
		result = result * 10 + (*s - '0');
		s++;
	}
	return (sign * result);
}

char	*ft_strchr(const char *s, int c)
{
	while (*s)
	{
		if (*s == (char)c)
			return ((char *)s);
		s++;
	}
	if (c == '\0')
		return ((char *)s);
	return (NULL);
}

int		ft_isdigit(int c)
{
	return (c >= '0' && c <= '9');
}

int		ft_isspace(int c)
{
	return (c == ' ' || c == '\t' || c == '\n' || c == '\r'
		|| c == '\v' || c == '\f');
}

void	error_exit(void)
{
	buf_flush();
	write(1, "ERROR\n", 6);
	exit(1);
}
