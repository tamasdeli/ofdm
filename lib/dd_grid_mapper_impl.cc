/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "dd_grid_mapper_impl.h"

#include <gnuradio/io_signature.h>
#include <stdexcept>
#include <cmath>
#include <limits>
#include <cstddef>

namespace gr {
namespace ofdm {

namespace {

int calculate_grid_size(int M, int N)
{
    if (M <= 0 || N <= 0) {
        throw std::invalid_argument(
            "M and N must be positive"
        );
    }

    if (M > std::numeric_limits<int>::max() / N) {
        throw std::invalid_argument(
            "Grid size is too large"
        );
    }

    return M * N;
}

} // anonymous namespace


dd_grid_mapper::sptr dd_grid_mapper::make(
    int M,
    int N,
    int pilot_delay,
    int pilot_doppler,
    int guard_delay,
    int guard_doppler,
    float pilot_amplitude
)
{
    return gnuradio::make_block_sptr<dd_grid_mapper_impl>(
        M,
        N,
        pilot_delay,
        pilot_doppler,
        guard_delay,
        guard_doppler,
        pilot_amplitude
    );
}


/*
 * Calculate the number of available data cells
 * and validate grid geometry.
 */

int dd_grid_mapper_impl::calculate_data_size(
    int M,
    int N,
    int pilot_delay,
    int pilot_doppler,
    int guard_delay,
    int guard_doppler
)
{
    int grid_size = calculate_grid_size(M, N);

    if (guard_delay < 0 || guard_doppler < 0) {
        throw std::invalid_argument(
            "Guard sizes must be non-negative"
        );
    }

    if (pilot_delay < 0 || pilot_delay >= M) {
        throw std::invalid_argument(
            "Invalid pilot delay index"
        );
    }

    if (pilot_doppler < 0 || pilot_doppler >= N) {
        throw std::invalid_argument(
            "Invalid pilot Doppler index"
        );
    }

    if (guard_delay > pilot_delay ||
        guard_delay > M - 1 - pilot_delay) {

        throw std::invalid_argument(
            "Delay guard exceeds grid boundaries"
        );
    }

    if (guard_doppler > pilot_doppler ||
        guard_doppler > N - 1 - pilot_doppler) {

        throw std::invalid_argument(
            "Doppler guard exceeds grid boundaries"
        );
    }

    int reserved_cells =
        (2 * guard_delay + 1) *
        (2 * guard_doppler + 1);

    int data_size = grid_size - reserved_cells;

    if (data_size <= 0) {
        throw std::invalid_argument(
            "No available data cells"
        );
    }

    return data_size;
}


/*
 * Constructor
 */

dd_grid_mapper_impl::dd_grid_mapper_impl(
    int M,
    int N,
    int pilot_delay,
    int pilot_doppler,
    int guard_delay,
    int guard_doppler,
    float pilot_amplitude
)
    : gr::sync_decimator(
        "dd_grid_mapper",

        gr::io_signature::make(
            1,
            1,
            sizeof(gr_complex)
        ),

        gr::io_signature::make(
            1,
            1,
            sizeof(gr_complex) *
            calculate_grid_size(M, N)
        ),

        calculate_data_size(
            M,
            N,
            pilot_delay,
            pilot_doppler,
            guard_delay,
            guard_doppler
        )
    )
{
    d_M = M;
    d_N = N;

    d_pilot_delay = pilot_delay;
    d_pilot_doppler = pilot_doppler;

    d_guard_delay = guard_delay;
    d_guard_doppler = guard_doppler;

    d_grid_size = M * N;
    d_data_size = decimation();

    if (!std::isfinite(pilot_amplitude) ||
        pilot_amplitude <= 0.0f) {

        throw std::invalid_argument(
            "Pilot amplitude must be finite and positive"
        );
    }

    d_pilot = gr_complex(pilot_amplitude, 0.0f);
}


/*
 * Destructor
 */

dd_grid_mapper_impl::~dd_grid_mapper_impl()
{
}


/*
 * Delay-Doppler grid mapping
 */

int dd_grid_mapper_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items
)
{
    const gr_complex* in =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* out =
        static_cast<gr_complex*>(output_items[0]);

    std::size_t input_index = 0;

    for (int i = 0; i < noutput_items; i++) {

        for (int k = 0; k < d_N; k++) {

            for (int l = 0; l < d_M; l++) {

                std::size_t output_index =
                    static_cast<std::size_t>(i) *
                    d_grid_size +
                    k * d_M + l;

                // Pilot cell
                if (k == d_pilot_doppler &&
                    l == d_pilot_delay) {

                    out[output_index] = d_pilot;
                }

                // Guard cell
                else if (
                    std::abs(k - d_pilot_doppler)
                        <= d_guard_doppler &&
                    std::abs(l - d_pilot_delay)
                        <= d_guard_delay
                ) {

                    out[output_index] =
                        gr_complex(0.0f, 0.0f);
                }

                // Data cell
                else {

                    out[output_index] =
                        in[input_index];

                    input_index++;
                }
            }
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr