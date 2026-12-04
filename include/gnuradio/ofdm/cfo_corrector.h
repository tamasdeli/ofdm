
#pragma once

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace ofdm {

class OFDM_API cfo_corrector : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<cfo_corrector> sptr;

    static sptr make(
        int fft_size,
        int cp_length,
        int symbols_per_frame);
};

} // namespace ofdm
} // namespace gr
