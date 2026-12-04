/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "preamble_detector_impl.h"

#include <gnuradio/io_signature.h>
#include <pmt/pmt.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace gr {
namespace ofdm {

preamble_detector::sptr preamble_detector::make(
    int fft_size,
    int cp_length,
    int symbols_per_frame,
    float threshold)
{
    return gnuradio::make_block_sptr<preamble_detector_impl>(
        fft_size, cp_length, symbols_per_frame, threshold);
}


// ------------------------------------------------------------
// Plateau estimation
// ------------------------------------------------------------

uint64_t preamble_detector_impl::estimate_plateau_start(
    uint64_t search_start,
    uint64_t search_end) const
{
    const std::size_t width =
        static_cast<std::size_t>(d_cp_length) + 1;

    double best_score =
        -std::numeric_limits<double>::infinity();

    uint64_t best_start = search_start;

    if (d_metric_history.size() < width) {
        return best_start;
    }

    for (std::size_t i = 0;
         i + width <= d_metric_history.size();
         ++i) {

        const uint64_t start =
            d_metric_history[i].first;

        if (start < search_start || start > search_end) {
            continue;
        }

        double sum = 0.0;
        double sum_sq = 0.0;

        bool consecutive = true;

        for (std::size_t j = 0; j < width; ++j) {

            if (d_metric_history[i + j].first != start + j) {
                consecutive = false;
                break;
            }

            const double value =
                d_metric_history[i + j].second;

            sum += value;
            sum_sq += value * value;
        }

        if (!consecutive) {
            continue;
        }

        const double mean = sum / width;

        const double variance =
            std::max(
                0.0,
                sum_sq / width - mean * mean
            );

        // Prefer a high and approximately flat plateau.
        const double score = mean - variance;

        if (score > best_score) {
            best_score = score;
            best_start = start;
        }
    }

    return best_start;
}


// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------

preamble_detector_impl::preamble_detector_impl(
    int fft_size,
    int cp_length,
    int symbols_per_frame,
    float threshold)
    : gr::sync_block(
          "preamble_detector",
          gr::io_signature::make(1, 1, sizeof(gr_complex)),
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
      d_symbols_per_frame(symbols_per_frame),
      d_delay_samples(4 * (fft_size + cp_length)),
      d_min_plateau_width(std::max(1, cp_length)),
      d_threshold(threshold),
      d_in_detection(false),
      d_plateau_start(0),
      d_plateau_end(0),
      d_plateau_cfo(0.0f)
{
    if (fft_size < 4 || fft_size % 2 != 0)
        throw std::invalid_argument("FFT size must be even and >= 4");

    if (cp_length < 1 || cp_length > fft_size)
        throw std::invalid_argument("Invalid CP length");

    if (symbols_per_frame < 1)
        throw std::invalid_argument("Invalid symbols_per_frame");

    if (threshold <= 0.0f || threshold >= 1.0f)
        throw std::invalid_argument("Threshold must be between 0 and 1");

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
    
const uint64_t symbol_length =
    static_cast<uint64_t>(d_fft_size + d_cp_length);

const uint64_t frame_length =
    (static_cast<uint64_t>(d_symbols_per_frame) + 1)
    * symbol_length;

    const uint64_t guard_length =
        frame_length -
        static_cast<uint64_t>(d_cp_length);

    const std::size_t history_size =
        static_cast<std::size_t>(
            4 * (d_cp_length + 1) + 16);


    for (int i = 0; i < noutput_items; ++i) {

        const uint64_t input_offset =
            input_start + static_cast<uint64_t>(i);

        const uint64_t output_offset =
            output_start + static_cast<uint64_t>(i);


        // ----------------------------------------------------
        // Correlation input buffer
        // ----------------------------------------------------

        d_correlation_buffer.push_back(input[i]);

        if (d_correlation_buffer.size() >
            static_cast<std::size_t>(d_fft_size)) {

            d_correlation_buffer.pop_front();
        }


        // ----------------------------------------------------
        // Delayed complex output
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


        // ----------------------------------------------------
        // Default outputs
        // ----------------------------------------------------

        metric_output[i] = 0.0f;
        cfo_output[i] = 0.0f;
        sync_output[i] = 0;


        // ----------------------------------------------------
        // Schmidl-Cox correlation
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

                R += 0.5f *
                     (std::norm(a) + std::norm(b));
            }


            const float metric =
                std::norm(P) / (R * R + epsilon);

            const float normalized_cfo =
                std::arg(P) /
                (2.0f * pi * d_half_size);

            metric_output[i] = metric;
            cfo_output[i] = normalized_cfo;


            const uint64_t window_start =
                input_offset -
                static_cast<uint64_t>(d_fft_size) + 1;


            // ------------------------------------------------
            // Store metric history
            // ------------------------------------------------

            d_metric_history.emplace_back(
                window_start, metric);

            while (d_metric_history.size() > history_size) {
                d_metric_history.pop_front();
            }


            // ------------------------------------------------
            // Coarse preamble detection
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

                d_plateau_cfo = normalized_cfo;

            } else if (d_in_detection) {

                d_in_detection = false;

                const uint64_t plateau_width =
                    d_plateau_end -
                    d_plateau_start + 1;


                if (plateau_width >=
                    static_cast<uint64_t>(
                        d_min_plateau_width)) {


                    // ----------------------------------------
                    // Fine plateau estimation
                    // ----------------------------------------

                    const uint64_t search_start =
                        d_plateau_start >=
                        static_cast<uint64_t>(d_cp_length)
                            ? d_plateau_start -
                              static_cast<uint64_t>(d_cp_length)
                            : 0;

                    const uint64_t estimated_plateau_start =
                        estimate_plateau_start(
                            search_start,
                            d_plateau_end);


                    // Plateau center.
                    // For CP = 4, width = 5.

                    const uint64_t estimated_plateau_center =
                        estimated_plateau_start +
                        static_cast<uint64_t>(
                            d_cp_length / 2);


                    // ----------------------------------------
                    // Payload start
                    // ----------------------------------------

                    const uint64_t payload_start =
                        estimated_plateau_start +
                        symbol_length;


                    // ----------------------------------------
                    // Guard interval
                    // ----------------------------------------

                    const uint64_t candidate_preamble_start =
                        estimated_plateau_start;

                    if ((!d_have_last_preamble ||
                         candidate_preamble_start >=
                             d_last_preamble_start +
                             guard_length) &&

                        payload_start +
                            static_cast<uint64_t>(
                                d_delay_samples) >
                            output_offset) {


                        const uint64_t tag_offset =
                            payload_start +
                            static_cast<uint64_t>(
                                d_delay_samples);




                        // ------------------------------------
                        // Schedule payload tag
                        // ------------------------------------

                        d_pending_tags.push_back(
                            {tag_offset, d_plateau_cfo});

                        d_last_preamble_start =
                            candidate_preamble_start;

                        d_have_last_preamble = true;
                    }
                }
            }
        }


        // ----------------------------------------------------
        // Emit pending tags
        // ----------------------------------------------------

        while (!d_pending_tags.empty() &&
               d_pending_tags.front().offset <=
                   output_offset) {

            if (d_pending_tags.front().offset ==
                output_offset) {

                add_item_tag(
                    0,
                    output_offset,
                    pmt::intern("payload_start"),
                    pmt::from_float(
                        d_pending_tags.front().cfo));

                sync_output[i] = 1;
            }

            d_pending_tags.pop_front();
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr