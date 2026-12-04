/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_DD_GRID_MAPPER_H
#define INCLUDED_OFDM_DD_GRID_MAPPER_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_decimator.h>

namespace gr {
namespace ofdm {

class OFDM_API dd_grid_mapper : virtual public gr::sync_decimator
{
public:
    typedef std::shared_ptr<dd_grid_mapper> sptr;

    static sptr make(
        int M,
        int N,
        int pilot_delay,
        int pilot_doppler,
        int guard_delay,
        int guard_doppler,
        float pilot_amplitude
    );
};

} // namespace ofdm
} // namespace gr

#endif