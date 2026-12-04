/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "heisenberg_impl.h"
#include <gnuradio/io_signature.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <cstddef>

namespace gr {
namespace ofdm {

/*
 * Factory function
 */

heisenberg::sptr heisenberg::make(int M, int N)
{
    return gnuradio::make_block_sptr<heisenberg_impl>(
        M,
        N
    );
}

/*
 * Validate grid dimensions
 */

int heisenberg_impl::calculate_grid_size(int M, int N)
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

/*
 * Constructor
 */

heisenberg_impl::heisenberg_impl(int M, int N)
    : gr::sync_block(
        "heisenberg",

        gr::io_signature::make(
            1,
            1,
            sizeof(gr_complex) *
            calculate_grid_size(M, N)
        ),

        gr::io_signature::make(
            1,
            1,
            sizeof(gr_complex) *
            calculate_grid_size(M, N)
        )
    ),

    d_M(M),
    d_N(N),
    d_grid_size(calculate_grid_size(M, N)),

    d_normalization(
        1.0f / std::sqrt(static_cast<float>(M))
    ),

    d_ifft(M)
{
}

/*
 * Destructor
 */

heisenberg_impl::~heisenberg_impl()
{
}

/*
 * Heisenberg transform
 */

int heisenberg_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items
)
{
    const gr_complex* in =
        static_cast<const gr_complex*>(
            input_items[0]
        );

    gr_complex* out =
        static_cast<gr_complex*>(
            output_items[0]
        );

    /*
     * Process each incoming OTFS grid
     */

    for (int i = 0; i < noutput_items; i++) {

        std::size_t grid_offset =
            static_cast<std::size_t>(i)
            * d_grid_size;

        /*
         * Process each time slot
         */

        for (int n = 0; n < d_N; n++) {

            std::size_t row_offset =
                grid_offset
                + static_cast<std::size_t>(n) * d_M;

            /*
             * Copy one TF matrix row
             * into the IFFT input buffer
             */

            std::copy_n(
                in + row_offset,
                d_M,
                d_ifft.get_inbuf()
            );

            /*
             * Execute M-point IFFT
             */

            d_ifft.execute();

            /*
             * Normalize and serialize
             * the time-domain samples
             */

            for (int q = 0; q < d_M; q++) {

                out[row_offset + q] =
                    d_ifft.get_outbuf()[q]
                    * d_normalization;
            }
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr