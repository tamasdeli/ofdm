/*
 * Copyright 2020 Free Software Foundation, Inc.
 *
 * This file is part of GNU Radio
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include <pybind11/pybind11.h>

#define NPY_NO_DEPRECATED_API NPY_1_7_API_VERSION
#include <numpy/arrayobject.h>

namespace py = pybind11;

// Headers for binding functions
/**************************************/
// The following comment block is used for
// gr_modtool to insert function prototypes
// Please do not delete
/**************************************/
// BINDING_FUNCTION_PROTOTYPES(
    void bind_qam_mapper(py::module& m);
    void bind_subcarrier_mapper(py::module& m);
    void bind_ifft(py::module& m);
    void bind_cyclic_prefix(py::module& m);
    void bind_symbol_aggregator(py::module& m);
    void bind_preamble(py::module& m);
    void bind_preamble_detector(py::module& m);
    void bind_frame_extractor(py::module& m);
    void bind_symbol_splitter(py::module& m);
    void bind_cp_remover(py::module& m);
    void bind_fft(py::module& m);
    void bind_subcarrier_demapper(py::module& m);
    void bind_cfo_corrector(py::module& m);
    void bind_dd_grid_mapper(py::module& m);
    void bind_isfft(py::module& m);
    void bind_heisenberg(py::module& m);
    void bind_wigner(py::module& m);
    void bind_sfft(py::module& m);
    void bind_dd_channel_equalizer(py::module& m);
// ) END BINDING_FUNCTION_PROTOTYPES


// We need this hack because import_array() returns NULL
// for newer Python versions.
// This function is also necessary because it ensures access to the C API
// and removes a warning.
void* init_numpy()
{
    import_array();
    return NULL;
}

PYBIND11_MODULE(ofdm_python, m)
{
    // Initialize the numpy C API
    // (otherwise we will see segmentation faults)
    init_numpy();

    // Allow access to base block methods
    py::module::import("gnuradio.gr");

    /**************************************/
    // The following comment block is used for
    // gr_modtool to insert binding function calls
    // Please do not delete
    /**************************************/
    // BINDING_FUNCTION_CALLS(
    bind_qam_mapper(m);
    bind_subcarrier_mapper(m);
    bind_ifft(m);
    bind_cyclic_prefix(m);
    bind_symbol_aggregator(m);
    bind_preamble(m);
    bind_preamble_detector(m);
    bind_frame_extractor(m);
    bind_symbol_splitter(m);
    bind_cp_remover(m);
    bind_fft(m);
    bind_subcarrier_demapper(m);
    bind_cfo_corrector(m);
    bind_dd_grid_mapper(m);
    bind_isfft(m);
    bind_heisenberg(m);
    bind_wigner(m);
    bind_sfft(m);
    bind_dd_channel_equalizer(m);
    // ) END BINDING_FUNCTION_CALLS
}