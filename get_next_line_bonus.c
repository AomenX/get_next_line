/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ammomen <ammomen@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 22:33:06 by marvin            #+#    #+#             */
/*   Updated: 2026/11/15 00:23:42 by ammomen          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

/*
 * Find the node associated with the requested file descriptor.
 * If none exists, allocate and initialize a new node
 * and insert it at the beginning of the linked list.
 * Return NULL if allocation fails.
 */
t_gnl_node	*ft_get_node(t_gnl_node **head, int fd)
{
	t_gnl_node	*node;

	node = *head;
	while (node)
	{
		if (node->fd == fd)
			return (node);
		node = node->next;
	}
	node = malloc(sizeof(t_gnl_node));
	if (!node)
		return (NULL);
	node->fd = fd;
	node->buffer.data = NULL;
	node->buffer.capacity = 0;
	node->buffer.start = 0;
	node->buffer.end = 0;
	node->next = *head;
	*head = node;
	return (node);
}

/*
 * Remove a node using a pointer-to-pointer traversal,
 * allowing uniform removal from any position in the list.
 * Release both the internal buffer and the node itself.
 */
void	ft_remove_node(t_gnl_node **head, t_gnl_node *node)
{
	t_gnl_node	**link;

	link = head;
	while (*link && *link != node)
		link = &(*link)->next;
	if (!*link)
		return ;
	*link = node->next;
	free(node->buffer.data);
	free(node);
}

/*
 * Extract bytes into an independently allocated, null-terminated string.
 * Advance the start index only after successful allocation and copying.
 */
char	*ft_buffer_extract(t_buffer *buffer, size_t length)
{
	char	*line;
	size_t	remaining;
	size_t	i;

	remaining = buffer->end - buffer->start;
	if (length == 0 || length > remaining || length == SIZE_MAX)
		return (NULL);
	line = malloc(length + 1);
	if (!line)
		return (NULL);
	i = 0;
	while (i < length)
	{
		line[i] = buffer->data[buffer->start + i];
		i++;
	}
	line[i] = '\0';
	buffer->start += length;
	return (line);
}

/*
 * Search existing buffered data before reading additional bytes.
 * Scan newly appended bytes to avoid redundant searches.
 * Return 1 on newline, 0 on EOF, or -1 on failure.
 */
int	ft_buffer_fill(int fd, t_buffer *buffer, size_t *newline)
{
	ssize_t	bytes_read;
	size_t	scan_start;

	if (ft_buffer_find_newline(buffer, buffer->start, newline))
		return (1);
	while (1)
	{
		if (!ft_buffer_reserve(buffer, BUFFER_SIZE))
			return (-1);
		scan_start = buffer->end;
		bytes_read = read(fd, buffer->data + buffer->end, BUFFER_SIZE);
		if (bytes_read < 0)
			return (-1);
		if (bytes_read == 0)
			return (0);
		buffer->end += bytes_read;
		if (ft_buffer_find_newline(buffer, scan_start, newline))
			return (1);
	}
}

/*
 * Return the next line using independent state for each descriptor.
 * A single static head pointer preserves the linked list across calls.
 * Release descriptor state on failure or when buffered data is consumed.
 * The caller is responsible for freeing the returned line.
 */
char	*get_next_line(int fd)
{
	static t_gnl_node	*head;
	t_gnl_node			*node;
	size_t				newline;
	int					status;
	char				*line;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	node = ft_get_node(&head, fd);
	if (!node)
		return (NULL);
	status = ft_buffer_fill(fd, &node->buffer, &newline);
	if (status == -1 || (status == 0
			&& node->buffer.start == node->buffer.end))
		return (ft_remove_node(&head, node), NULL);
	if (status == 1)
		line = ft_buffer_extract(&node->buffer,
				newline - node->buffer.start + 1);
	else
		line = ft_buffer_extract(&node->buffer,
				node->buffer.end - node->buffer.start);
	if (!line || node->buffer.start == node->buffer.end)
		ft_remove_node(&head, node);
	return (line);
}
