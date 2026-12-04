/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "sfft_impl.h"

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

sfft::sptr sfft::make(int M, int N)
{
    return gnuradio::make_block_sptr<sfft_impl>(M, N);
}

/*
 * Validate grid dimensions
 */

int sfft_impl::calculate_grid_size(int M, int N)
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

sfft_impl::sfft_impl(int M, int N)
    : gr::sync_block(
        "sfft",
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
        1.0f / std::sqrt(
            static_cast<float>(d_grid_size)
        )
    ),
    d_ifft(M),
    d_fft(N),
    d_intermediate(d_grid_size)
{
}

/*
 * Destructor
 */

sfft_impl::~sfft_impl()
{
}

/*
 * Symplectic Finite Fourier Transform
 */

int sfft_impl::work(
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
     * Process each OTFS frame
     */

    for (int i = 0; i < noutput_items; i++) {

        std::size_t grid_offset =
            static_cast<std::size_t>(i)
            * d_grid_size;

        /*
         * Step 1:
         * M-point IFFT along the frequency axis
         */

        for (int n = 0; n < d_N; n++) {

            std::size_t row_offset =
                static_cast<std::size_t>(n)
                * d_M;

            std::copy_n(
                in + grid_offset + row_offset,
                d_M,
                d_ifft.get_inbuf()
            );

            d_ifft.execute();

            std::copy_n(
                d_ifft.get_outbuf(),
                d_M,
                d_intermediate.data() + row_offset
            );
        }

        /*
         * Step 2:
         * N-point FFT along the time axis
         */

        for (int l = 0; l < d_M; l++) {

            /*
             * Collect one column
             */

            for (int n = 0; n < d_N; n++) {

                d_fft.get_inbuf()[n] =
                    d_intermediate[n * d_M + l];
            }

            d_fft.execute();

            /*
             * Reconstruct the Delay-Doppler grid
             * and apply unitary normalization
             */

            for (int k = 0; k < d_N; k++) {

                out[grid_offset + k * d_M + l] =
                    d_fft.get_outbuf()[k]
                    * d_normalization;
            }
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr