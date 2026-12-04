/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_DD_GRID_MAPPER_IMPL_H
#define INCLUDED_OFDM_DD_GRID_MAPPER_IMPL_H

#include <gnuradio/ofdm/dd_grid_mapper.h>
#include <gnuradio/gr_complex.h>

namespace gr {
namespace ofdm {

class dd_grid_mapper_impl : public dd_grid_mapper
{
private:
    int d_M;
    int d_N;

    int d_pilot_delay;
    int d_pilot_doppler;

    int d_guard_delay;
    int d_guard_doppler;

    int d_grid_size;
    int d_data_size;

    gr_complex d_pilot;

    static int calculate_data_size(
        int M,
        int N,
        int pilot_delay,
        int pilot_doppler,
        int guard_delay,
        int guard_doppler
    );

public:
    dd_grid_mapper_impl(
        int M,
        int N,
        int pilot_delay,
        int pilot_doppler,
        int guard_delay,
        int guard_doppler,
        float pilot_amplitude
    );

    ~dd_grid_mapper_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items
    ) override;
};

} // namespace ofdm
} // namespace gr

#endif