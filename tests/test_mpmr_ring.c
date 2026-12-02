/*
    libids is licensed under the simplified BSD license:

    Copyright 2026, Andrew Gottemoller
    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification,
    are permitted provided that the following conditions are met:

    Redistributions of source code must retain the above copyright notice, this list of
    conditions and the following disclaimer.

    Redistributions in binary form must reproduce the above copyright notice, this list
    of conditions and the following disclaimer in the documentation and/or other materials
    provided with the distribution.

    Neither the name Andrew Gottemoller nor the names of its contributors may be used to
    endorse or promote products derived from this software without specific prior written
    permission.
 */


#include <ids/mpmr_ring.h>

#include <stdint.h>
#include <threads.h>

#include "test_utils.h"

static void
Test_Wrap (size_t capacity)
{
    struct ids_mpmr_ring        ring;
    struct ids_mpmr_ring_reader readers[2];
    Ids_MpmrRing_Init(&ring, capacity, readers, 2);
    atomic_store(&ring.reserve_cursor, SIZE_MAX);
    atomic_store(&ring.commit_cursor, SIZE_MAX);
    for(size_t i = 0; i < 2; ++i)
        atomic_store(&readers[i].read_cursor, SIZE_MAX);

    struct ids_mpmr_ring_range range = Ids_MpmrRing_Reserve(&ring, capacity);
    CHECK(range.count == 1 && range.start == capacity - 1);
    CHECK(Ids_MpmrRing_Empty(&ring, &readers[0]));
    Ids_MpmrRing_Commit(&ring, &range);
    if(capacity > 1)
    {
        range = Ids_MpmrRing_Reserve(&ring, capacity);
        CHECK(range.start == 0 && range.count == capacity - 1);
        Ids_MpmrRing_Commit(&ring, &range);
    }
    for(size_t i = 0; i < 2; ++i)
    {
        CHECK(Ids_MpmrRing_Count(&ring, &readers[i]) == capacity);
        range = Ids_MpmrRing_Peek(&ring, &readers[i], capacity);
        CHECK(range.count == 1 && range.start == capacity - 1);
        CHECK(Ids_MpmrRing_Full(&ring));
        CHECK(Ids_MpmrRing_Reserve(&ring, 1).count == 0);
        Ids_MpmrRing_Release(&readers[i], &range);
    }
    CHECK(Ids_MpmrRing_Space(&ring) == 1);
    Ids_MpmrRing_Reset(&ring);
    CHECK(Ids_MpmrRing_Space(&ring) == capacity);
    CHECK(Ids_MpmrRing_Empty(&ring, &readers[1]));
}

#define PRODUCER_COUNT  3
#define READER_COUNT    2
#define ENTRY_COUNT     10000
#define STRESS_CAPACITY 16


static struct ids_mpmr_ring        ring;
static struct ids_mpmr_ring_reader readers[READER_COUNT];
static size_t      slots[STRESS_CAPACITY], observed[READER_COUNT][PRODUCER_COUNT * ENTRY_COUNT];
static atomic_bool second_ready;

static int
ProducerMain (void* context)
{
    size_t thread_index = *(size_t*)context;
    for(size_t i = 0; i < ENTRY_COUNT; ++i)
    {
        struct ids_mpmr_ring_range range;
        while((range = Ids_MpmrRing_Reserve(&ring, 1)).count == 0)
            thrd_yield();
        slots[range.start] = thread_index * ENTRY_COUNT + i;
        if(range.cursor == 1) atomic_store(&second_ready, true);
        if(range.cursor == 0)
        {
            while(!atomic_load(&second_ready))
                thrd_yield();
            CHECK(atomic_load(&ring.commit_cursor) == 0);
        }
        Ids_MpmrRing_Commit(&ring, &range);
    }
    return 0;
}

static int
ReaderMain (void* context)
{
    size_t thread_index         = *(size_t*)context;
    size_t next[PRODUCER_COUNT] = {};
    for(size_t i = 0; i < PRODUCER_COUNT * ENTRY_COUNT;)
    {
        struct ids_mpmr_ring_range range = Ids_MpmrRing_Peek(&ring,
                                                             &readers[thread_index],
                                                             STRESS_CAPACITY);
        if(range.count == 0) thrd_yield();
        for(size_t j = 0; j < range.count; ++j)
        {
            size_t value = slots[range.start + j];
            CHECK(value / ENTRY_COUNT < PRODUCER_COUNT);
            CHECK(next[value / ENTRY_COUNT]++ == value % ENTRY_COUNT);
            observed[thread_index][i++] = value;
        }
        Ids_MpmrRing_Release(&readers[thread_index], &range);
    }
    return 0;
}

int
main (void)
{
    Test_Wrap(1);
    Test_Wrap(4);
    Ids_MpmrRing_Init(&ring, STRESS_CAPACITY, readers, READER_COUNT);
    size_t ids[PRODUCER_COUNT + READER_COUNT];
    thrd_t threads[PRODUCER_COUNT + READER_COUNT];
    for(size_t i = 0; i < PRODUCER_COUNT + READER_COUNT; ++i)
    {
        ids[i] = i < PRODUCER_COUNT ? i : i - PRODUCER_COUNT;
        CHECK(thrd_create(&threads[i], i < PRODUCER_COUNT ? ProducerMain : ReaderMain, &ids[i]) ==
              thrd_success);
    }
    for(size_t i = 0; i < PRODUCER_COUNT + READER_COUNT; ++i)
        CHECK(thrd_join(threads[i], nullptr) == thrd_success);
    for(size_t i = 0; i < PRODUCER_COUNT * ENTRY_COUNT; ++i)
        CHECK(observed[0][i] == observed[1][i]);
    return 0;
}
