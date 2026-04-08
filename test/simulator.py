#!/usr/bin/env python3
"""
Oscilla Electrochemical Instrument Simulator

Simulates a CV (Cyclic Voltammetry) instrument connected via serial port.
Designed to work with the socat virtual serial port pair setup.

Usage:
    python3 simulator.py <port> [options]

Example:
    python3 simulator.py /tmp/ttyV1 --verbose
"""

import argparse
import math
import random
import struct
import sys
import time

try:
    import serial
except ImportError:
    print("pyserial is required: pip3 install pyserial")
    sys.exit(1)


class ExperimentConfig:
    """Holds experiment parameters received from the Qt app."""

    def __init__(self):
        self.init_potential = 0.0     # @ie: Initial potential (V)
        self.first_peak = -0.8        # @he: First peak potential (V)
        self.second_peak = 0.2        # @le: Second peak potential (V)
        self.final_potential = 0.0    # @fe: Final potential (V)
        self.scan_rate = 0.05         # @sr: Scan rate (V/s)
        self.segments = 3             # @ss: Scan segments
        self.quiet_time = 0           # @qt: Quiet time (seconds)

    def __repr__(self):
        return (
            f"Config(init={self.init_potential}, peak1={self.first_peak}, "
            f"peak2={self.second_peak}, final={self.final_potential}, "
            f"rate={self.scan_rate}, segs={self.segments}, quiet={self.quiet_time})"
        )


def parse_commands(buf):
    """Parse incoming commands from the Qt app.

    Protocol:
      - Parameter commands: @<cmd>:<value>,   (ends with comma, no #)
      - Start command:      @ready#           (ends with #)

    Returns (list_of_command_strings, remaining_buffer).
    """
    commands = []
    while "@" in buf:
        start = buf.index("@")
        comma = buf.find(",", start)
        hash_ = buf.find("#", start)

        end = -1
        if comma >= 0 and hash_ >= 0:
            end = min(comma, hash_)
        elif comma >= 0:
            end = comma
        elif hash_ >= 0:
            end = hash_

        if end < 0:
            break

        cmd_str = buf[start + 1 : end]
        if cmd_str:
            commands.append(cmd_str)
        buf = buf[end + 1 :]

    return commands, buf


class CVSimulator:
    """Simulates a Cyclic Voltammetry instrument.

    Generates a realistic CV curve with:
    - Cathodic (reduction) peak near first_peak potential
    - Anodic (oxidation) peak near second_peak potential
    - Capacitive baseline current
    - Configurable noise
    """

    def __init__(self, noise_level=0.02, sample_interval=0.05, peak_current=2e-4):
        self.noise_level = noise_level      # fraction of peak current
        self.sample_interval = sample_interval  # seconds between data points
        self.peak_current = peak_current    # peak current magnitude (A)

    def generate_waveform(self, config):
        """Generate triangular voltage sweep across all segments.

        Segment 1: init_potential -> first_peak
        Segment 2: first_peak -> second_peak
        Segment 3: second_peak -> final_potential
        ... alternating for remaining segments
        """
        voltages = []
        delta_v = config.scan_rate * self.sample_interval

        # Build the vertex sequence
        vertices = [config.init_potential, config.first_peak]
        # For segments > 2, alternate between the two peak potentials
        for i in range(2, config.segments):
            if i % 2 == 0:
                vertices.append(config.second_peak)
            else:
                vertices.append(config.first_peak)
        vertices.append(config.final_potential)

        for i in range(len(vertices) - 1):
            v_start = vertices[i]
            v_end = vertices[i + 1]
            step = delta_v if v_end > v_start else -delta_v
            n_points = int(abs(v_end - v_start) / delta_v)

            for j in range(n_points):
                voltages.append(v_start + step * j)

        # Add the final vertex
        if voltages:
            voltages.append(vertices[-1])

        return voltages

    def compute_current(self, voltage, config):
        """Compute current for a given voltage using a dual-Gaussian model.

        Models both reduction and oxidation peaks with realistic:
        - Peak separation (depends on electron transfer kinetics)
        - Asymmetric peak heights (quasi-reversible)
        - Capacitive background current
        """
        # Reduction peak (cathodic, negative current)
        E_pc = config.first_peak
        sigma_c = 0.05  # peak width (V)
        i_pc = -self.peak_current

        # Oxidation peak (anodic, positive current)
        E_pa = config.second_peak
        sigma_a = 0.05
        i_pa = self.peak_current * 0.9  # slightly asymmetric

        # Gaussian peaks
        i_red = i_pc * math.exp(-0.5 * ((voltage - E_pc) / sigma_c) ** 2)
        i_ox = i_pa * math.exp(-0.5 * ((voltage - E_pa) / sigma_a) ** 2)

        # Capacitive background (linear with voltage, small)
        capacitance = 1e-6  # Farads
        i_cap = capacitance * config.scan_rate * 0.01

        # Noise
        noise = random.gauss(0, self.peak_current * self.noise_level)

        return i_red + i_ox + i_cap + noise

    def execute_experiment(self, ser, config, verbose=False):
        """Run the simulated CV experiment.

        Protocol sequence:
        1. Wait quiet_time seconds
        2. Generate voltage waveform
        3. Send @vc:<voltage>,<current># for each data point
        4. Send @end# followed by bare @ (to flush Qt parser)
        """
        if verbose:
            print(f"[Sim] Starting experiment: {config}")

        # Quiet time
        if config.quiet_time > 0:
            if verbose:
                print(f"[Sim] Quiet time: {config.quiet_time}s")
            time.sleep(config.quiet_time)

        voltages = self.generate_waveform(config)
        if verbose:
            print(f"[Sim] Generated {len(voltages)} data points")

        for v in voltages:
            current = self.compute_current(v, config)
            msg = f"@vc:{v:.6f},{current:.6e}#"
            ser.write(msg.encode("utf-8"))
            if verbose:
                print(f"[TX] {msg}")
            time.sleep(self.sample_interval)

        # End signal
        ser.write(b"@end#")
        if verbose:
            print("[TX] @end#")
        # Flush Qt state machine: it needs a new '@' to parse the last message
        ser.write(b"@")
        if verbose:
            print("[Sim] Experiment complete")


