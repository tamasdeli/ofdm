
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_FFT_IMPL_H
#define INCLUDED_OFDM_FFT_IMPL_H

#include <gnuradio/ofdm/fft.h>
#include <gnuradio/fft/fft.h>

#include <memory>

namespace gr {
namespace ofdm {

class fft_impl : public fft
{
private:
    int d_fft_size;

    std::unique_ptr<gr::fft::fft_complex_fwd> d_fft;

public:
    fft_impl(int fft_size);

    ~fft_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items) override;
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_FFT_IMPL_H */
