
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "preamble_detector_impl.h"

#include <gnuradio/io_signature.h>
#include <pmt/pmt.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>
#include <vector>

namespace gr {
namespace ofdm {

// ------------------------------------------------------------
// Factory
// ------------------------------------------------------------

preamble_detector::sptr preamble_detector::make(
    int fft_size,
    int cp_length,
    float threshold)
{
    return gnuradio::make_block_sptr<preamble_detector_impl>(
        fft_size,
        cp_length,
        threshold);
}

// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------

preamble_detector_impl::preamble_detector_impl(
    int fft_size,
    int cp_length,
    float threshold)
    : gr::sync_block(
          "preamble_detector",
          gr::io_signature::make(
              1, 1, sizeof(gr_complex)),
          gr::io_signature::makev(
              4, 4,
              std::vector<int>{
                  sizeof(gr_complex),
                  sizeof(float),
                  sizeof(float),
                  sizeof(uint8_t)
              })),
      d_fft_size(fft_size),
      d_half_size(fft_size / 2),
      d_cp_length(cp_length),
      d_delay_samples(4 * (fft_size + cp_length)),
      d_min_plateau_width(
          std::max(1, cp_length / 4)),
      d_threshold(threshold),
      d_in_detection(false),
      d_plateau_start(0),
      d_plateau_end(0)
{
    if (fft_size < 4 || fft_size % 2 != 0) {
        throw std::invalid_argument(
            "FFT size must be even and >= 4");
    }

    if (cp_length < 1 || cp_length > fft_size) {
        throw std::invalid_argument(
            "CP length must be between 1 and FFT size");
    }

    if (threshold <= 0.0f || threshold >= 1.0f) {
        throw std::invalid_argument(
            "Threshold must be between 0 and 1");
    }

    // We create output tags explicitly.
    set_tag_propagation_policy(TPP_DONT);
}

// ------------------------------------------------------------
// Destructor
// ------------------------------------------------------------

preamble_detector_impl::~preamble_detector_impl() = default;

// ------------------------------------------------------------
// Work
// ------------------------------------------------------------

int preamble_detector_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* complex_output =
        static_cast<gr_complex*>(output_items[0]);

    float* metric_output =
        static_cast<float*>(output_items[1]);

    float* cfo_output =
        static_cast<float*>(output_items[2]);

    uint8_t* sync_output =
        static_cast<uint8_t*>(output_items[3]);

    const float epsilon = 1e-12f;
    const float pi = std::acos(-1.0f);

    const uint64_t input_start = nitems_read(0);
    const uint64_t output_start = nitems_written(0);

    for (int i = 0; i < noutput_items; ++i) {

        const uint64_t input_offset =
            input_start + static_cast<uint64_t>(i);

        const uint64_t output_offset =
            output_start + static_cast<uint64_t>(i);

        // ----------------------------------------------------
        // 1. Maintain correlation window
        // ----------------------------------------------------

        d_correlation_buffer.push_back(input[i]);

        if (d_correlation_buffer.size() >
            static_cast<std::size_t>(d_fft_size)) {

            d_correlation_buffer.pop_front();
        }

        // ----------------------------------------------------
        // 2. Delay complex samples
        // ----------------------------------------------------

        d_delay_buffer.push_back(input[i]);

        if (d_delay_buffer.size() >
            static_cast<std::size_t>(d_delay_samples)) {

            complex_output[i] =
                d_delay_buffer.front();

            d_delay_buffer.pop_front();

        } else {

            complex_output[i] =
                gr_complex(0.0f, 0.0f);
        }

        // Default diagnostic outputs.
        metric_output[i] = 0.0f;
        cfo_output[i] = 0.0f;
        sync_output[i] = 0;

        // ----------------------------------------------------
        // 3. Schmidl-Cox correlation
        // ----------------------------------------------------

        if (d_correlation_buffer.size() ==
            static_cast<std::size_t>(d_fft_size)) {

            gr_complex P(0.0f, 0.0f);
            float R = 0.0f;

            for (int m = 0; m < d_half_size; ++m) {

                const gr_complex a =
                    d_correlation_buffer[m];

                const gr_complex b =
                    d_correlation_buffer[m + d_half_size];

                P += std::conj(a) * b;
                R += std::norm(b);
            }

            const float metric =
                std::norm(P) /
                (R * R + epsilon);

            const float normalized_cfo =
                std::arg(P) /
                (2.0f * pi * d_half_size);

            metric_output[i] = metric;
            cfo_output[i] = normalized_cfo;

            // Absolute offset of the first sample
            // in the current correlation window.
            const uint64_t window_start =
                input_offset -
                static_cast<uint64_t>(d_fft_size) + 1;

            // ------------------------------------------------
            // 4. Detect correlation plateau
            // ------------------------------------------------

            const bool above_threshold =
                (R > epsilon) &&
                (metric >= d_threshold);

            if (above_threshold) {

                if (!d_in_detection) {

                    d_in_detection = true;
                    d_plateau_start = window_start;
                }

                d_plateau_end = window_start;

            } else if (d_in_detection) {

                // The plateau has ended.
                d_in_detection = false;

                const uint64_t plateau_width =
                    d_plateau_end -
                    d_plateau_start + 1;

                if (plateau_width >=
                    static_cast<uint64_t>(
                        d_min_plateau_width)) {

                    // ----------------------------------------
                    // 5. Estimate payload start
                    // ----------------------------------------

                    const uint64_t plateau_center =
                        d_plateau_start +
                        (plateau_width - 1) / 2;

                    // For an ideal plateau spanning
                    // [preamble_start,
                    //  preamble_start + CP],
                    // its center is CP/2 before
                    // the useful preamble start.
                    const uint64_t useful_start =
                        plateau_center +
                        static_cast<uint64_t>(
                            (d_cp_length + 1) / 2);

                    // The useful preamble occupies
                    // exactly FFT size samples.
                    const uint64_t payload_start =
                        useful_start +
                        static_cast<uint64_t>(
                            d_fft_size);

                    // Complex samples are delayed.
                    const uint64_t tag_offset =
                        payload_start +
                        static_cast<uint64_t>(
                            d_delay_samples);

                    // Never schedule a tag in the past.
                    if (tag_offset > output_offset) {

                        d_pending_tags.push_back(
                            tag_offset);
                    }
                }
            }
        }

        // ----------------------------------------------------
        // 6. Emit payload_start tags
        // ----------------------------------------------------

        while (!d_pending_tags.empty() &&
               d_pending_tags.front() <= output_offset) {

            if (d_pending_tags.front() ==
                output_offset) {

                add_item_tag(
                    0,
                    output_offset,
                    pmt::intern("payload_start"),
                    pmt::PMT_T);

                sync_output[i] = 1;
            }

            d_pending_tags.pop_front();
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr
