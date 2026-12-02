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


/*
    The mpmr ring manages multiple-producer-multiple-reader ring cursors. Every reader
    observes every committed index in reservation order. The caller owns the event storage
    and fixed reader array. Each reader is exclusively operated by one thread. The slowest
    reader limits producer space
 */


#ifndef IDS_MPMR_RING_H
#define IDS_MPMR_RING_H

#include <ids/sys.h>

#include <stdatomic.h>
#include <stddef.h>


/*
    A contiguous reserved or peeked range

    Accessible members:
        start -- the first index
        count -- the number of indexes
 */
struct ids_mpmr_ring_range
{
    size_t start;
    size_t count;

    size_t cursor;
};


/*
    A reader cursor, initialized by the ring
 */
struct ids_mpmr_ring_reader
{
    alignas(IDS_CACHE_LINE_SIZE) atomic_size_t read_cursor;
};

/*
    The mpmr ring itself

    Accessible members:
        capacity -- the number of indexes managed by the ring
        readers -- the fixed caller-owned reader array
        reader_count -- the number of readers
 */
struct ids_mpmr_ring
{
    size_t                                     capacity;
    struct ids_mpmr_ring_reader*               readers;
    size_t                                     reader_count;

    alignas(IDS_CACHE_LINE_SIZE) atomic_size_t reserve_cursor;
    alignas(IDS_CACHE_LINE_SIZE) atomic_size_t commit_cursor;
};


/*
    Initialize an empty ring and all readers. Capacity must be a nonzero power of two and
    reader_count must be nonzero. Requires exclusive access to the ring and readers
 */
inline void
Ids_MpmrRing_Init (struct ids_mpmr_ring*        ring,
                   size_t                       capacity,
                   struct ids_mpmr_ring_reader* readers,
                   size_t                       reader_count);

/*
    Reset the ring and every reader. Requires exclusive access to the ring and readers
 */
inline void
Ids_MpmrRing_Reset (struct ids_mpmr_ring* ring);


/*
    Return the number of committed indexes available to this reader. Reader thread only
 */
inline size_t
Ids_MpmrRing_Count (const struct ids_mpmr_ring* ring, const struct ids_mpmr_ring_reader* reader);

/*
    Return non-zero if this reader has no committed indexes. Reader thread only
 */
inline int
Ids_MpmrRing_Empty (const struct ids_mpmr_ring* ring, const struct ids_mpmr_ring_reader* reader);

/*
    Return an advisory snapshot of producer space. Scans all readers
 */
inline size_t
Ids_MpmrRing_Space (const struct ids_mpmr_ring* ring);

/*
    Return non-zero if no producer space was observed
 */
inline int
Ids_MpmrRing_Full (const struct ids_mpmr_ring* ring);

/*
    Reserve up to count contiguous slots; zero returned count means no space observed.  No full
    size_t cycle of reservations may elapse within one scan/CAS attempt
 */
inline struct ids_mpmr_ring_range
Ids_MpmrRing_Reserve (struct ids_mpmr_ring* ring, size_t count);

/*
    Publish a filled range to every reader. Commit waits for all preceding reservations.
    Every nonempty reservation must be committed unchanged, exactly once
 */
inline void
Ids_MpmrRing_Commit (struct ids_mpmr_ring* ring, const struct ids_mpmr_ring_range* range);

/*
    Peek up to count contiguous committed slots. A zero count means empty. Readers must not modify
    the events
 */
inline struct ids_mpmr_ring_range
Ids_MpmrRing_Peek (const struct ids_mpmr_ring*        ring,
                   const struct ids_mpmr_ring_reader* reader,
                   size_t                             count);

/*
    Release a previously peeked range unchanged before the next peek. The reader
    must not access the range afterward
 */
inline void
Ids_MpmrRing_Release (struct ids_mpmr_ring_reader* reader, const struct ids_mpmr_ring_range* range);


#include <ids/mpmr_ring_inl.h>


#endif
