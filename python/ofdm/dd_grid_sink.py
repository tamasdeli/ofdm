# -*- coding: utf-8 -*-

import threading

import numpy as np

from gnuradio import gr


class dd_grid_sink(gr.sync_block):

    def __init__(
        self,
        M=8,
        N=8,
        update_rate=5.0,
        z_max=0.0
    ):

        self.M = int(M)
        self.N = int(N)

        self.update_rate = float(update_rate)
        self.z_max = float(z_max)

        if self.M <= 0 or self.N <= 0:
            raise ValueError("M and N must be positive")

        if not np.isfinite(self.update_rate) or self.update_rate <= 0:
            raise ValueError("Invalid update rate")

        if not np.isfinite(self.z_max) or self.z_max < 0:
            raise ValueError("Invalid Z-axis maximum")

        self.grid_size = self.M * self.N

        gr.sync_block.__init__(
            self,
            name="QT GUI DD Grid Sink",
            in_sig=[
                (np.complex64, self.grid_size)
            ],
            out_sig=None
        )

        # Import Qt only when constructing the GUI.
        from matplotlib.backends.qt_compat import QtCore, QtWidgets
        from matplotlib.backends.backend_qtagg import FigureCanvasQTAgg
        from matplotlib.backends.backend_qtagg import NavigationToolbar2QT
        from matplotlib.figure import Figure
        from matplotlib import colormaps
        from matplotlib.colors import Normalize
        from matplotlib.cm import ScalarMappable

        if QtWidgets.QApplication.instance() is None:
            raise RuntimeError("QT GUI application required")

        # Thread-safe frame storage

        self.lock = threading.Lock()

        self.latest_grid = None
        self.new_frame = False

        # Create Qt widget

        self.widget = QtWidgets.QWidget()

        self.layout = QtWidgets.QVBoxLayout(
            self.widget
        )

        # Create Matplotlib figure

        self.figure = Figure(
            figsize=(8, 6),
            constrained_layout=True
        )

        self.canvas = FigureCanvasQTAgg(
            self.figure
        )

        self.toolbar = NavigationToolbar2QT(
            self.canvas,
            self.widget
        )

        self.layout.addWidget(self.toolbar)
        self.layout.addWidget(self.canvas)

        # Three-dimensional axes

        self.ax = self.figure.add_subplot(
            111,
            projection="3d"
        )

        self.ax.set_title(
            "Delay-Doppler Grid"
        )

        self.ax.set_xlabel(
            "Delay index (l)"
        )

        self.ax.set_ylabel(
            "Doppler index (k)"
        )

        self.ax.set_zlabel(
            "Magnitude"
        )

        self.ax.view_init(
            elev=30,
            azim=-60
        )

        # Generate grid coordinates

        delay = np.arange(self.M)
        doppler = np.arange(self.N)

        L, K = np.meshgrid(
            delay,
            doppler
        )

        self.x = L.ravel()
        self.y = K.ravel()

        self.z = np.zeros(
            self.grid_size
        )

        self.dx = np.full(
            self.grid_size,
            0.75
        )

        self.dy = np.full(
            self.grid_size,
            0.75
        )

        self.ax.set_xlim(
            -0.5,
            self.M - 0.5
        )

        self.ax.set_ylim(
            -0.5,
            self.N - 0.5
        )

        self.ax.set_zlim(
            0,
            self.z_max if self.z_max > 0 else 1.0
        )

        if self.M <= 16:
            self.ax.set_xticks(np.arange(self.M))

        if self.N <= 16:
            self.ax.set_yticks(np.arange(self.N))

        # Phase color mapping

        self.cmap = colormaps["twilight"]

        self.norm = Normalize(
            vmin=-np.pi,
            vmax=np.pi
        )

        self.scalar_map = ScalarMappable(
            norm=self.norm,
            cmap=self.cmap
        )

        self.scalar_map.set_array([])

        self.colorbar = self.figure.colorbar(
            self.scalar_map,
            ax=self.ax,
            shrink=0.65,
            pad=0.12
        )

        self.colorbar.set_label(
            "Phase [rad]"
        )

        self.colorbar.set_ticks([
            -np.pi,
            -np.pi / 2,
            0,
            np.pi / 2,
            np.pi
        ])

        self.colorbar.set_ticklabels([
            "-π",
            "-π/2",
            "0",
            "π/2",
            "π"
        ])

        self.bars = None

        # Pause button

        self.pause_button = QtWidgets.QPushButton(
            "Pause display"
        )

        self.pause_button.setCheckable(True)

        self.layout.addWidget(
            self.pause_button
        )

        # GUI update timer

        self.timer = QtCore.QTimer(
            self.widget
        )

        self.timer.timeout.connect(
            self.update_plot
        )

        self.timer.start(
            max(1, int(1000 / self.update_rate))
        )

    def qwidget(self):

        return self.widget

    def work(self, input_items, output_items):

        in_data = input_items[0]

        nitems = len(in_data)

        if nitems == 0:
            return 0

        # Keep only the latest complete grid.
        # Never modify the Qt GUI from this thread.

        latest = np.array(
            in_data[-1],
            dtype=np.complex64,
            copy=True
        )

        with self.lock:

            self.latest_grid = latest
            self.new_frame = True

        return nitems

    def update_plot(self):

        if self.pause_button.isChecked():
            return

        with self.lock:

            if not self.new_frame:
                return

            if self.latest_grid is None:
                return

            grid = self.latest_grid.copy()

            self.new_frame = False

        # Complex magnitude and phase

        magnitude = np.abs(grid)

        phase = np.angle(grid)

        magnitude = np.where(
            np.isfinite(magnitude),
            magnitude,
            0.0
        )

        phase = np.where(
            np.isfinite(phase),
            phase,
            0.0
        )

        colors = self.cmap(
            self.norm(phase)
        )

        # Remove the previous bars without
        # resetting the camera orientation.

        if self.bars is not None:

            self.bars.remove()

        # Zero-amplitude cells have no visible bar.

        active = magnitude > 0.0

        self.bars = None

        if np.any(active):

            self.bars = self.ax.bar3d(
                self.x[active] - self.dx[active] / 2,
                self.y[active] - self.dy[active] / 2,
                self.z[active],

                self.dx[active],
                self.dy[active],
                magnitude[active],

                color=colors[active],
                shade=False,
                alpha=0.95
            )

        # Z-axis scaling

        if self.z_max > 0:

            self.ax.set_zlim(
                0,
                self.z_max
            )

        else:

            maximum = np.max(magnitude)

            self.ax.set_zlim(
                0,
                max(1.1 * maximum, 1e-6)
            )

        self.canvas.draw_idle()