/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_utils_bonus.c                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ykhaldou <ykhaldou@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/29 15:52:59 by ykhaldou          #+#    #+#             */
/*   Updated: 2026/12/02 11:37:06 by ykhaldou         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

size_t	ft_strlen(char *s)
{
	size_t i;

	i = 0;
	while (s && s[i])
		i++;
	return (i);
}

void	*ft_free_null(char *ptr)
{
	free(ptr);
	return (NULL);
}

char	*ft_strchr(char *s, int c)
{
	if (!s)
		return (NULL);
	while (*s)
	{
		if (*s == (char)c)
			return (s);
		s++;
	}
	if ((char)c == '\0')
		return (s);
	return (NULL);
}

char	*ft_strjoin(char *stash, char *buff)
{
	size_t	i;
	size_t	j;
	char	*tmp;

	i = 0;
	j = 0;
	tmp = malloc(ft_strlen(stash) + ft_strlen(buff) + 1);
	if (!tmp)
		return (ft_free_null(stash));
	while (stash && stash[i])
	{
		tmp[i] = stash[i];
		i++;
	}
	while (buff[j])
	{
		tmp[i + j] = buff[j];
		j++;
	}
	tmp[i + j] = '\0';
	free(stash);
	return (tmp);
}
char	*ft_substr(char *s, size_t start, size_t len)
{
	size_t	i;
	char	*new;

	i = 0;
	if (!s)
		return (NULL);
	new = malloc(len + 1);
	if (!new)
		return (NULL);
	while (i < len)
	{
		new[i] = s[start + i];
		i++;
	}
	new[i] = '\0';
	return (new);
}


