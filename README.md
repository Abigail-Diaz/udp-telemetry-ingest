# udp-telemetry-ingest

Status: v0 in progress. seq_cst atomics, not yet benchmarked.

C++ UDP receiver for MAVLink telemetry with an SPSC ring buffer, plus a Python fault-injection harness that checks every dropped packet is accounted for. v0 in progress.
