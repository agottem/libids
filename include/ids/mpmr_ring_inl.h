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


#include <ids/arith.h>

#include <assert.h>


inline size_t
Ids_MpmrRing_CalcSpace (const struct ids_mpmr_ring* ring, size_t cursor)
{
    size_t space = ring->capacity;
    for(size_t index = ring->reader_count; index-- > 0;)
    {
        size_t read_cursor = atomic_load_explicit(&ring->readers[index].read_cursor,
                                                  memory_order_acquire);
        size_t used        = cursor - read_cursor;
        if(used >= ring->capacity)
            return 0;

        space = IDS_MIN(space, ring->capacity - used);
    }

    return space;
}


inline void
Ids_MpmrRing_Init (struct ids_mpmr_ring*        ring,
                   size_t                       capacity,
                   struct ids_mpmr_ring_reader* readers,
                   size_t                       reader_count)
{
    assert(capacity > 0 && "MPMR ring capacity must be greater than zero");
    assert((capacity & (capacity - 1)) == 0 && "MPMR ring capacity must be a power of two");
    assert(reader_count > 0 && "MPMR ring reader count must be greater than zero");

    ring->capacity     = capacity;
    ring->readers      = readers;
    ring->reader_count = reader_count;
    atomic_init(&ring->reserve_cursor, 0);
    atomic_init(&ring->commit_cursor, 0);

    for(size_t index = reader_count; index-- > 0;)
        atomic_init(&readers[index].read_cursor, 0);
}

inline void
Ids_MpmrRing_Reset (struct ids_mpmr_ring* ring)
{
    atomic_store_explicit(&ring->reserve_cursor, 0, memory_order_relaxed);
    atomic_store_explicit(&ring->commit_cursor,  0, memory_order_relaxed);

    for(size_t index = ring->reader_count; index-- > 0;)
        atomic_store_explicit(&ring->readers[index].read_cursor, 0, memory_order_relaxed);
}

inline size_t
Ids_MpmrRing_Count (const struct ids_mpmr_ring* ring, const struct ids_mpmr_ring_reader* reader)
{
    size_t read_cursor   = atomic_load_explicit(&reader->read_cursor, memory_order_relaxed);
    size_t commit_cursor = atomic_load_explicit(&ring->commit_cursor, memory_order_relaxed);

    return commit_cursor - read_cursor;
}

inline int
Ids_MpmrRing_Empty (const struct ids_mpmr_ring* ring, const struct ids_mpmr_ring_reader* reader)
{
    return Ids_MpmrRing_Count(ring, reader) == 0;
}


inline size_t
Ids_MpmrRing_Space (const struct ids_mpmr_ring* ring)
{
    size_t reserve_cursor = atomic_load_explicit(&ring->reserve_cursor, memory_order_acquire);
    return Ids_MpmrRing_CalcSpace(ring, reserve_cursor);
}

inline int
Ids_MpmrRing_Full (const struct ids_mpmr_ring* ring)
{
    return Ids_MpmrRing_Space(ring) == 0;
}

inline struct ids_mpmr_ring_range
Ids_MpmrRing_Reserve (struct ids_mpmr_ring* ring, size_t count)
{
    size_t start;
    size_t reserved;
    size_t next_cursor;
    size_t reserve_cursor = atomic_load_explicit(&ring->reserve_cursor, memory_order_acquire);

    do
    {
        start         = reserve_cursor & (ring->capacity - 1);
        size_t space  = Ids_MpmrRing_CalcSpace(ring, reserve_cursor);
        size_t contig = ring->capacity - start;
        reserved      = IDS_MIN(IDS_MIN(count, space), contig);

        next_cursor = reserve_cursor + reserved;
    } while(!atomic_compare_exchange_weak_explicit(&ring->reserve_cursor,
                                                   &reserve_cursor,
                                                   next_cursor,
                                                   memory_order_acq_rel,
                                                   memory_order_acquire));

    struct ids_mpmr_ring_range range = {.start  = start,
                                        .count  = reserved,
                                        .cursor = reserve_cursor};
    return range;
}

inline void
Ids_MpmrRing_Commit (struct ids_mpmr_ring* ring, const struct ids_mpmr_ring_range* range)
{
    if(range->count == 0)
        return;

    while(atomic_load_explicit(&ring->commit_cursor, memory_order_acquire) != range->cursor);

    atomic_store_explicit(&ring->commit_cursor, range->cursor + range->count, memory_order_release);
}

inline struct ids_mpmr_ring_range
Ids_MpmrRing_Peek (const struct ids_mpmr_ring*        ring,
                   const struct ids_mpmr_ring_reader* reader,
                   size_t                             count)
{
    size_t read_cursor   = atomic_load_explicit(&reader->read_cursor, memory_order_relaxed);
    size_t commit_cursor = atomic_load_explicit(&ring->commit_cursor, memory_order_acquire);
    size_t avail         = commit_cursor - read_cursor;
    size_t start         = read_cursor & (ring->capacity - 1);
    size_t contig        = ring->capacity - start;

    struct ids_mpmr_ring_range range = {.start  = start,
                                        .count  = IDS_MIN(IDS_MIN(count, avail), contig),
                                        .cursor = read_cursor};
    return range;
}

inline void
Ids_MpmrRing_Release (struct ids_mpmr_ring_reader* reader, const struct ids_mpmr_ring_range* range)
{
    atomic_store_explicit(&reader->read_cursor, range->cursor + range->count, memory_order_release);
}
