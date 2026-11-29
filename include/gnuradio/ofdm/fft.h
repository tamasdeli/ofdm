
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_FFT_H
#define INCLUDED_OFDM_FFT_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>
#include <memory>

namespace gr {
namespace ofdm {

class OFDM_API fft : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<fft> sptr;

    static sptr make(int fft_size);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_FFT_H */
