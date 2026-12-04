
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_FRAME_EXTRACTOR_IMPL_H
#define INCLUDED_OFDM_FRAME_EXTRACTOR_IMPL_H

#include <gnuradio/ofdm/frame_extractor.h>
#include <gnuradio/gr_complex.h>
#include <vector>

namespace gr {
namespace ofdm {

class frame_extractor_impl : public frame_extractor
{
private:
    enum class State
    {
        SEARCHING,
        COLLECTING
    };

    State d_state;

    int d_fft_size;
    int d_cp_length;
    int d_symbols_per_frame;
    int d_frame_length;

    int d_samples_collected;

    std::vector<gr_complex> d_frame_buffer;

    // CFO estimate belonging to the current frame.
    // Unit: cycles per sample.
    float d_frame_cfo;

public:
    frame_extractor_impl(
        int fft_size,
        int cp_length,
        int symbols_per_frame
    );

    ~frame_extractor_impl() override;

    void forecast(
        int noutput_items,
        gr_vector_int& ninput_items_required
    ) override;

    int general_work(
        int noutput_items,
        gr_vector_int& ninput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items
    ) override;
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_FRAME_EXTRACTOR_IMPL_H */
