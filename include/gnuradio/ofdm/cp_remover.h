/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_CP_REMOVER_H
#define INCLUDED_OFDM_CP_REMOVER_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>
#include <memory>

namespace gr {
namespace ofdm {

// A cp kivételt kezelő blokk az általános GNU blokkból származik le
class OFDM_API cp_remover : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<cp_remover> sptr;

    // A make függvény egy shared pointert ad vissza az adott blokk C++ objektumára
    static sptr make(int fft_size, int cp_length);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_CP_REMOVER_H */
