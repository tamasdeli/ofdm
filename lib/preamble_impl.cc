/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "preamble_impl.h"
#include <gnuradio/io_signature.h>
#include <complex>
#include <cmath>

namespace gr {
namespace ofdm {

preamble::sptr preamble::make(int fft_size, int cp_length, int symbols_per_frame)
{
    return gnuradio::make_block_sptr<preamble_impl>(
        fft_size, cp_length, symbols_per_frame);
}


void preamble_impl::generate_preamble()
{
    std::vector<gr_complex> frequency(d_fft_size,
                                      gr_complex(0.0f, 0.0f));

    const int bpsk[8] = {1, 1, 1, -1, 1, -1, -1, 1};

    for (int k = 0; k < d_fft_size; k += 2) {
        frequency[k] = gr_complex(
            static_cast<float>(bpsk[k / 2]),
            0.0f
        );
    }

    std::vector<gr_complex> time(d_fft_size);

    const float pi = std::acos(-1.0f);

    // DFT implementáció
    for (int n = 0; n < d_fft_size; ++n) {
        gr_complex sum(0.0f, 0.0f);

        for (int k = 0; k < d_fft_size; ++k) {
            const float angle =
                2.0f * pi * k * n / d_fft_size;

            sum += frequency[k] *
                   std::polar(1.0f, angle);
        }

        time[n] = sum / static_cast<float>(d_fft_size);
    }

    d_preamble.clear();
    d_preamble.reserve(d_fft_size + d_cp_length);

    d_preamble.insert(
        d_preamble.end(),
        time.end() - d_cp_length,
        time.end());

    d_preamble.insert(
        d_preamble.end(),
        time.begin(),
        time.end());
}

preamble_impl::~preamble_impl() = default;

// A preamble vesz szimbólum számnyi szimbólumot és hozzá ad egy szimbólum hossznyi preambulumot
// Ezt a tesztelés és OTFS kompatibilitás miatt dinamikusabbá kell később tenni
preamble_impl::preamble_impl(int fft_size,
                             int cp_length,
                             int symbols_per_frame)
    : gr::sync_block(
          "preamble",
          gr::io_signature::make(
              1, 1,
              sizeof(gr_complex) *
                  (fft_size + cp_length) * symbols_per_frame),
          gr::io_signature::make(
              1, 1,
              sizeof(gr_complex) *
                  (fft_size + cp_length) * (symbols_per_frame + 1)))
{
    d_fft_size = fft_size;
    d_cp_length = cp_length;
    d_frame_length = (fft_size + cp_length) * symbols_per_frame;
    d_preamble_length = fft_size + cp_length;

    generate_preamble(); // a d_preamble változóba generálunk egy preambulumot egyszer a konstrukciónál
}

int preamble_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* in =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* out =
        static_cast<gr_complex*>(output_items[0]);

    const int output_frame_length =
        d_preamble_length + d_frame_length;

    for (int i = 0; i < noutput_items; ++i) {

        const gr_complex* input_frame =
            in + i * d_frame_length;

        gr_complex* output_frame =
            out + i * output_frame_length;

        std::copy(
            d_preamble.begin(),
            d_preamble.end(),
            output_frame);

        std::copy_n(
            input_frame,
            d_frame_length,
            output_frame + d_preamble_length);
    }

    return noutput_items;
}


} /* namespace ofdm */
} /* namespace gr */
