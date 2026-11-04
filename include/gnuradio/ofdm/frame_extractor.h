/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_FRAME_EXTRACTOR_H
#define INCLUDED_OFDM_FRAME_EXTRACTOR_H

#include <gnuradio/block.h>
#include <gnuradio/ofdm/api.h>

namespace gr {
namespace ofdm {

/*!
 * \brief <+description of block+>
 * \ingroup ofdm
 *
 */
class OFDM_API frame_extractor : virtual public gr::block
{
public:
    typedef std::shared_ptr<frame_extractor> sptr;

    static sptr make(
        int fft_size,
        int cp_length,
        int symbols_per_frame
    );
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_FRAME_EXTRACTOR_H */
