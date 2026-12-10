/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "isfft_impl.h"

#include <gnuradio/io_signature.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <cstddef>

namespace gr {
namespace ofdm {

isfft::sptr isfft::make(int M, int N)
{
    return gnuradio::make_block_sptr<isfft_impl>(M,N);
}

int isfft_impl::calculate_grid_size(int M, int N)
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

isfft_impl::isfft_impl(int M, int N)
    : gr::sync_block(
        "isfft",
        gr::io_signature::make(
            1,
            1,
            sizeof(gr_complex) *
            calculate_grid_size(M, N) // A be és kimenet M*N méretű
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
    d_normalization(1.0f / std::sqrt(static_cast<float>(d_grid_size))), // 1/sqrt(N*M)
    d_doppler_ifft(N),
    d_delay_fft(M),
    d_intermediate(d_grid_size)
{
    // A konstruktor csak inicializációs listából áll
}

isfft_impl::~isfft_impl(){}

int isfft_impl::work(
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

    // Egyes DD grid-ek transzformációja
    for (int i = 0; i < noutput_items; i++) {

        std::size_t grid_offset = static_cast<std::size_t>(i) * d_grid_size;

        // Doppler tengely mentén vett IFFT
        for (int l = 0; l < d_M; l++) {
            for (int k = 0; k < d_N; k++) {
                d_doppler_ifft.get_inbuf()[k] =
                    in[
                        grid_offset
                        + k * d_M
                        + l
                    ];
            }

            d_doppler_ifft.execute();

            // Át transzformáltunk egy doppler sort és elmentjük az intermediate mátrix-ban
            for (int n = 0; n < d_N; n++) {
                d_intermediate[n * d_M + l] = d_doppler_ifft.get_outbuf()[n];
            }
        }

        // FFT a delay tengely mentén
        for (int n = 0; n < d_N; n++) {

            // A már transzformált mátrixot tovább transzformáljuk a másik koordináta mentén
            std::copy_n(d_intermediate.data() + n * d_M, d_M, d_delay_fft.get_inbuf());

            d_delay_fft.execute();

            for (int m = 0; m < d_M; m++) {
                // A kiszámolt értékeket már a kimeneti vektorba másoljuk
                out[grid_offset + n * d_M + m] = d_delay_fft.get_outbuf()[m] * d_normalization;
            }
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr