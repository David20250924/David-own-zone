#ifndef __RINGBUF_H__
#define __RINGBUF_H__
#include "main.h"

#define RT_ALIGN_SIZE 4
#define RT_ALIGN_DOWN(size, align)  ((size) & ~((align) - 1))

#define rt_ringbuffer_space_len(rb) ((rb)->buffer_size - rt_ringbuffer_data_len(rb))

struct rt_ringbuffer
{
    uint8_t *buffer_ptr;

    uint16_t read_mirror : 1;
    uint16_t read_index : 15;
    uint16_t write_mirror : 1;
    uint16_t write_index : 15;

    int16_t buffer_size;
};

enum rt_ringbuffer_state
{
    RT_RINGBUFFER_EMPTY,
    RT_RINGBUFFER_FULL,
    /* half full is neither full nor empty */
    RT_RINGBUFFER_HALFFULL,
};

uint32_t rt_ringbuffer_data_len(struct rt_ringbuffer *rb);
void rt_ringbuffer_init(struct rt_ringbuffer *rb, uint8_t *pool, int16_t size);
uint32_t rt_ringbuffer_putchar(struct rt_ringbuffer *rb, const uint8_t ch);
uint32_t rt_ringbuffer_getchar(struct rt_ringbuffer *rb, uint8_t *ch);

#endif
