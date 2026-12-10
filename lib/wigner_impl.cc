/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "wigner_impl.h"

#include <gnuradio/io_signature.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <cstddef>

namespace gr {
namespace ofdm {

wigner::sptr wigner::make(int M, int N)
{
    return gnuradio::make_block_sptr<wigner_impl>(
        M,
        N
    );
}

int wigner_impl::calculate_grid_size(int M, int N)
{
    if (M <= 0 || N <= 0) {
        throw std::invalid_argument(
            "M and N must be positive"
        );
    }

    // N*M-et el kell tudnunk tárolni egy int-ben
    if (M > std::numeric_limits<int>::max() / N) {
        throw std::invalid_argument(
            "Grid size is too large"
        );
    }

    return M * N;
}

wigner_impl::wigner_impl(int M, int N)
    : gr::sync_block(
        "wigner",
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
    d_fft(M)
{
}

wigner_impl::~wigner_impl()
{
}

/*
 * Discrete Wigner Transzformáció, az időtartománybeli vektorokon a mátrixban FFT transzformációt végzünk.
 * A bemeneti mintasorozatot szeretnénk idő-frekvencia tartományba transzformálni.
 * A szumma gyakorlatilag egy DFT, mely veszi a bemeneti minták első M hosszú részét és FFT segítségével
 * frekvenciatartományba transzformálja, majd ezután jön a következő M számú minta, melyet az n*M iterál
 * a szummában. Gyarkorlatias megfogalmazással egy komplex minta sorozatot alakítunk OFDM időtartománybeli
 * több szimbólum idejű reprezentációjává (TF). 
 *
 *                        M-1
 *                 1      ----
 * Y_TF[n,m] = -------- * \    r[n*M + l] * exp(-j*2*pi*m*l/M)
 *              sqrt(M)   /___
 *                        l=0
 *
 *   M : Az alvivők számossága
 *   N : Ennyi idő bin-ünk van
 *   n : Idő bin index
 *   m : Alvivő index
 *   l : Idő minta index
 *
 *   r     : Vett időtartománybeli jel
 *   Y_TF  : Time-Frequency mátrix
 *
 */

int wigner_impl::work(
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

    for (int i = 0; i < noutput_items; i++) {

        std::size_t grid_offset =
            static_cast<std::size_t>(i)
            * d_grid_size;

        for (int n = 0; n < d_N; n++) {

            std::size_t row_offset =
                grid_offset
                + static_cast<std::size_t>(n)
                * d_M;

            std::copy_n(
                in + row_offset,
                d_M,
                d_fft.get_inbuf()
            );

            // M pontos FFT elvégzése
            d_fft.execute();

            for (int m = 0; m < d_M; m++) {

                out[row_offset + m] =
                    d_fft.get_outbuf()[m]
                    * d_normalization;
            }
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr