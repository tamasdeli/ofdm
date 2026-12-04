/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_HEISENBERG_H
#define INCLUDED_OFDM_HEISENBERG_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>
#include <memory>

namespace gr {
namespace ofdm {

class OFDM_API heisenberg : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<heisenberg> sptr;

    static sptr make(int M, int N);
};

} // namespace ofdm
} // namespace gr

#endif