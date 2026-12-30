# Native CPU and write volume

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target render_bench
build/release/render_bench
```

The benchmark samples the first second of each of 43 K151 Classic tracks every 20 ms with full and partial updates. It reports elapsed time for sampling, layout and RGB565 drawing plus average submitted bytes. The sink samples pixels without bus transfers. Measure status composition, DMA waits, audio gaps, frame timing and memory on hardware.
