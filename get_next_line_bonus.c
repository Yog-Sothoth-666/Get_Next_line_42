/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ykhaldou <ykhaldou@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/29 15:40:07 by ykhaldou          #+#    #+#             */
/*   Updated: 2026/12/02 11:49:00 by ykhaldou         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

char	*read_line(int fd, char *stash)
{
	char	*buff;
	ssize_t	ret;

	buff = malloc((size_t)BUFFER_SIZE + 1);
	if (!buff)
		return (ft_free_null(stash));
	ret = 1;
	while (ret > 0)
	{
		ret = read(fd, buff, BUFFER_SIZE);
		if (ret < 0)
		{
			free(buff);
			return (ft_free_null(stash));
		}
		buff[ret] = '\0';
		stash = ft_strjoin(stash, buff);
		if (!stash)
			return (ft_free_null(buff));
		if (ft_strchr(stash, '\n'))
			break ;
	}
	free(buff);
	return (stash);
}

char	*extract_line(char *stash)
{
	size_t	i;

	i = 0;
	if (!stash || !stash[i])
		return (NULL);
	while (stash[i] != '\n' && stash[i])
		i++;
	if (stash[i] == '\n')
		i++;
	return (ft_substr(stash, 0, i));
}

char	*update_stash(char *stash, char **line)
{
	char	*nl;
	char	*update;

	nl = ft_strchr(stash, '\n');
	if (!nl || !nl[1])
		return (ft_free_null(stash));
	update = ft_substr(nl + 1, 0, ft_strlen(nl + 1));
	if (!update)
		*line = ft_free_null(*line);
	free(stash);
	return (update);
}

char	*get_next_line(int fd)
{
	static char	*stash[MAX_FD];
	char		*line;

	if (fd < 0 || fd >= MAX_FD || BUFFER_SIZE <= 0)
		return (NULL);
	stash[fd] = read_line(fd, stash[fd]);
	if (!stash[fd])
		return (NULL);
	line = extract_line(stash[fd]);
	if (!line)
	{
		stash[fd] = ft_free_null(stash[fd]);
		return (NULL);
	}
	stash[fd] = update_stash(stash[fd], &line);
	return (line);
}