def main():
    parser = argparse.ArgumentParser(
        description="Oscilla Electrochemical Instrument Simulator"
    )
    parser.add_argument("port", help="Serial port path (e.g., /tmp/ttyV1)")
    parser.add_argument(
        "--baudrate", type=int, default=115200, help="Baud rate (default: 115200)"
    )
    parser.add_argument(
        "--noise",
        type=float,
        default=0.02,
        help="Noise level as fraction of peak current (default: 0.02)",
    )
    parser.add_argument(
        "--interval",
        type=float,
        default=0.05,
        help="Sample interval in seconds (default: 0.05)",
    )
    parser.add_argument(
        "--peak-current",
        type=float,
        default=2e-4,
        help="Peak current magnitude in Amps (default: 2e-4)",
    )
    parser.add_argument(
        "--verbose", "-v", action="store_true", help="Print all sent/received data"
    )
    args = parser.parse_args()

    print(f"[Sim] Opening {args.port} at {args.baudrate} baud...")
    try:
        ser = serial.Serial(args.port, args.baudrate, timeout=0.1)
    except serial.SerialException as e:
        print(f"[Sim] ERROR: Cannot open {args.port}: {e}")
        sys.exit(1)

    print(f"[Sim] Connected. Waiting for commands...")
    print(f"[Sim] Protocol: @ie/@he/@le/@fe/@sr/@ss/qt for params, @ready to start")
    print()

    sim = CVSimulator(
        noise_level=args.noise,
        sample_interval=args.interval,
        peak_current=args.peak_current,
    )
    config = ExperimentConfig()
    buf = ""

    try:
        while True:
            if ser.in_waiting > 0:
                data = ser.read(ser.in_waiting).decode("utf-8", errors="replace")
                buf += data
                commands, buf = parse_commands(buf)

                for cmd in commands:
                    if ":" in cmd:
                        key, val = cmd.split(":", 1)
                        if args.verbose:
                            print(f"[RX] @{key}:{val}")
                        if key == "ie":
                            config.init_potential = float(val)
                        elif key == "he":
                            config.first_peak = float(val)
                        elif key == "le":
                            config.second_peak = float(val)
                        elif key == "fe":
                            config.final_potential = float(val)
                        elif key == "sr":
                            config.scan_rate = float(val)
                        elif key == "ss":
                            config.segments = int(val)
                        elif key == "qt":
                            config.quiet_time = int(val)
                    elif cmd == "ready":
                        if args.verbose or True:
                            print("[RX] @ready# -> Starting experiment!")
                        sim.execute_experiment(ser, config, verbose=args.verbose)
                        config = ExperimentConfig()  # reset for next run

            time.sleep(0.01)
    except KeyboardInterrupt:
        print("\n[Sim] Stopped by user")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
