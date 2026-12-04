/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_WIGNER_H
#define INCLUDED_OFDM_WIGNER_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>
#include <memory>

namespace gr {
namespace ofdm {

class OFDM_API wigner : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<wigner> sptr;

    static sptr make(int M, int N);
};

} // namespace ofdm
} // namespace gr

#endif