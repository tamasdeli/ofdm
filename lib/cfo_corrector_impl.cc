/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "cfo_corrector_impl.h"

#include <gnuradio/io_signature.h>
#include <pmt/pmt.h>

#include <cmath>
#include <complex>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace gr {
namespace ofdm {

cfo_corrector::sptr cfo_corrector::make(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
{
    return gnuradio::make_block_sptr<cfo_corrector_impl>(
        fft_size,
        cp_length,
        symbols_per_frame);
}

cfo_corrector_impl::cfo_corrector_impl(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
    : gr::sync_block(
          "cfo_corrector",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) *
                  (fft_size + cp_length) *
                  symbols_per_frame), // TODO:  Ez esetleg lehetne csak egy bemenetes blokk, ahol csak a vektor méretét adjuk meg
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) *
                  (fft_size + cp_length) *
                  symbols_per_frame)),
      d_fft_size(fft_size),
      d_cp_length(cp_length),
      d_symbols_per_frame(symbols_per_frame),
      d_frame_length(
          (fft_size + cp_length) * symbols_per_frame)
{
    if (fft_size <= 0 ||
        cp_length < 0 ||
        symbols_per_frame <= 0) {
        throw std::invalid_argument(
            "cfo_corrector: invalid parameters");
    }

    // Nincs tag propagáció
    set_tag_propagation_policy(TPP_DONT);
}

cfo_corrector_impl::~cfo_corrector_impl() = default;

//   TX jel              CFO                    RX jel
//    s[k]           exp(j*2*pi*eps*k)           r[k]
//      |                    |                     ^
//      |                    v                     |
//      +------------------>[X]--------------------+
//
//  eps = delta_f / fs
//  r[k] = s[k] * exp(j*2*pi*eps*k)
// 
// A CFO mintánként más és más fázis változást okoz. Ezzel ellentétes forgatással tudjuk az effektust kompenzálni

int cfo_corrector_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    // A bemenetek közül az elsőre mutató constans pointer
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    // A kimenetek közül az elsőre mutató pointer, a tartalma változtatható dereferencia után
    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    const float pi = std::acos(-1.0f);

    // Éppen hol tartunk a frame-ek feldolgozásával, már hányadik frame-nél tartunk
    const uint64_t input_start = nitems_read(0);

    // Keressük meg a tag-eket a jelenleg feldolgozandó bemenetekben
    std::vector<tag_t> tags;

    get_tags_in_range(
        tags,
        0,
        input_start,
        input_start +
            static_cast<uint64_t>(noutput_items),
        pmt::intern("payload_start"));

    std::size_t tag_index = 0;

    // Minden frame-en lennie kell egy CFO információt tartalmazó tag-nek

    for (int frame = 0; frame < noutput_items; ++frame) {
        // Egy frame feldolgozása

        const uint64_t frame_offset = input_start + static_cast<uint64_t>(frame); // Az adott frame szám abszolút indexeléssel

        // Megkeressük az adott tag-et
        while (tag_index < tags.size() &&
               tags[tag_index].offset < frame_offset) { // Addig növeljük a tag_index-et amig el nem érjük a kellő offset-et
            ++tag_index;
        }

        // Ha a tag index nem megfelelő akkor hiba történt
        if (tag_index >= tags.size() ||
            tags[tag_index].offset != frame_offset) {
            throw std::runtime_error(
                "cfo_corrector: missing CFO tag");
        }

        // A CFO egy valós szám kell hogy legyen
        if (!pmt::is_real(tags[tag_index].value)) {
            throw std::runtime_error(
                "cfo_corrector: CFO must be real");
        }

        // Vegyük ki a tag-ben tárolt CFO értéket, amely ehhez a frame-hez tartozik
        const float normalized_cfo =
            static_cast<float>(
                pmt::to_double(tags[tag_index].value));

        // Nézzük meg hogy nem NaN és nem -Inf vagy +Inf
        if (!std::isfinite(normalized_cfo)) {
            throw std::runtime_error(
                "cfo_corrector: non-finite CFO");
        }

        ++tag_index; // A következő framehez a következő tag fog tartozni

        const gr_complex* frame_input = input + frame * d_frame_length; // a work függvény kezdő bemeneti pointere + adott frame számláló* frame méret
        gr_complex* frame_output = output + frame * d_frame_length;

        // Az adott omega frekvencia pont a mérttel ellentétesen üti ki a CFO hatását, ezért a minusz előjel
        // Ez egy fázis inkrementum egy mintára
        const float phase_increment = -2.0f * pi * normalized_cfo;

        // Ez a for ciklus egy frame-et mintáit szorozza végig az ellentétes irányú forgó vektorral
        for (int k = 0; k < d_frame_length; ++k) {

            const float phase = phase_increment * static_cast<float>(k);

            const gr_complex rotation(std::cos(phase), std::sin(phase));

            frame_output[k] = frame_input[k] * rotation;
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr
