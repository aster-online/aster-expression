# Native CPU and write volume

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target render_bench
build/release/render_bench
```

For each backend (Vector and SDF), the benchmark samples the first second of each of 43 K151 Classic tracks every 20 ms with full and partial updates. Each pass covers 2,150 frames. It reports p50, p95 and p99 elapsed time in microseconds for sampling, layout and RGB565 drawing plus average submitted bytes. The sink samples pixels without bus transfers. Studio measures a separate WASM workload over the selected scene and reports a mean in milliseconds. Measure status composition, DMA waits, audio gaps, frame timing and memory on hardware.
