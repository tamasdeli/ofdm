/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "cp_remover_impl.h"

#include <gnuradio/io_signature.h>
#include <gnuradio/gr_complex.h>

#include <cstring>
#include <stdexcept>

namespace gr {
namespace ofdm {

// A make függvényt már a cp_remover osztályban deklaráltuk, hogy létezik. Az implementációs osztályban definiáljuk
cp_remover::sptr cp_remover::make(
    int fft_size,
    int cp_length)
{
    // A make gyakorlatilag csak a konstruktort hívja meg a paraméterekkel és visszaad egy shared pointert
    return gnuradio::make_block_sptr<cp_remover_impl>(
        fft_size,
        cp_length);
}

// Ezt a konstruktort hívja a make függvény
cp_remover_impl::cp_remover_impl(
    int fft_size,
    int cp_length)
    : gr::sync_block(
          "cp_remover",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) * (fft_size + cp_length)), // A bemenet mérete a szimbólum hossz plusz a cp hossz
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) * fft_size)), // A kimeneten mivel levettük a cp-t ezért cp hosszal rövidebb a szimbólum
      d_fft_size(fft_size),
      d_cp_length(cp_length),
      d_symbol_length(fft_size + cp_length)
{
    if (fft_size <= 0) {
        throw std::invalid_argument(
            "FFT size must be positive");
    }

    // A korlátot a kísérletezés miatt feloldottam
    // if (cp_length < 0 || cp_length > fft_size) {
    if (cp_length < 0) {
        throw std::invalid_argument(
            "CP length must be bigger than 0");
    }

    set_tag_propagation_policy(TPP_DONT);
}

cp_remover_impl::~cp_remover_impl() = default;

int cp_remover_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    // Az i az elvárt kiemeneti adatok számáig megy el (zero based)
    for (int i = 0; i < noutput_items; ++i) {

        const gr_complex* input_symbol = input + i * d_symbol_length;

        // Oda mutasson a pointer a szimbólumban ahol már túl vagyunk a CP-n
        const gr_complex* useful_samples = input_symbol + d_cp_length;

        gr_complex* output_symbol = output + i * d_fft_size;

        // A kimeneti pointer től kezdődő vektorba másoljuk át csak a cp nélküli szimbólum elemeket
        std::memcpy(output_symbol, useful_samples, sizeof(gr_complex) * d_fft_size);
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr
